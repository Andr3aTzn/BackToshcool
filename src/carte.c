#include "carte.h"

#include <limits.h>
#include <math.h>
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "carte_interne.h"
#include "utilitaires.h"

/*
 * Construction et requetes du monde (3.3). Ce fichier ne connait pas le format des fichiers (P19) : la
 * lecture des grilles et des metadonnees est deleguee a carte_fichiers.c (voir carte_interne.h).
 */

/* Premiere capacite des tableaux dynamiques ; elle double ensuite. */
#define CAPACITE_INITIALE 8

/* ---------------------------------------------------------------- fonctions partagees (carte_interne.h) */

void carteEcrireErreur(char *erreur, size_t taille, const char *format, ...) {
    va_list arguments;

    if (erreur == NULL || taille == 0 || format == NULL) {
        return;
    }
    va_start(arguments, format);
    if (vsnprintf(erreur, taille, format, arguments) < 0) {
        erreur[0] = '\0';
    }
    va_end(arguments);
}

int carteTuileDuPoint(double coordonnee) {
    /* La comparaison ecarte aussi NaN ; sous INT_MAX, la conversion en int est definie. */
    if (!(coordonnee >= 0.0 && coordonnee < (double)INT_MAX)) {
        return -1;
    }
    return (int)floor(coordonnee);
}

/* Nouvelle capacite d'un tableau plein (double), 0 si elle depasserait INT_MAX elements. */
static int carteCapaciteSuivante(int capacite) {
    if (capacite <= 0) {
        return CAPACITE_INITIALE;
    }
    if (capacite > INT_MAX / 2) {
        return 0;
    }
    return capacite * 2;
}

Element *carteNouvelElement(Section *section, TypeElement type, int x, int y) {
    Element *element;
    Element *agrandi;
    int capacite;

    if (section == NULL) {
        return NULL;
    }
    if (section->nbElements >= section->capaciteElements) {
        capacite = carteCapaciteSuivante(section->capaciteElements);
        if (capacite == 0 || (size_t)capacite > SIZE_MAX / sizeof *agrandi) {
            return NULL;
        }
        agrandi = realloc(section->elements, (size_t)capacite * sizeof *agrandi);
        if (agrandi == NULL) {
            return NULL;
        }
        section->elements = agrandi;
        section->capaciteElements = capacite;
    }
    element = &section->elements[section->nbElements];
    section->nbElements++;
    memset(element, 0, sizeof *element);
    element->type = type;
    element->x = x;
    element->y = y;
    element->actif = 1;
    element->objet = OBJET_AUCUN;
    return element;
}

/* ---------------------------------------------------------------- creation et liberation */

Monde *mondeCreer(void) {
    Monde *monde = malloc(sizeof *monde);

    if (monde == NULL) {
        return NULL;
    }
    monde->sections = NULL;
    monde->nbSections = 0;
    monde->capaciteSections = 0;
    monde->sectionDepart = -1;
    monde->xDepart = 0.0;
    monde->yDepart = 0.0;
    return monde;
}

static void sectionLiberer(Section *section) {
    free(section->sol);
    free(section->decor);
    free(section->elements);
    section->sol = NULL;
    section->decor = NULL;
    section->elements = NULL;
    section->nbElements = 0;
    section->capaciteElements = 0;
}

void mondeLiberer(Monde *monde) {
    int i;

    if (monde == NULL) {
        return;
    }
    for (i = 0; i < monde->nbSections; i++) {
        sectionLiberer(&monde->sections[i]);
    }
    free(monde->sections);
    free(monde);
}

/* ---------------------------------------------------------------- ajout d'une section */

/* Cree les elements implicites : une fouille vide par decor fouillable, une station par decor station. */
static int sectionCreerElementsImplicites(Section *section) {
    Element *element;
    TypeDecor decor;
    int x;
    int y;

    for (y = 0; y < section->hauteur; y++) {
        for (x = 0; x < section->largeur; x++) {
            decor = section->decor[y * section->largeur + x];
            if (decorEstFouillable(decor)) {
                if (carteNouvelElement(section, ELEM_FOUILLE, x, y) == NULL) {
                    return 0;
                }
            } else if (decor == DECOR_STATION_VELO) {
                element = carteNouvelElement(section, ELEM_STATION_VELO, x, y);
                if (element == NULL) {
                    return 0;
                }
                element->prix = PRIX_VELO_DEFAUT;
            }
        }
    }
    return 1;
}

/* Agrandit le tableau des sections si besoin. 1 si une place libre existe. */
static int mondeReserverSection(Monde *monde) {
    Section *agrandi;
    int capacite;

    if (monde->nbSections < monde->capaciteSections) {
        return 1;
    }
    capacite = carteCapaciteSuivante(monde->capaciteSections);
    if (capacite == 0 || (size_t)capacite > SIZE_MAX / sizeof *agrandi) {
        return 0;
    }
    agrandi = realloc(monde->sections, (size_t)capacite * sizeof *agrandi);
    if (agrandi == NULL) {
        return 0;
    }
    monde->sections = agrandi;
    monde->capaciteSections = capacite;
    return 1;
}

/* Controles prealables de mondeAjouterSection : nom et grilles. Remplit les dimensions. */
static int sectionAcceptable(const Monde *monde, const char *nom, const char *texteSol, const char *texteDecor, int *largeur, int *hauteur, char *erreur, size_t tailleErreur) {
    int largeurDecor = 0;
    int hauteurDecor = 0;

    if (strlen(nom) >= MAX_NOM) {
        carteEcrireErreur(erreur, tailleErreur, "nom de section trop long (%d caracteres au plus)", MAX_NOM - 1);
        return 0;
    }
    if (mondeIndiceSection(monde, nom) >= 0) {
        carteEcrireErreur(erreur, tailleErreur, "nom de section deja pris : %s", nom);
        return 0;
    }
    if (!carteMesurerGrille(texteSol, "de sol", largeur, hauteur, erreur, tailleErreur)
        || !carteMesurerGrille(texteDecor, "de decor", &largeurDecor, &hauteurDecor, erreur, tailleErreur)) {
        return 0;
    }
    if (largeurDecor != *largeur || hauteurDecor != *hauteur) {
        carteEcrireErreur(erreur, tailleErreur, "grilles de sol (%d x %d) et de decor (%d x %d) de tailles differentes",
                          *largeur, *hauteur, largeurDecor, hauteurDecor);
        return 0;
    }
    return 1;
}

int mondeAjouterSection(Monde *monde, const char *nom, int interieur, const char *texteSol, const char *texteDecor, char *erreur, size_t tailleErreur) {
    Section *section;
    int largeur = 0;
    int hauteur = 0;
    int i;

    if (monde == NULL || nom == NULL || texteSol == NULL || texteDecor == NULL) {
        carteEcrireErreur(erreur, tailleErreur, "parametre absent");
        return -1;
    }
    if (!sectionAcceptable(monde, nom, texteSol, texteDecor, &largeur, &hauteur, erreur, tailleErreur)) {
        return -1;
    }
    if (!mondeReserverSection(monde)) {
        carteEcrireErreur(erreur, tailleErreur, "allocation impossible");
        return -1;
    }
    section = &monde->sections[monde->nbSections];
    memset(section, 0, sizeof *section);
    copierTexte(section->nom, sizeof section->nom, nom);
    copierTexte(section->titre, sizeof section->titre, nom);
    section->largeur = largeur;
    section->hauteur = hauteur;
    section->interieur = interieur != 0;
    section->colonne = -1;
    section->ligne = -1;
    for (i = 0; i < NB_DIRECTIONS; i++) {
        section->voisins[i] = -1;
    }
    section->elements = NULL;
    section->sol = calloc((size_t)largeur * (size_t)hauteur, sizeof *section->sol);
    section->decor = calloc((size_t)largeur * (size_t)hauteur, sizeof *section->decor);
    if (section->sol == NULL || section->decor == NULL) {
        carteEcrireErreur(erreur, tailleErreur, "allocation impossible");
        sectionLiberer(section);
        return -1;
    }
    if (!carteLireGrille(section, texteSol, 1, erreur, tailleErreur)
        || !carteLireGrille(section, texteDecor, 0, erreur, tailleErreur)) {
        sectionLiberer(section);
        return -1;
    }
    if (!sectionCreerElementsImplicites(section)) {
        carteEcrireErreur(erreur, tailleErreur, "allocation impossible");
        sectionLiberer(section);
        return -1;
    }
    monde->nbSections++;
    return monde->nbSections - 1;
}

int mondeLireMeta(Monde *monde, int indiceSection, const char *texteMeta, char *erreur, size_t tailleErreur) {
    Section *section = mondeSection(monde, indiceSection);

    if (section == NULL) {
        carteEcrireErreur(erreur, tailleErreur, "section inconnue");
        return 0;
    }
    /* La syntaxe des metadonnees fait partie du format provisoire (P19) : carte_fichiers.c la lit. */
    return carteLireMetaSection(section, texteMeta, erreur, tailleErreur);
}

/* ---------------------------------------------------------------- liens, depart et controle final */

void mondeRelierVoisin(Monde *monde, int section, Direction direction, int voisin) {
    Section *origine = mondeSection(monde, section);

    if (origine == NULL || mondeSection(monde, voisin) == NULL || (int)direction < 0
        || (int)direction >= NB_DIRECTIONS) {
        return;
    }
    origine->voisins[direction] = voisin;
}

void mondeDefinirDepart(Monde *monde, int section, double x, double y) {
    if (monde == NULL) {
        return;
    }
    monde->sectionDepart = section;
    monde->xDepart = x;
    monde->yDepart = y;
}

void mondeDefinirTitre(Monde *monde, int section, const char *titre) {
    Section *cible = mondeSection(monde, section);

    if (cible == NULL) {
        return;
    }
    if (titre == NULL || titre[0] == '\0') {
        titre = cible->nom;
    }
    /* copierTexte coupe un titre trop long avant le premier caractere UTF-8 qui ne tient pas en entier */
    copierTexte(cible->titre, sizeof cible->titre, titre);
}

/* 1 si le point (x, y), en tuiles, tombe sur une tuile franchissable a pied de la section. */
static int sectionPointFranchissableAPied(const Section *section, double x, double y) {
    return sectionTuileFranchissable(section, carteTuileDuPoint(x), carteTuileDuPoint(y), MODE_PIED);
}

/* Chaque decor PORTE a son element, et chaque porte mene a une tuile franchissable a pied. */
static int mondeVerifierPortes(const Monde *monde, const Section *section, char *erreur, size_t tailleErreur) {
    const Element *element;
    int indice;
    int destination;
    int i;

    for (i = 0; i < section->largeur * section->hauteur; i++) {
        if (section->decor[i] != DECOR_PORTE) {
            continue;
        }
        indice = sectionIndiceElement(section, i % section->largeur, i / section->largeur);
        if (indice < 0 || section->elements[indice].type != ELEM_PORTE) {
            carteEcrireErreur(erreur, tailleErreur, "section %s : porte (%d, %d) sans destination", section->nom,
                              i % section->largeur, i / section->largeur);
            return 0;
        }
    }
    for (i = 0; i < section->nbElements; i++) {
        element = &section->elements[i];
        if (element->type != ELEM_PORTE) {
            continue;
        }
        destination = mondeIndiceSection(monde, element->sectionDestination);
        if (destination < 0) {
            carteEcrireErreur(erreur, tailleErreur, "section %s : la porte (%d, %d) mene a une section inconnue : %s",
                              section->nom, element->x, element->y, element->sectionDestination);
            return 0;
        }
        if (!sectionPointFranchissableAPied(&monde->sections[destination], element->xArrivee, element->yArrivee)) {
            carteEcrireErreur(erreur, tailleErreur, "section %s : la porte (%d, %d) mene a une tuile infranchissable",
                              section->nom, element->x, element->y);
            return 0;
        }
    }
    return 1;
}

Direction directionOpposee(Direction direction) {
    switch (direction) {
        case DIR_GAUCHE:
            return DIR_DROITE;
        case DIR_DROITE:
            return DIR_GAUCHE;
        case DIR_HAUT:
            return DIR_BAS;
        default:
            return DIR_HAUT;
    }
}

/* 3.3 : deux sections voisines le sont dans les deux sens, sinon on entrerait sans pouvoir revenir. */
static int mondeVerifierVoisins(const Monde *monde, int indice, char *erreur, size_t tailleErreur) {
    const Section *section = &monde->sections[indice];
    const Section *voisine;
    int direction;

    for (direction = 0; direction < 4; direction++) {
        voisine = mondeSection(monde, section->voisins[direction]);
        if (voisine != NULL && voisine->voisins[directionOpposee((Direction)direction)] != indice) {
            carteEcrireErreur(erreur, tailleErreur, "section %s : la voisine %s ne renvoie pas vers elle (lien a sens unique)",
                              section->nom, voisine->nom);
            return 0;
        }
    }
    return 1;
}

int mondeVerifier(const Monde *monde, char *erreur, size_t tailleErreur) {
    const Section *depart;
    int i;

    if (monde == NULL) {
        carteEcrireErreur(erreur, tailleErreur, "monde absent");
        return 0;
    }
    depart = mondeSection(monde, monde->sectionDepart);
    if (depart == NULL) {
        carteEcrireErreur(erreur, tailleErreur, "depart non defini");
        return 0;
    }
    if (!sectionPointFranchissableAPied(depart, monde->xDepart, monde->yDepart)) {
        carteEcrireErreur(erreur, tailleErreur, "le depart n'est pas sur une tuile franchissable a pied");
        return 0;
    }
    for (i = 0; i < monde->nbSections; i++) {
        if (!mondeVerifierPortes(monde, &monde->sections[i], erreur, tailleErreur)
            || !mondeVerifierVoisins(monde, i, erreur, tailleErreur)) {
            return 0;
        }
    }
    return 1;
}

/* ---------------------------------------------------------------- requetes */

int mondeIndiceSection(const Monde *monde, const char *nom) {
    int i;

    if (monde == NULL || nom == NULL) {
        return -1;
    }
    for (i = 0; i < monde->nbSections; i++) {
        if (textesEgaux(monde->sections[i].nom, nom)) {
            return i;
        }
    }
    return -1;
}

Section *mondeSection(const Monde *monde, int indice) {
    if (monde == NULL || indice < 0 || indice >= monde->nbSections) {
        return NULL;
    }
    return &monde->sections[indice];
}

int sectionDansLimites(const Section *section, int x, int y) {
    return section != NULL && x >= 0 && y >= 0 && x < section->largeur && y < section->hauteur;
}

TypeSol sectionSol(const Section *section, int x, int y) {
    if (!sectionDansLimites(section, x, y)) {
        return SOL_VIDE;
    }
    return section->sol[y * section->largeur + x];
}

TypeDecor sectionDecor(const Section *section, int x, int y) {
    if (!sectionDansLimites(section, x, y)) {
        return DECOR_AUCUN;
    }
    return section->decor[y * section->largeur + x];
}

int decorEstFouillable(TypeDecor decor) {
    return decor == DECOR_POUBELLE || decor == DECOR_BANC || decor == DECOR_BUISSON;
}

int decorBloque(TypeDecor decor) {
    /* Un type hors de l'enumeration n'est pas un decor : il ne bloque rien. */
    if ((int)decor < 0 || (int)decor >= NB_TYPES_DECOR) {
        return 0;
    }
    return decor != DECOR_AUCUN && decor != DECOR_ENTREE_ECOLE;
}

int sectionTuileFranchissable(const Section *section, int x, int y, ModeDeplacement mode) {
    if (!sectionDansLimites(section, x, y) || decorBloque(sectionDecor(section, x, y))) {
        return 0;
    }
    /* 3.2.2 : velo interdit en interieur, quel que soit le sol dessine dans la sous-section */
    if (mode == MODE_VELO && section->interieur) {
        return 0;
    }
    switch (sectionSol(section, x, y)) {
        case SOL_TROTTOIR:
        case SOL_HERBE:          /* reponse n. 13 : le velo n'est interdit qu'en interieur, pas dans les parcs */
        case SOL_QUAI:
        case SOL_PASSAGE_PIETON:
            return 1;
        case SOL_ROUTE:          /* reponse n. 8 : le pieton ne traverse qu'au passage, le velo va ou il veut */
            return mode == MODE_VELO;
        case SOL_INTERIEUR:      /* 3.2.2 : velo interdit en interieur */
            return mode == MODE_PIED;
        default:                 /* SOL_VIDE, SOL_EAU */
            return 0;
    }
}

int sectionIndiceElement(const Section *section, int x, int y) {
    int i;

    if (section == NULL) {
        return -1;
    }
    for (i = 0; i < section->nbElements; i++) {
        if (section->elements[i].x == x && section->elements[i].y == y) {
            return i;
        }
    }
    return -1;
}

int mondeTransition(const Monde *monde, int section, int x, int y, Direction direction, PositionTuile *arrivee) {
    const Section *origine = mondeSection(monde, section);
    const Section *voisine;
    PositionTuile position;

    if (origine == NULL || (int)direction < 0 || (int)direction >= NB_DIRECTIONS) {
        return 0;
    }
    voisine = mondeSection(monde, origine->voisins[direction]);
    if (voisine == NULL) {
        return 0;
    }
    /* 3.3 : la coordonnee le long du bord est conservee, ramenee dans la grille voisine. */
    position.section = origine->voisins[direction];
    position.x = bornerEntier(x, 0, voisine->largeur - 1);
    position.y = bornerEntier(y, 0, voisine->hauteur - 1);
    switch (direction) {
        case DIR_DROITE:
            position.x = 0;
            break;
        case DIR_GAUCHE:
            position.x = voisine->largeur - 1;
            break;
        case DIR_BAS:
            position.y = 0;
            break;
        default:
            position.y = voisine->hauteur - 1;
            break;
    }
    if (arrivee != NULL) {
        *arrivee = position;
    }
    return 1;
}

int mondeTrouverEcole(const Monde *monde, PositionTuile *position) {
    const Section *section;
    int s;
    int i;

    if (monde == NULL) {
        return 0;
    }
    /* Les cases sont rangees ligne par ligne : la premiere trouvee est la plus haute, puis la plus a gauche. */
    for (s = 0; s < monde->nbSections; s++) {
        section = &monde->sections[s];
        for (i = 0; i < section->largeur * section->hauteur; i++) {
            if (section->decor[i] != DECOR_ENTREE_ECOLE) {
                continue;
            }
            if (position != NULL) {
                position->section = s;
                position->x = i % section->largeur;
                position->y = i / section->largeur;
            }
            return 1;
        }
    }
    return 0;
}
