#include "carte.h"

#include <errno.h>
#include <limits.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "carte_interne.h"
#include "utilitaires.h"

/*
 * Lecture d'un monde depuis ses fichiers (3.3). Le format est provisoire (P19) : c'est le seul fichier
 * qui le connait (caracteres des grilles, syntaxe de meta.txt et de monde.txt). carte.c lui delegue la
 * lecture des textes passes a mondeAjouterSection et mondeLireMeta.
 */

#define TAILLE_CHEMIN 512    /* chemin complet d'un fichier, '\0' compris */
#define TAILLE_BLOC 4096     /* les fichiers sont lus par blocs de cette taille */
#define TAILLE_DETAIL 256    /* messages d'erreur intermediaires, '\0' compris */
#define CARTE_TAILLE_LIGNE 256  /* ligne de monde.txt ou de meta.txt, '\0' compris */
/* Nombre maximal de mots d'une instruction : assez pour qu'un titre de section remplisse toute la ligne. */
#define MAX_MOTS (CARTE_TAILLE_LIGNE / 2)

/* Caractere de chaque sol et de chaque decor dans les grilles, dans l'ordre des enumerations. */
static const char SYMBOLES_SOL[] = " .,=#~_:";
static const char SYMBOLES_DECOR[] = ".BAOPNUVDE";
_Static_assert(sizeof SYMBOLES_SOL == NB_TYPES_SOL + 1, "un caractere par TypeSol");
_Static_assert(sizeof SYMBOLES_DECOR == NB_TYPES_DECOR + 1, "un caractere par TypeDecor");

/* Nom de l'option de voisinage de monde.txt pour chaque Direction (DIR_BAS, DIR_HAUT, DIR_GAUCHE, DIR_DROITE). */
static const char *const CLES_VOISINS[NB_DIRECTIONS] = { "sud", "nord", "ouest", "est" };

/* Resultat de la mesure d'une grille. */
typedef enum { GRILLE_OK, GRILLE_VIDE, GRILLE_INEGALE, GRILLE_TROP_GRANDE } EtatGrille;

typedef enum { LECTURE_OK, LECTURE_ABSENT, LECTURE_ECHEC, LECTURE_NUL } EtatLecture;

/* Traite une instruction decoupee en mots (nbMots >= 1). 1 si elle est valide, 0 sinon (cause ecrite). */
typedef int (*TraiterInstruction)(void *contexte, char **mots, int nbMots, char *cause, size_t tailleCause);

/* Contexte du parcours de monde.txt : deux passes, car un voisin peut etre declare plus bas. */
typedef struct {
    Monde *monde;
    const char *dossier;
    int passe;               /* 1 : sections ; 2 : voisins, titres et depart */
} LectureMonde;

/* ---------------------------------------------------------------- lignes et grilles */

/* Longueur de la ligne qui commence a debut, sans '\n' ni le '\r' d'un "\r\n" ; *suivante = ligne suivante. */
static size_t carteLongueurLigne(const char *debut, const char **suivante) {
    size_t longueur = 0;

    while (debut[longueur] != '\0' && debut[longueur] != '\n') {
        longueur++;
    }
    if (debut[longueur] == '\n') {
        *suivante = debut + longueur + 1;
        if (longueur > 0 && debut[longueur - 1] == '\r') {
            longueur--;
        }
    } else {
        *suivante = debut + longueur;
    }
    return longueur;
}

/* Verifie qu'une grille est rectangulaire et non vide, et donne ses dimensions. */
static EtatGrille carteDimensionsGrille(const char *texte, int *largeur, int *hauteur) {
    const char *suivante;
    size_t longueur;
    size_t premiere = 0;
    size_t nbLignes = 0;

    while (*texte != '\0') {
        longueur = carteLongueurLigne(texte, &suivante);
        if (nbLignes == 0) {
            premiere = longueur;
        } else if (longueur != premiere) {
            return GRILLE_INEGALE;
        }
        nbLignes++;
        texte = suivante;
    }
    if (nbLignes == 0 || premiere == 0) {
        return GRILLE_VIDE;
    }
    /* Les cases sont indicees par des int : largeur * hauteur doit tenir dans un int. */
    if (premiere > (size_t)INT_MAX / nbLignes) {
        return GRILLE_TROP_GRANDE;
    }
    *largeur = (int)premiere;
    *hauteur = (int)nbLignes;
    return GRILLE_OK;
}

int carteMesurerGrille(const char *texte, const char *quoi, int *largeur, int *hauteur, char *erreur, size_t tailleErreur) {
    if (texte == NULL || quoi == NULL || largeur == NULL || hauteur == NULL) {
        carteEcrireErreur(erreur, tailleErreur, "parametre absent");
        return 0;
    }
    switch (carteDimensionsGrille(texte, largeur, hauteur)) {
        case GRILLE_OK:
            return 1;
        case GRILLE_VIDE:
            carteEcrireErreur(erreur, tailleErreur, "grille %s vide", quoi);
            return 0;
        case GRILLE_INEGALE:
            carteEcrireErreur(erreur, tailleErreur, "grille %s : lignes de longueurs inegales", quoi);
            return 0;
        default:
            carteEcrireErreur(erreur, tailleErreur, "grille %s trop grande", quoi);
            return 0;
    }
}

/* Indice du caractere c dans symboles, -1 s'il n'y figure pas. */
static int carteIndiceSymbole(const char *symboles, char c) {
    int i;

    for (i = 0; symboles[i] != '\0'; i++) {
        if (symboles[i] == c) {
            return i;
        }
    }
    return -1;
}

int carteLireGrille(Section *section, const char *texte, int estSol, char *erreur, size_t tailleErreur) {
    const char *symboles = estSol ? SYMBOLES_SOL : SYMBOLES_DECOR;
    const char *suivante;
    int ligne = 0;
    int colonne;
    int indice;

    if (section == NULL || texte == NULL) {
        carteEcrireErreur(erreur, tailleErreur, "parametre absent");
        return 0;
    }
    while (*texte != '\0' && ligne < section->hauteur) {
        /* La grille a ete mesuree : chaque ligne a exactement section->largeur caracteres. */
        (void)carteLongueurLigne(texte, &suivante);
        for (colonne = 0; colonne < section->largeur; colonne++) {
            indice = carteIndiceSymbole(symboles, texte[colonne]);
            if (indice < 0) {
                carteEcrireErreur(erreur, tailleErreur, "grille %s : caractere inconnu (code %d) ligne %d colonne %d",
                                  estSol ? "de sol" : "de decor", (unsigned char)texte[colonne], ligne + 1,
                                  colonne + 1);
                return 0;
            }
            if (estSol) {
                section->sol[ligne * section->largeur + colonne] = (TypeSol)indice;
            } else {
                section->decor[ligne * section->largeur + colonne] = (TypeDecor)indice;
            }
        }
        ligne++;
        texte = suivante;
    }
    return 1;
}

/* ---------------------------------------------------------------- instructions (monde.txt et meta.txt) */

/*
 * Copie dans ligne la ligne qui commence a *curseur et avance *curseur a la ligne suivante. Retourne 1 si
 * une ligne a ete lue, 0 a la fin du texte, -1 si elle ne tient pas dans ligne (le curseur avance quand meme).
 */
static int carteLigneSuivante(const char **curseur, char *ligne, size_t taille) {
    const char *debut;
    size_t longueur;

    if (**curseur == '\0') {
        return 0;
    }
    debut = *curseur;
    longueur = carteLongueurLigne(debut, curseur);
    if (longueur >= taille) {
        ligne[0] = '\0';
        return -1;
    }
    memcpy(ligne, debut, longueur);
    ligne[longueur] = '\0';
    return 1;
}

/* Decoupe ligne en mots (separateurs remplaces par '\0'). Nombre de mots, -1 s'il y en a plus que maxMots. */
static int carteDecouperMots(char *ligne, char **mots, int maxMots) {
    char *p = ligne;
    int nbMots = 0;

    while (*p != '\0') {
        if (*p == ' ' || *p == '\t') {
            p++;
            continue;
        }
        if (nbMots >= maxMots) {
            return -1;
        }
        mots[nbMots] = p;
        nbMots++;
        while (*p != '\0' && *p != ' ' && *p != '\t') {
            p++;
        }
        if (*p != '\0') {
            *p = '\0';
            p++;
        }
    }
    return nbMots;
}

/*
 * Parcourt un texte d'instructions : une par ligne ("\r\n" accepte), mots separes par des espaces ou des
 * tabulations ; lignes vides et lignes commencant par '#' ignorees. Appelle traiter pour chaque autre ligne.
 * Retourne 1 si toutes sont valides, 0 a la premiere erreur en ecrivant "ligne N : cause" dans erreur.
 */
static int carteLireInstructions(const char *texte, TraiterInstruction traiter, void *contexte, char *erreur, size_t tailleErreur) {
    const char *curseur = texte;
    char ligne[CARTE_TAILLE_LIGNE];
    char cause[TAILLE_DETAIL];
    char *mots[MAX_MOTS];
    int numero = 0;
    int lu;
    int nbMots;

    if (texte == NULL) {
        carteEcrireErreur(erreur, tailleErreur, "texte absent");
        return 0;
    }
    while ((lu = carteLigneSuivante(&curseur, ligne, sizeof ligne)) != 0) {
        numero++;
        if (lu < 0) {
            carteEcrireErreur(erreur, tailleErreur, "ligne %d : ligne trop longue", numero);
            return 0;
        }
        if (ligne[0] == '#') {
            continue;
        }
        nbMots = carteDecouperMots(ligne, mots, MAX_MOTS);
        if (nbMots == 0) {
            continue;
        }
        if (nbMots < 0) {
            carteEcrireErreur(erreur, tailleErreur, "ligne %d : trop de mots", numero);
            return 0;
        }
        cause[0] = '\0';
        if (!traiter(contexte, mots, nbMots, cause, sizeof cause)) {
            carteEcrireErreur(erreur, tailleErreur, "ligne %d : %s", numero, cause);
            return 0;
        }
    }
    return 1;
}

/* Lit un mot entierement compose d'un entier en base 10 qui tient dans un int. 1 si valide, 0 sinon. */
static int carteLireEntier(const char *mot, int *valeur) {
    char *fin;
    long long lu;

    if (mot == NULL || valeur == NULL || mot[0] == '\0') {
        return 0;
    }
    errno = 0;
    lu = strtoll(mot, &fin, 10);
    if (errno != 0 || *fin != '\0' || lu < INT_MIN || lu > INT_MAX) {
        return 0;
    }
    *valeur = (int)lu;
    return 1;
}

/* Lit un mot entierement compose d'un reel fini (ni nan, ni inf, ni depassement). 1 si valide, 0 sinon. */
static int carteLireReel(const char *mot, double *valeur) {
    char *fin;
    double lu;

    if (mot == NULL || valeur == NULL || mot[0] == '\0') {
        return 0;
    }
    errno = 0;
    lu = strtod(mot, &fin);
    if (errno != 0 || *fin != '\0' || !isfinite(lu)) {
        return 0;
    }
    *valeur = lu;
    return 1;
}

/* ---------------------------------------------------------------- meta.txt (3.4.1 : contenu des fouilles) */

/* Lit les coordonnees mots[1] et mots[2] d'une instruction et verifie qu'elles sont dans la section. */
static int carteMetaTuile(const Section *section, char **mots, int *x, int *y, char *cause, size_t tailleCause) {
    if (!carteLireEntier(mots[1], x) || !carteLireEntier(mots[2], y)) {
        carteEcrireErreur(cause, tailleCause, "coordonnees invalides");
        return 0;
    }
    if (!sectionDansLimites(section, *x, *y)) {
        carteEcrireErreur(cause, tailleCause, "tuile (%d, %d) hors de la section", *x, *y);
        return 0;
    }
    return 1;
}

/* Lit un identifiant d'objet et une quantite (au moins 1). */
static int carteMetaObjetEtQuantite(const char *identifiant, const char *texteQuantite, TypeObjet *objet, int *quantite, char *cause, size_t tailleCause) {
    *objet = objetDepuisIdentifiant(identifiant);
    if (*objet == OBJET_AUCUN) {
        carteEcrireErreur(cause, tailleCause, "objet inconnu : %s", identifiant);
        return 0;
    }
    if (!carteLireEntier(texteQuantite, quantite) || *quantite < 1) {
        carteEcrireErreur(cause, tailleCause, "quantite invalide : %s", texteQuantite);
        return 0;
    }
    return 1;
}

/*
 * fouille <x> <y> pieces <n> | objet <IDENTIFIANT> <quantite> | carte. Chaque instruction donne le contenu
 * complet de l'element ("objet ou pieces", 3.4.1) ; les pieces et la carte ont leur propre forme.
 */
static int carteMetaContenuFouille(char **mots, int nbMots, int *pieces, TypeObjet *objet, int *quantite, char *cause, size_t tailleCause) {
    *pieces = 0;
    *objet = OBJET_AUCUN;
    *quantite = 0;
    if (textesEgaux(mots[3], "pieces") && nbMots == 5) {
        if (!carteLireEntier(mots[4], pieces) || *pieces < 0) {
            carteEcrireErreur(cause, tailleCause, "nombre de pieces invalide : %s", mots[4]);
            return 0;
        }
        return 1;
    }
    if (textesEgaux(mots[3], "objet") && nbMots == 6) {
        if (!carteMetaObjetEtQuantite(mots[4], mots[5], objet, quantite, cause, tailleCause)) {
            return 0;
        }
        if (*objet == PIECE_OBJET || *objet == CARTE) {
            carteEcrireErreur(cause, tailleCause, "pieces et carte : utiliser \"pieces <n>\" ou \"carte\"");
            return 0;
        }
        return 1;
    }
    if (textesEgaux(mots[3], "carte") && nbMots == 4) {
        /* 3.2.1 : la carte etudiante cachee dans un decor fouillable */
        *objet = CARTE;
        *quantite = 1;
        return 1;
    }
    carteEcrireErreur(cause, tailleCause, "contenu de fouille invalide");
    return 0;
}

static int carteMetaFouille(Section *section, char **mots, int nbMots, char *cause, size_t tailleCause) {
    Element *element;
    TypeObjet objet;
    int pieces;
    int quantite;
    int x;
    int y;
    int indice;

    if (nbMots < 4) {
        carteEcrireErreur(cause, tailleCause, "instruction incomplete");
        return 0;
    }
    if (!carteMetaTuile(section, mots, &x, &y, cause, tailleCause)) {
        return 0;
    }
    indice = sectionIndiceElement(section, x, y);
    if (!decorEstFouillable(sectionDecor(section, x, y)) || indice < 0
        || section->elements[indice].type != ELEM_FOUILLE) {
        carteEcrireErreur(cause, tailleCause, "la tuile (%d, %d) ne porte pas de decor fouillable", x, y);
        return 0;
    }
    if (!carteMetaContenuFouille(mots, nbMots, &pieces, &objet, &quantite, cause, tailleCause)) {
        return 0;
    }
    element = &section->elements[indice];
    element->pieces = pieces;
    element->objet = objet;
    element->quantite = quantite;
    return 1;
}

/* objet <x> <y> <IDENTIFIANT> <quantite> : sur une tuile franchissable a pied et sans element. */
static int carteMetaObjetAuSol(Section *section, char **mots, int nbMots, char *cause, size_t tailleCause) {
    Element *element;
    TypeObjet objet;
    int quantite;
    int x;
    int y;

    if (nbMots != 5) {
        carteEcrireErreur(cause, tailleCause, "attendu : objet <x> <y> <IDENTIFIANT> <quantite>");
        return 0;
    }
    if (!carteMetaTuile(section, mots, &x, &y, cause, tailleCause)
        || !carteMetaObjetEtQuantite(mots[3], mots[4], &objet, &quantite, cause, tailleCause)) {
        return 0;
    }
    if (!sectionTuileFranchissable(section, x, y, MODE_PIED) || sectionIndiceElement(section, x, y) >= 0) {
        carteEcrireErreur(cause, tailleCause, "la tuile (%d, %d) n'est pas libre et franchissable a pied", x, y);
        return 0;
    }
    element = carteNouvelElement(section, ELEM_OBJET_AU_SOL, x, y);
    if (element == NULL) {
        carteEcrireErreur(cause, tailleCause, "allocation impossible");
        return 0;
    }
    element->objet = objet;
    element->quantite = quantite;
    return 1;
}

/* porte <x> <y> <section> <xArrivee> <yArrivee> : sur un decor PORTE pas encore decrit. */
static int carteMetaPorte(Section *section, char **mots, int nbMots, char *cause, size_t tailleCause) {
    Element *element;
    double xArrivee;
    double yArrivee;
    int x;
    int y;

    if (nbMots != 6) {
        carteEcrireErreur(cause, tailleCause, "attendu : porte <x> <y> <section> <xArrivee> <yArrivee>");
        return 0;
    }
    if (!carteMetaTuile(section, mots, &x, &y, cause, tailleCause)) {
        return 0;
    }
    if (sectionDecor(section, x, y) != DECOR_PORTE || sectionIndiceElement(section, x, y) >= 0) {
        carteEcrireErreur(cause, tailleCause, "la tuile (%d, %d) ne porte pas de porte libre", x, y);
        return 0;
    }
    if (strlen(mots[3]) >= MAX_NOM) {
        carteEcrireErreur(cause, tailleCause, "nom de section trop long : %s", mots[3]);
        return 0;
    }
    if (!carteLireReel(mots[4], &xArrivee) || !carteLireReel(mots[5], &yArrivee)) {
        carteEcrireErreur(cause, tailleCause, "position d'arrivee invalide");
        return 0;
    }
    element = carteNouvelElement(section, ELEM_PORTE, x, y);
    if (element == NULL) {
        carteEcrireErreur(cause, tailleCause, "allocation impossible");
        return 0;
    }
    copierTexte(element->sectionDestination, sizeof element->sectionDestination, mots[3]);
    element->xArrivee = xArrivee;
    element->yArrivee = yArrivee;
    return 1;
}

/* station <x> <y> <prix> : sur un decor STATION_VELO (son element existe deja). */
static int carteMetaStation(Section *section, char **mots, int nbMots, char *cause, size_t tailleCause) {
    int x;
    int y;
    int prix;
    int indice;

    if (nbMots != 4) {
        carteEcrireErreur(cause, tailleCause, "attendu : station <x> <y> <prix>");
        return 0;
    }
    if (!carteMetaTuile(section, mots, &x, &y, cause, tailleCause)) {
        return 0;
    }
    indice = sectionIndiceElement(section, x, y);
    if (sectionDecor(section, x, y) != DECOR_STATION_VELO || indice < 0
        || section->elements[indice].type != ELEM_STATION_VELO) {
        carteEcrireErreur(cause, tailleCause, "la tuile (%d, %d) ne porte pas de station Velo'v", x, y);
        return 0;
    }
    if (!carteLireEntier(mots[3], &prix) || prix < 0) {
        carteEcrireErreur(cause, tailleCause, "prix invalide : %s", mots[3]);
        return 0;
    }
    section->elements[indice].prix = prix;
    return 1;
}

/* Execute une instruction de metadonnees (contexte = la Section). */
static int carteMetaInstruction(void *contexte, char **mots, int nbMots, char *cause, size_t tailleCause) {
    Section *section = contexte;

    if (textesEgaux(mots[0], "fouille")) {
        return carteMetaFouille(section, mots, nbMots, cause, tailleCause);
    }
    if (textesEgaux(mots[0], "objet")) {
        return carteMetaObjetAuSol(section, mots, nbMots, cause, tailleCause);
    }
    if (textesEgaux(mots[0], "porte")) {
        return carteMetaPorte(section, mots, nbMots, cause, tailleCause);
    }
    if (textesEgaux(mots[0], "station")) {
        return carteMetaStation(section, mots, nbMots, cause, tailleCause);
    }
    carteEcrireErreur(cause, tailleCause, "instruction inconnue : %s", mots[0]);
    return 0;
}

int carteLireMetaSection(Section *section, const char *texteMeta, char *erreur, size_t tailleErreur) {
    if (section == NULL) {
        carteEcrireErreur(erreur, tailleErreur, "section inconnue");
        return 0;
    }
    return carteLireInstructions(texteMeta, carteMetaInstruction, section, erreur, tailleErreur);
}

/* ---------------------------------------------------------------- lecture des fichiers */

/* Agrandit le tampon pour qu'il ait au moins TAILLE_BLOC + 1 octets libres apres les taille premiers. */
static int carteAgrandirTampon(char **texte, size_t *capacite, size_t taille) {
    char *agrandi;
    size_t nouvelle;

    if (*capacite - taille > TAILLE_BLOC) {
        return 1;
    }
    if (*capacite > (SIZE_MAX - TAILLE_BLOC - 1) / 2) {
        return 0;
    }
    nouvelle = *capacite * 2 + TAILLE_BLOC + 1;
    agrandi = realloc(*texte, nouvelle);
    if (agrandi == NULL) {
        return 0;
    }
    *texte = agrandi;
    *capacite = nouvelle;
    return 1;
}

/* Lit tout un fichier dans une chaine allouee et terminee (a liberer par l'appelant). */
static EtatLecture carteLireFichier(const char *chemin, char **contenu) {
    FILE *fichier = fopen(chemin, "rb");
    char *texte = NULL;
    size_t capacite = 0;
    size_t taille = 0;
    size_t lus = TAILLE_BLOC;

    *contenu = NULL;
    if (fichier == NULL) {
        return LECTURE_ABSENT;
    }
    while (lus == TAILLE_BLOC) {
        if (!carteAgrandirTampon(&texte, &capacite, taille)) {
            free(texte);
            fclose(fichier);
            return LECTURE_ECHEC;
        }
        lus = fread(texte + taille, 1, TAILLE_BLOC, fichier);
        taille += lus;
    }
    if (ferror(fichier)) {
        free(texte);
        fclose(fichier);
        return LECTURE_ECHEC;
    }
    fclose(fichier);
    texte[taille] = '\0';
    /* Un octet nul couperait le texte sans que la suite soit lue : le fichier est refuse. */
    if (memchr(texte, '\0', taille) != NULL) {
        free(texte);
        return LECTURE_NUL;
    }
    *contenu = texte;
    return LECTURE_OK;
}

/*
 * Lit <dossier>/<relatif>. Retourne l'etat et, si la lecture n'a pas abouti, ecrit dans cause le nom du
 * fichier et la raison.
 */
static EtatLecture carteLireFichierDuMonde(const char *dossier, const char *relatif, char **contenu, char *cause, size_t tailleCause) {
    char chemin[TAILLE_CHEMIN];
    int longueur = snprintf(chemin, sizeof chemin, "%s/%s", dossier, relatif);
    EtatLecture etat;

    *contenu = NULL;
    if (longueur < 0 || (size_t)longueur >= sizeof chemin) {
        carteEcrireErreur(cause, tailleCause, "%s : chemin trop long", relatif);
        return LECTURE_ECHEC;
    }
    etat = carteLireFichier(chemin, contenu);
    if (etat == LECTURE_ABSENT) {
        carteEcrireErreur(cause, tailleCause, "%s : fichier introuvable", relatif);
    } else if (etat == LECTURE_ECHEC) {
        carteEcrireErreur(cause, tailleCause, "%s : lecture impossible", relatif);
    } else if (etat == LECTURE_NUL) {
        carteEcrireErreur(cause, tailleCause, "%s : octet nul dans le fichier", relatif);
    }
    return etat;
}

/* Lit sections/<nom>/<fichier>. */
static EtatLecture carteLireFichierSection(const char *dossier, const char *nom, const char *fichier, char **contenu, char *cause, size_t tailleCause) {
    char relatif[TAILLE_CHEMIN];
    int longueur = snprintf(relatif, sizeof relatif, "sections/%s/%s", nom, fichier);

    if (longueur < 0 || (size_t)longueur >= sizeof relatif) {
        *contenu = NULL;
        carteEcrireErreur(cause, tailleCause, "sections/%s : chemin trop long", nom);
        return LECTURE_ECHEC;
    }
    return carteLireFichierDuMonde(dossier, relatif, contenu, cause, tailleCause);
}

/* Ajoute la section <nom> lue dans ses fichiers (meta.txt facultatif). Indice de la section, -1 si echec. */
static int carteChargerSection(Monde *monde, const char *dossier, const char *nom, int interieur, char *cause, size_t tailleCause) {
    char detail[TAILLE_DETAIL];
    char *sol = NULL;
    char *decor = NULL;
    char *meta = NULL;
    EtatLecture etat;
    int indice = -1;

    if (carteLireFichierSection(dossier, nom, "sol.txt", &sol, cause, tailleCause) == LECTURE_OK
        && carteLireFichierSection(dossier, nom, "decor.txt", &decor, cause, tailleCause) == LECTURE_OK) {
        indice = mondeAjouterSection(monde, nom, interieur, sol, decor, detail, sizeof detail);
        if (indice < 0) {
            carteEcrireErreur(cause, tailleCause, "sections/%s/sol.txt et decor.txt : %s", nom, detail);
        }
    }
    if (indice >= 0) {
        etat = carteLireFichierSection(dossier, nom, "meta.txt", &meta, cause, tailleCause);
        if (etat == LECTURE_OK && !mondeLireMeta(monde, indice, meta, detail, sizeof detail)) {
            carteEcrireErreur(cause, tailleCause, "sections/%s/meta.txt : %s", nom, detail);
            indice = -1;
        } else if (etat != LECTURE_OK && etat != LECTURE_ABSENT) {
            indice = -1;
        }
    }
    free(sol);
    free(decor);
    free(meta);
    return indice;
}

/* ---------------------------------------------------------------- monde.txt */

/* Si mot est "<cle>=<valeur>", retourne valeur ; sinon NULL. */
static const char *carteValeurOption(const char *mot, const char *cle) {
    size_t longueur = strlen(cle);

    if (strncmp(mot, cle, longueur) == 0 && mot[longueur] == '=') {
        return mot + longueur + 1;
    }
    return NULL;
}

/* Direction dont mot est l'option de voisinage ("nord=<nom>"...), -1 sinon ; *valeur = le nom. */
static int carteOptionVoisin(const char *mot, const char **valeur) {
    int d;

    for (d = 0; d < NB_DIRECTIONS; d++) {
        *valeur = carteValeurOption(mot, CLES_VOISINS[d]);
        if (*valeur != NULL) {
            return d;
        }
    }
    return -1;
}

/* Lit "colonne=<n>" ou "ligne=<n>" (n >= 0) si mot est l'option cle. 1 si lue, 0 si absente, -1 si invalide. */
static int carteOptionPlace(const char *mot, const char *cle, int *place) {
    const char *valeur = carteValeurOption(mot, cle);

    if (valeur == NULL) {
        return 0;
    }
    if (!carteLireEntier(valeur, place) || *place < 0) {
        return -1;
    }
    return 1;
}

/* Lit une option d'une ligne "section" ; les voisins ne sont que controles ici (seconde passe). 1 si valide. */
static int carteLireOption(const char *mot, int *interieur, int *colonne, int *ligne) {
    const char *nomVoisin;
    int lue;

    if (textesEgaux(mot, "interieur")) {
        *interieur = 1;
        return 1;
    }
    lue = carteOptionPlace(mot, "colonne", colonne);
    if (lue == 0) {
        lue = carteOptionPlace(mot, "ligne", ligne);
    }
    if (lue != 0) {
        return lue > 0;
    }
    return carteOptionVoisin(mot, &nomVoisin) >= 0 && nomVoisin[0] != '\0';
}

/* Premiere passe d'une ligne "section" : lit les options puis charge la section. */
static int carteSectionPremierePasse(LectureMonde *lecture, char **mots, int nbMots, char *cause, size_t tailleCause) {
    int interieur = 0;
    int colonne = -1;
    int ligne = -1;
    int indice;
    int i;

    for (i = 2; i < nbMots; i++) {
        if (!carteLireOption(mots[i], &interieur, &colonne, &ligne)) {
            carteEcrireErreur(cause, tailleCause, "option invalide : %s", mots[i]);
            return 0;
        }
    }
    indice = carteChargerSection(lecture->monde, lecture->dossier, mots[1], interieur, cause, tailleCause);
    if (indice < 0) {
        return 0;
    }
    lecture->monde->sections[indice].colonne = colonne;
    lecture->monde->sections[indice].ligne = ligne;
    return 1;
}

/* Seconde passe d'une ligne "section" : relie les voisins, qui existent tous maintenant. */
static int carteSectionSecondePasse(LectureMonde *lecture, char **mots, int nbMots, char *cause, size_t tailleCause) {
    const char *nomVoisin;
    int section = mondeIndiceSection(lecture->monde, mots[1]);
    int direction;
    int voisin;
    int i;

    for (i = 2; i < nbMots; i++) {
        direction = carteOptionVoisin(mots[i], &nomVoisin);
        if (direction < 0) {
            continue;
        }
        voisin = mondeIndiceSection(lecture->monde, nomVoisin);
        if (voisin < 0) {
            carteEcrireErreur(cause, tailleCause, "section voisine inconnue : %s", nomVoisin);
            return 0;
        }
        mondeRelierVoisin(lecture->monde, section, (Direction)direction, voisin);
    }
    return 1;
}

/* depart <section> <x> <y> */
static int carteLireDepart(LectureMonde *lecture, char **mots, int nbMots, char *cause, size_t tailleCause) {
    double x;
    double y;
    int section;

    if (nbMots != 4) {
        carteEcrireErreur(cause, tailleCause, "attendu : depart <section> <x> <y>");
        return 0;
    }
    section = mondeIndiceSection(lecture->monde, mots[1]);
    if (section < 0) {
        carteEcrireErreur(cause, tailleCause, "section de depart inconnue : %s", mots[1]);
        return 0;
    }
    if (!carteLireReel(mots[2], &x) || !carteLireReel(mots[3], &y)) {
        carteEcrireErreur(cause, tailleCause, "position de depart invalide");
        return 0;
    }
    mondeDefinirDepart(lecture->monde, section, x, y);
    return 1;
}

/*
 * titre <section> <texte> : le texte va du troisieme mot a la fin de la ligne. Le decoupage n'a remplace
 * par '\0' que le separateur qui suit chaque mot : on les remet en espaces pour retrouver le texte, espaces
 * multiples compris (une tabulation devient une espace) ; les blancs de fin de ligne ne sont pas gardes.
 */
static int carteLireTitre(LectureMonde *lecture, char **mots, int nbMots, char *cause, size_t tailleCause) {
    char *fin;
    char *p;
    int section;

    if (nbMots < 3) {
        carteEcrireErreur(cause, tailleCause, "attendu : titre <section> <texte>");
        return 0;
    }
    section = mondeIndiceSection(lecture->monde, mots[1]);
    if (section < 0) {
        carteEcrireErreur(cause, tailleCause, "section inconnue : %s", mots[1]);
        return 0;
    }
    fin = mots[nbMots - 1] + strlen(mots[nbMots - 1]);
    for (p = mots[2]; p < fin; p++) {
        if (*p == '\0') {
            *p = ' ';
        }
    }
    mondeDefinirTitre(lecture->monde, section, mots[2]);
    return 1;
}

/* Une instruction de monde.txt, selon la passe en cours (contexte = LectureMonde). */
static int carteMondeInstruction(void *contexte, char **mots, int nbMots, char *cause, size_t tailleCause) {
    LectureMonde *lecture = contexte;

    if (textesEgaux(mots[0], "section")) {
        if (nbMots < 2) {
            carteEcrireErreur(cause, tailleCause, "attendu : section <nom> [options]");
            return 0;
        }
        if (lecture->passe == 1) {
            return carteSectionPremierePasse(lecture, mots, nbMots, cause, tailleCause);
        }
        return carteSectionSecondePasse(lecture, mots, nbMots, cause, tailleCause);
    }
    if (textesEgaux(mots[0], "depart")) {
        return lecture->passe == 1 || carteLireDepart(lecture, mots, nbMots, cause, tailleCause);
    }
    /* seconde passe : le titre peut citer une section declaree plus bas */
    if (textesEgaux(mots[0], "titre")) {
        return lecture->passe == 1 || carteLireTitre(lecture, mots, nbMots, cause, tailleCause);
    }
    carteEcrireErreur(cause, tailleCause, "instruction inconnue : %s", mots[0]);
    return 0;
}

/* Lit monde.txt en deux passes puis controle le monde. 1 si tout est valide. */
static int carteLireMonde(Monde *monde, const char *dossier, const char *texte, char *erreur, size_t tailleErreur) {
    char detail[TAILLE_DETAIL];
    LectureMonde lecture;

    lecture.monde = monde;
    lecture.dossier = dossier;
    for (lecture.passe = 1; lecture.passe <= 2; lecture.passe++) {
        if (!carteLireInstructions(texte, carteMondeInstruction, &lecture, detail, sizeof detail)) {
            carteEcrireErreur(erreur, tailleErreur, "monde.txt %s", detail);
            return 0;
        }
    }
    if (!mondeVerifier(monde, detail, sizeof detail)) {
        carteEcrireErreur(erreur, tailleErreur, "monde.txt : monde incoherent : %s", detail);
        return 0;
    }
    return 1;
}

Monde *mondeCharger(const char *dossier, char *erreur, size_t tailleErreur) {
    Monde *monde;
    char *texte;

    if (dossier == NULL) {
        carteEcrireErreur(erreur, tailleErreur, "dossier absent");
        return NULL;
    }
    if (carteLireFichierDuMonde(dossier, "monde.txt", &texte, erreur, tailleErreur) != LECTURE_OK) {
        return NULL;
    }
    monde = mondeCreer();
    if (monde == NULL) {
        carteEcrireErreur(erreur, tailleErreur, "allocation impossible");
        free(texte);
        return NULL;
    }
    if (!carteLireMonde(monde, dossier, texte, erreur, tailleErreur)) {
        mondeLiberer(monde);
        monde = NULL;
    }
    free(texte);
    return monde;
}
