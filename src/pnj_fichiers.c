#include "pnj.h"

#include <errno.h>
#include <limits.h>
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "utilitaires.h"

/*
 * Lecture des PNJ (3.4.3 ; 3.5.4 : le profil est "stocke dans la structure du PNJ et charge avec la carte").
 * Le format est provisoire (P19) : c'est le seul fichier qui le connait. Le contenu reel n'est pas
 * construit (P21) : seuls des fichiers d'essai existent.
 */

#define PNJ_TAILLE_CAUSE 256        /* cause d'une erreur de ligne, '\0' compris ; coupee proprement au-dela */
#define PNJ_MAX_MOTS 4              /* "mission livrer <OBJET> <recompense> <destinataire>" est la plus longue */
#define PNJ_CAPACITE_INITIALE 8     /* PNJ alloues d'emblee ; le tableau double ensuite */
#define PNJ_TAILLE_BLOC 4096        /* le fichier est lu par blocs de cette taille */
#define PNJ_SEPARATEURS " \t"

/* Mots du fichier, dans l'ordre des enumerations. */
static const char *const MOTS_TYPES[] = { "passant", "commercant", "informateur", "mission", "duelliste", "rival" };
static const char *const MOTS_PROFILS[] = { "aleatoire", "biaise", "reactif" };
static const char *const MOTS_COUPS[] = { "pierre", "feuille", "ciseaux" };
static const char *const MOTS_CONDITIONS[] = { "aucune", "payer", "mission", "duel" };
static const char *const MOTS_MISSIONS[] = { "", "livrer", "retrouver" };
static const char *const MOTS_ENJEUX[] = { "argent", "objet", "passage", "temps" };

#define NB_MOTS(tableau) ((int)(sizeof(tableau) / sizeof(tableau)[0]))

_Static_assert(NB_MOTS(MOTS_TYPES) == PNJ_RIVAL + 1, "un mot par TypePnj");
_Static_assert(NB_MOTS(MOTS_PROFILS) == REACTIF + 1, "un mot par PnjProfil");
_Static_assert(NB_MOTS(MOTS_COUPS) == CISEAUX + 1, "un mot par Coup");
_Static_assert(NB_MOTS(MOTS_CONDITIONS) == CONDITION_DUEL + 1, "un mot par Condition");
_Static_assert(NB_MOTS(MOTS_MISSIONS) == MISSION_RETROUVER + 1, "un mot par TypeMission");
_Static_assert(NB_MOTS(MOTS_ENJEUX) == ENJEU_TEMPS + 1, "un mot par TypeEnjeu");

/* Les instructions d'un bloc, dans l'ordre de la table INSTRUCTIONS. */
typedef enum {
    INSTR_NOM, INSTR_TYPE, INSTR_POSITION, INSTR_PHRASE, INSTR_VEND, INSTR_INDICE, INSTR_INDICE_CONDITION,
    INSTR_MISSION, INSTR_MISSION_TEXTE, INSTR_DUEL, INSTR_ENJEU, INSTR_BOURSE, INSTR_CARTE, NB_INSTRUCTIONS
} Instruction;

typedef struct {
    Pnj *pnjs;                      /* PNJ deja lus, puis celui du bloc en cours (pnjs[nb]) */
    int *lignesMission;             /* ligne de l'instruction "mission" de chaque PNJ, 0 si aucune */
    int nb;                         /* PNJ termines (bloc ferme par "fin") */
    int capacite;
    const Monde *monde;
    int dansBloc;                   /* 1 entre "pnj" et "fin" */
    int numero;                     /* numero de la ligne lue */
    int ligneErreur;                /* ligne citee par l'erreur : la ligne lue, ou l'instruction fautive */
    int lignePnj;                   /* ligne "pnj" du bloc en cours */
    int lignes[NB_INSTRUCTIONS];    /* bloc en cours : premiere ligne de chaque instruction, 0 si absente */
} LecturePnj;

/*
 * Lit une instruction du bloc en cours dans p. mots : les arguments (pour un texte, mots[0] est le texte
 * entier et nbMots vaut 1). Retourne 1 si valide ; 0 sinon, avec la cause, ou cause vide si c'est la
 * syntaxe qui est fausse (le message rappelle alors la syntaxe attendue).
 */
typedef int (*LireInstruction)(LecturePnj *l, Pnj *p, char **mots, int nbMots, char *cause, size_t tailleCause);

typedef struct {
    const char *mot;
    int estTexte;                   /* 1 : texte jusqu'a la fin de la ligne ; 0 : mots separes */
    int unique;                     /* 1 : au plus une fois par bloc */
    const char *syntaxe;
    LireInstruction lire;
} DescriptionInstruction;

/* ---------------------------------------------------------------- outils de lecture */

/*
 * texte vient d'etre coupe a longueur octets par vsnprintf. Si la coupe a laisse le dernier caractere
 * UTF-8 incomplet (son octet de tete annonce plus d'octets de suite qu'il n'en reste), ce caractere est
 * retire en entier, comme le fait copierTexte : le message reste de l'UTF-8 valide.
 */
static void pnjTerminerUtf8(char *texte, size_t longueur) {
    size_t tete = longueur;
    unsigned char octet;
    size_t attendus;

    /* un caractere UTF-8 a au plus 3 octets de suite (10xxxxxx) apres son octet de tete */
    while (tete > 0 && longueur - tete < 3 && ((unsigned char)texte[tete - 1] & 0xC0) == 0x80) {
        tete--;
    }
    if (tete == 0) {
        return;
    }
    tete--;
    octet = (unsigned char)texte[tete];
    if ((octet & 0xE0) == 0xC0) {
        attendus = 1;
    } else if ((octet & 0xF0) == 0xE0) {
        attendus = 2;
    } else if ((octet & 0xF8) == 0xF0) {
        attendus = 3;
    } else {
        attendus = 0;
    }
    if (longueur - tete - 1 < attendus) {
        texte[tete] = '\0';
    }
}

/*
 * Ecrit un message formate dans erreur, sans deborder et toujours termine. Ne fait rien si erreur est NULL
 * ou de taille 0. Le message est formate directement dans erreur (aucun tampon intermediaire, donc aucune
 * coupe plus courte que taille - 1) ; s'il est coupe, il ne finit jamais par un caractere accentue a moitie.
 */
static void pnjEcrireErreur(char *erreur, size_t taille, const char *format, ...) {
    va_list arguments;
    int ecrits;

    if (erreur == NULL || taille == 0) {
        return;
    }
    va_start(arguments, format);
    ecrits = vsnprintf(erreur, taille, format, arguments);
    va_end(arguments);
    if (ecrits < 0) {
        erreur[0] = '\0';
    } else if ((size_t)ecrits >= taille) {
        pnjTerminerUtf8(erreur, taille - 1);
    }
}

/*
 * Termine sur place la ligne qui commence a *curseur ("\n" ou "\r\n") et avance *curseur a la suivante.
 * Retourne le debut de la ligne, NULL a la fin du texte. Aucune longueur maximale : seuls les champs du
 * PNJ sont bornes, chacun par sa propre verification.
 */
static char *pnjLigneSuivante(char **curseur) {
    char *debut = *curseur;
    size_t longueur = strcspn(debut, "\n");

    if (*debut == '\0') {
        return NULL;
    }
    *curseur = debut[longueur] == '\n' ? debut + longueur + 1 : debut + longueur;
    if (longueur > 0 && debut[longueur - 1] == '\r') {
        longueur--;
    }
    debut[longueur] = '\0';
    return debut;
}

/* Decoupe texte en mots (separateurs remplaces par '\0'). Nombre de mots, -1 s'il y en a plus que maxMots. */
static int pnjDecouperMots(char *texte, char **mots, int maxMots) {
    char *p = texte + strspn(texte, PNJ_SEPARATEURS);
    int nbMots = 0;

    while (*p != '\0') {
        if (nbMots >= maxMots) {
            return -1;
        }
        mots[nbMots] = p;
        nbMots++;
        p += strcspn(p, PNJ_SEPARATEURS);
        if (*p != '\0') {
            *p = '\0';
            p++;
            p += strspn(p, PNJ_SEPARATEURS);
        }
    }
    return nbMots;
}

/* Indice de mot dans la liste, -1 s'il n'y figure pas. */
static int pnjIndiceMot(const char *const *liste, int taille, const char *mot) {
    int i;

    for (i = 0; i < taille; i++) {
        if (textesEgaux(liste[i], mot)) {
            return i;
        }
    }
    return -1;
}

/* Lit un mot entierement compose d'un entier en base 10 qui tient dans un int. 1 si valide, 0 sinon. */
static int pnjLireEntier(const char *mot, int *valeur) {
    char *fin;
    long long lu;

    if (mot == NULL || mot[0] == '\0') {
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

/* Contrat de pnjLireTexte : "prix, stock, recompense et mise >= 0". quoi nomme la valeur dans le message. */
static int pnjLirePositif(const char *mot, const char *quoi, int *valeur, char *cause, size_t tailleCause) {
    if (!pnjLireEntier(mot, valeur) || *valeur < 0) {
        pnjEcrireErreur(cause, tailleCause, "%s invalide (entier >= 0 attendu) : %s", quoi, mot);
        return 0;
    }
    return 1;
}

/* Identifiant d'objet connu du catalogue (objets.h). */
static int pnjLireObjet(const char *mot, TypeObjet *objet, char *cause, size_t tailleCause) {
    *objet = objetDepuisIdentifiant(mot);
    if (*objet == OBJET_AUCUN) {
        pnjEcrireErreur(cause, tailleCause, "objet inconnu : %s", mot);
        return 0;
    }
    return 1;
}

/* Copie un texte qui doit tenir en entier dans destination (jamais tronque en silence). */
static int pnjCopierEntier(char *destination, size_t taille, const char *texte, char *cause, size_t tailleCause) {
    if (strlen(texte) >= taille) {
        pnjEcrireErreur(cause, tailleCause, "texte trop long (%u octets au plus) : %s", (unsigned)(taille - 1), texte);
        return 0;
    }
    copierTexte(destination, taille, texte);
    return 1;
}

/*
 * Lit "aucune | payer <prix> | mission | duel" (indice_condition et carte). Retourne 1 si valide ; 0 avec
 * cause vide si la syntaxe est fausse.
 */
static int pnjLireCondition(char **mots, int nbMots, Condition *condition, int *prix, char *cause, size_t tailleCause) {
    int indice = pnjIndiceMot(MOTS_CONDITIONS, NB_MOTS(MOTS_CONDITIONS), mots[0]);

    if (indice < 0) {
        return 0;
    }
    *condition = (Condition)indice;
    if (*condition == CONDITION_PAYER) {
        return nbMots == 2 && pnjLirePositif(mots[1], "prix", prix, cause, tailleCause);
    }
    return nbMots == 1;
}

/* ---------------------------------------------------------------- instructions d'un bloc */

static int pnjLireNom(LecturePnj *l, Pnj *p, char **mots, int nbMots, char *cause, size_t tailleCause) {
    (void)l;
    (void)nbMots;
    return pnjCopierEntier(p->nom, sizeof p->nom, mots[0], cause, tailleCause);
}

static int pnjLireType(LecturePnj *l, Pnj *p, char **mots, int nbMots, char *cause, size_t tailleCause) {
    int indice = pnjIndiceMot(MOTS_TYPES, NB_MOTS(MOTS_TYPES), mots[0]);

    (void)l;
    (void)cause;
    (void)tailleCause;
    if (nbMots != 1 || indice < 0) {
        return 0;
    }
    p->type = (TypePnj)indice;
    return 1;
}

/* Contrat : "la position est une tuile franchissable a pied d'une section existante". */
static int pnjLirePosition(LecturePnj *l, Pnj *p, char **mots, int nbMots, char *cause, size_t tailleCause) {
    int section;

    if (nbMots != 3) {
        return 0;
    }
    section = mondeIndiceSection(l->monde, mots[0]);
    if (section < 0) {
        pnjEcrireErreur(cause, tailleCause, "section inconnue : %s", mots[0]);
        return 0;
    }
    if (!pnjLireEntier(mots[1], &p->x) || !pnjLireEntier(mots[2], &p->y)) {
        pnjEcrireErreur(cause, tailleCause, "coordonnees invalides");
        return 0;
    }
    if (!sectionTuileFranchissable(mondeSection(l->monde, section), p->x, p->y, MODE_PIED)) {
        pnjEcrireErreur(cause, tailleCause, "la tuile (%d, %d) de %s n'est pas franchissable a pied", p->x, p->y,
                        mots[0]);
        return 0;
    }
    p->section = section;
    return 1;
}

/* 3.4.3 : "un PNJ ne parle jamais plus de 3 phrases d'affilee sans proposer un choix". */
static int pnjLirePhrase(LecturePnj *l, Pnj *p, char **mots, int nbMots, char *cause, size_t tailleCause) {
    (void)l;
    (void)nbMots;
    if (p->nbPhrases >= MAX_PHRASES_SANS_CHOIX) {
        pnjEcrireErreur(cause, tailleCause, "plus de %d phrases d'affilee", MAX_PHRASES_SANS_CHOIX);
        return 0;
    }
    if (!pnjCopierEntier(p->phrases[p->nbPhrases], sizeof p->phrases[p->nbPhrases], mots[0], cause, tailleCause)) {
        return 0;
    }
    p->nbPhrases++;
    return 1;
}

/* vend <OBJET> <prix> <stock> : 3.4.3, stock et prix fixes. "commercant seulement" est verifie a "fin". */
static int pnjLireVend(LecturePnj *l, Pnj *p, char **mots, int nbMots, char *cause, size_t tailleCause) {
    Article *article;

    (void)l;
    if (nbMots != 3) {
        return 0;
    }
    if (p->nbArticles >= MAX_ARTICLES) {
        pnjEcrireErreur(cause, tailleCause, "plus de %d articles", MAX_ARTICLES);
        return 0;
    }
    article = &p->articles[p->nbArticles];
    if (!pnjLireObjet(mots[0], &article->objet, cause, tailleCause)
        || !pnjLirePositif(mots[1], "prix", &article->prix, cause, tailleCause)
        || !pnjLirePositif(mots[2], "stock", &article->stock, cause, tailleCause)) {
        return 0;
    }
    p->nbArticles++;
    return 1;
}

static int pnjLireIndice(LecturePnj *l, Pnj *p, char **mots, int nbMots, char *cause, size_t tailleCause) {
    (void)l;
    (void)nbMots;
    if (!pnjCopierEntier(p->texteIndice, sizeof p->texteIndice, mots[0], cause, tailleCause)) {
        return 0;
    }
    p->aIndice = 1;
    return 1;
}

/* 3.2.1 : un indice "est obtenu contre de l'argent, une petite mission ou une victoire en duel". */
static int pnjLireIndiceCondition(LecturePnj *l, Pnj *p, char **mots, int nbMots, char *cause, size_t tailleCause) {
    (void)l;
    return pnjLireCondition(mots, nbMots, &p->conditionIndice, &p->prixIndice, cause, tailleCause);
}

/* mission <livrer|retrouver> <OBJET> <recompense> [<destinataire>] (3.2.2). */
static int pnjLireMission(LecturePnj *l, Pnj *p, char **mots, int nbMots, char *cause, size_t tailleCause) {
    int type = pnjIndiceMot(MOTS_MISSIONS, NB_MOTS(MOTS_MISSIONS), mots[0]);

    /* livrer prend un destinataire, retrouver n'en prend pas */
    if ((type == MISSION_LIVRER && nbMots != 4) || (type == MISSION_RETROUVER && nbMots != 3)
        || (type != MISSION_LIVRER && type != MISSION_RETROUVER)) {
        return 0;
    }
    if (!pnjLireObjet(mots[1], &p->objetMission, cause, tailleCause)) {
        return 0;
    }
    if (!objetInfo(p->objetMission)->estMission) {
        pnjEcrireErreur(cause, tailleCause, "%s n'est pas un objet de mission", mots[1]);
        return 0;
    }
    if (!pnjLirePositif(mots[2], "recompense", &p->recompense, cause, tailleCause)) {
        return 0;
    }
    if (type == MISSION_LIVRER) {
        if (textesEgaux(mots[3], p->identifiant)) {
            pnjEcrireErreur(cause, tailleCause, "le destinataire ne peut pas etre le PNJ lui-meme");
            return 0;
        }
        /* son existence est verifiee a la fin du texte : il peut etre decrit plus bas */
        if (!pnjCopierEntier(p->destinataire, sizeof p->destinataire, mots[3], cause, tailleCause)) {
            return 0;
        }
    }
    p->typeMission = (TypeMission)type;
    l->lignesMission[l->nb] = l->numero;
    return 1;
}

static int pnjLireMissionTexte(LecturePnj *l, Pnj *p, char **mots, int nbMots, char *cause, size_t tailleCause) {
    (void)l;
    (void)nbMots;
    return pnjCopierEntier(p->texteMission, sizeof p->texteMission, mots[0], cause, tailleCause);
}

/* duel <aleatoire | biaise <coup> | reactif> : le profil du 3.5.4, stocke dans le PNJ. */
static int pnjLireDuel(LecturePnj *l, Pnj *p, char **mots, int nbMots, char *cause, size_t tailleCause) {
    int profil = pnjIndiceMot(MOTS_PROFILS, NB_MOTS(MOTS_PROFILS), mots[0]);
    int coup = PIERRE;

    (void)l;
    (void)cause;
    (void)tailleCause;
    if (profil < 0 || nbMots != (profil == BIAISE ? 2 : 1)) {
        return 0;
    }
    if (profil == BIAISE) {
        coup = pnjIndiceMot(MOTS_COUPS, NB_MOTS(MOTS_COUPS), mots[1]);
        if (coup < 0) {
            return 0;
        }
    }
    p->peutDueller = 1;
    p->profil = (PnjProfil)profil;
    p->coupFavori = (Coup)coup;
    return 1;
}

/* enjeu <argent <n> | objet <OBJET> | passage | temps> : les lignes du tableau 3.5.5 (P14). */
static int pnjLireEnjeu(LecturePnj *l, Pnj *p, char **mots, int nbMots, char *cause, size_t tailleCause) {
    int type = pnjIndiceMot(MOTS_ENJEUX, NB_MOTS(MOTS_ENJEUX), mots[0]);

    (void)l;
    if (type < 0 || nbMots != (type == ENJEU_ARGENT || type == ENJEU_OBJET ? 2 : 1)) {
        return 0;
    }
    p->enjeu.type = (TypeEnjeu)type;
    if (type == ENJEU_ARGENT) {
        return pnjLirePositif(mots[1], "mise", &p->enjeu.valeur, cause, tailleCause);
    }
    if (type == ENJEU_OBJET) {
        return pnjLireObjet(mots[1], &p->enjeu.objet, cause, tailleCause);
    }
    return 1;
}

/*
 * bourse <n> : total que ce PNJ peut perdre en duels d'argent (reponse de Constantin n. 12). L'enjeu peut
 * etre donne plus bas : "enjeu d'argent" et "au moins la mise" sont verifies a "fin".
 */
static int pnjLireBourse(LecturePnj *l, Pnj *p, char **mots, int nbMots, char *cause, size_t tailleCause) {
    (void)l;
    if (nbMots != 1) {
        return 0;
    }
    return pnjLirePositif(mots[0], "bourse", &p->bourse, cause, tailleCause);
}

/* carte <payer <prix> | duel> : 3.2.1, cas 2 "confiee a un PNJ" (payer, ou gagner un duel). */
static int pnjLireCarte(LecturePnj *l, Pnj *p, char **mots, int nbMots, char *cause, size_t tailleCause) {
    (void)l;
    if (!pnjLireCondition(mots, nbMots, &p->conditionCarte, &p->prixCarte, cause, tailleCause)) {
        return 0;
    }
    if (p->conditionCarte != CONDITION_PAYER && p->conditionCarte != CONDITION_DUEL) {
        return 0;
    }
    p->detientCarte = 1;
    return 1;
}

/* Table des instructions d'un bloc, indexee par Instruction. */
static const DescriptionInstruction INSTRUCTIONS[NB_INSTRUCTIONS] = {
    [INSTR_NOM] = { "nom", 1, 1, "nom <texte>", pnjLireNom },
    [INSTR_TYPE] = { "type", 0, 1, "type <passant|commercant|informateur|mission|duelliste|rival>", pnjLireType },
    [INSTR_POSITION] = { "position", 0, 1, "position <section> <x> <y>", pnjLirePosition },
    [INSTR_PHRASE] = { "phrase", 1, 0, "phrase <texte>", pnjLirePhrase },
    [INSTR_VEND] = { "vend", 0, 0, "vend <OBJET> <prix> <stock>", pnjLireVend },
    [INSTR_INDICE] = { "indice", 1, 1, "indice <texte>", pnjLireIndice },
    [INSTR_INDICE_CONDITION] = { "indice_condition", 0, 1, "indice_condition <aucune | payer <prix> | mission | duel>",
                                 pnjLireIndiceCondition },
    [INSTR_MISSION] = { "mission", 0, 1, "mission <livrer|retrouver> <OBJET> <recompense> [<destinataire>]",
                        pnjLireMission },
    [INSTR_MISSION_TEXTE] = { "mission_texte", 1, 1, "mission_texte <texte>", pnjLireMissionTexte },
    [INSTR_DUEL] = { "duel", 0, 1, "duel <aleatoire | biaise <pierre|feuille|ciseaux> | reactif>", pnjLireDuel },
    [INSTR_ENJEU] = { "enjeu", 0, 1, "enjeu <argent <n> | objet <OBJET> | passage | temps>", pnjLireEnjeu },
    [INSTR_BOURSE] = { "bourse", 0, 1, "bourse <n>", pnjLireBourse },
    [INSTR_CARTE] = { "carte", 0, 1, "carte <payer <prix> | duel>", pnjLireCarte }
};

/* Indice de l'instruction nommee mot dans INSTRUCTIONS, -1 si inconnue. */
static int pnjChercherInstruction(const char *mot) {
    int i;

    for (i = 0; i < NB_INSTRUCTIONS; i++) {
        if (textesEgaux(INSTRUCTIONS[i].mot, mot)) {
            return i;
        }
    }
    return -1;
}

/* Execute l'instruction mot (arguments : reste de la ligne) sur le PNJ du bloc en cours. */
static int pnjExecuterInstruction(LecturePnj *l, const char *mot, char *reste, char *cause, size_t tailleCause) {
    const DescriptionInstruction *description;
    char *mots[PNJ_MAX_MOTS];
    int indice = pnjChercherInstruction(mot);
    int nbMots;

    if (indice < 0 && textesEgaux(mot, "pnj")) {
        pnjEcrireErreur(cause, tailleCause, "bloc \"pnj\" precedent sans \"fin\"");
        return 0;
    }
    if (indice < 0) {
        pnjEcrireErreur(cause, tailleCause, "instruction inconnue : %s", mot);
        return 0;
    }
    description = &INSTRUCTIONS[indice];
    if (description->unique && l->lignes[indice] != 0) {
        pnjEcrireErreur(cause, tailleCause, "\"%s\" deja donne ligne %d", mot, l->lignes[indice]);
        return 0;
    }
    if (description->estTexte) {
        mots[0] = reste;
        nbMots = reste[0] != '\0' ? 1 : 0;
    } else {
        nbMots = pnjDecouperMots(reste, mots, PNJ_MAX_MOTS);
    }
    cause[0] = '\0';
    if (nbMots < 1 || !description->lire(l, &l->pnjs[l->nb], mots, nbMots, cause, tailleCause)) {
        if (cause[0] == '\0') {
            pnjEcrireErreur(cause, tailleCause, "syntaxe attendue : %s", description->syntaxe);
        }
        return 0;
    }
    if (l->lignes[indice] == 0) {
        l->lignes[indice] = l->numero;
    }
    return 1;
}

/* ---------------------------------------------------------------- blocs */

/* Agrandit les tableaux pour qu'un PNJ de plus tienne en pnjs[nb]. 0 si l'allocation echoue. */
static int pnjAgrandir(LecturePnj *l) {
    Pnj *pnjs;
    int *lignes;
    int nouvelle;

    if (l->nb < l->capacite) {
        return 1;
    }
    if (l->capacite > INT_MAX / 2 || (size_t)l->capacite > SIZE_MAX / 2 / sizeof *pnjs) {
        return 0;
    }
    nouvelle = l->capacite * 2;
    pnjs = realloc(l->pnjs, (size_t)nouvelle * sizeof *pnjs);
    if (pnjs == NULL) {
        return 0;
    }
    l->pnjs = pnjs;
    lignes = realloc(l->lignesMission, (size_t)nouvelle * sizeof *lignes);
    if (lignes == NULL) {
        return 0;
    }
    l->lignesMission = lignes;
    l->capacite = nouvelle;
    return 1;
}

/* PNJ vide avec les valeurs par defaut du contrat : indice sans contrepartie, enjeu ENJEU_TEMPS, aucune mission. */
static void pnjInitialiser(Pnj *p, const char *identifiant) {
    memset(p, 0, sizeof *p);
    copierTexte(p->identifiant, sizeof p->identifiant, identifiant);
    p->type = PNJ_PASSANT;
    p->section = -1;
    p->conditionIndice = CONDITION_AUCUNE;
    p->typeMission = MISSION_AUCUNE;
    p->objetMission = OBJET_AUCUN;
    p->etatMission = MISSION_NON_COMMENCEE;
    p->profil = ALEATOIRE;
    p->coupFavori = PIERRE;
    p->enjeu.type = ENJEU_TEMPS;
    p->enjeu.valeur = 0;
    p->enjeu.objet = OBJET_AUCUN;
    p->tempsNeutre = 0.0;
    p->conditionCarte = CONDITION_AUCUNE;
}

/* pnj <identifiant> : ouvre un bloc. L'identifiant est unique. */
static int pnjOuvrirBloc(LecturePnj *l, const char *mot, char *reste, char *cause, size_t tailleCause) {
    char *mots[PNJ_MAX_MOTS];

    if (!textesEgaux(mot, "pnj")) {
        pnjEcrireErreur(cause, tailleCause, "instruction hors d'un bloc \"pnj\" : %s", mot);
        return 0;
    }
    if (pnjDecouperMots(reste, mots, PNJ_MAX_MOTS) != 1) {
        pnjEcrireErreur(cause, tailleCause, "syntaxe attendue : pnj <identifiant>");
        return 0;
    }
    if (strlen(mots[0]) >= MAX_NOM) {
        pnjEcrireErreur(cause, tailleCause, "identifiant trop long : %s", mots[0]);
        return 0;
    }
    if (pnjIndice(l->pnjs, l->nb, mots[0]) >= 0) {
        pnjEcrireErreur(cause, tailleCause, "identifiant deja pris : %s", mots[0]);
        return 0;
    }
    if (!pnjAgrandir(l)) {
        pnjEcrireErreur(cause, tailleCause, "allocation impossible");
        return 0;
    }
    pnjInitialiser(&l->pnjs[l->nb], mots[0]);
    l->lignesMission[l->nb] = 0;
    memset(l->lignes, 0, sizeof l->lignes);
    l->dansBloc = 1;
    l->lignePnj = l->numero;
    return 1;
}

/* Refuse le bloc en citant la ligne de l'instruction fautive. Retourne 0. */
static int pnjRefuser(LecturePnj *l, int ligne, const char *message, char *cause, size_t tailleCause) {
    l->ligneErreur = ligne;
    copierTexte(cause, tailleCause, message);
    return 0;
}

/* Contrat : "nom, type et position obligatoires". */
static int pnjVerifierObligatoires(LecturePnj *l, char *cause, size_t tailleCause) {
    static const Instruction OBLIGATOIRES[] = { INSTR_NOM, INSTR_TYPE, INSTR_POSITION };
    int i;

    for (i = 0; i < NB_MOTS(OBLIGATOIRES); i++) {
        if (l->lignes[OBLIGATOIRES[i]] == 0) {
            pnjEcrireErreur(cause, tailleCause, "pnj %s : \"%s\" manquant", l->pnjs[l->nb].identifiant,
                            INSTRUCTIONS[OBLIGATOIRES[i]].mot);
            return 0;
        }
    }
    return 1;
}

/* Les controles du contrat qui portent sur plusieurs instructions du bloc, donnees dans n'importe quel ordre. */
static int pnjVerifierCoherence(LecturePnj *l, const Pnj *p, char *cause, size_t tailleCause) {
    const int *lignes = l->lignes;
    int aDuel = lignes[INSTR_DUEL] != 0;

    if (lignes[INSTR_VEND] != 0 && p->type != PNJ_COMMERCANT) {
        return pnjRefuser(l, lignes[INSTR_VEND], "\"vend\" est reserve au type commercant", cause, tailleCause);
    }
    if ((p->type == PNJ_DUELLISTE || p->type == PNJ_RIVAL) && !aDuel) {
        return pnjRefuser(l, lignes[INSTR_TYPE], "les types duelliste et rival exigent \"duel\"", cause, tailleCause);
    }
    if (lignes[INSTR_ENJEU] != 0 && !aDuel) {
        return pnjRefuser(l, lignes[INSTR_ENJEU], "\"enjeu\" exige \"duel\"", cause, tailleCause);
    }
    if (p->conditionIndice == CONDITION_MISSION && p->typeMission == MISSION_AUCUNE) {
        return pnjRefuser(l, lignes[INSTR_INDICE_CONDITION], "\"indice_condition mission\" exige une mission sur ce PNJ",
                          cause, tailleCause);
    }
    if (p->conditionIndice == CONDITION_DUEL && !aDuel) {
        return pnjRefuser(l, lignes[INSTR_INDICE_CONDITION], "\"indice_condition duel\" exige \"duel\"", cause,
                          tailleCause);
    }
    if (p->detientCarte && p->conditionCarte == CONDITION_DUEL && !aDuel) {
        return pnjRefuser(l, lignes[INSTR_CARTE], "\"carte duel\" exige \"duel\"", cause, tailleCause);
    }
    return 1;
}

/*
 * Contrat : "bourse" exige un enjeu d'argent et une valeur au moins egale a la mise. Sans "bourse", la
 * bourse vaut la mise (une seule victoire payante) ; pour un autre enjeu, la mise et donc la bourse valent 0.
 */
static int pnjVerifierBourse(LecturePnj *l, Pnj *p, char *cause, size_t tailleCause) {
    int ligne = l->lignes[INSTR_BOURSE];

    if (ligne == 0) {
        p->bourse = p->enjeu.valeur;
        return 1;
    }
    if (p->enjeu.type != ENJEU_ARGENT) {
        return pnjRefuser(l, ligne, "\"bourse\" exige \"enjeu argent\"", cause, tailleCause);
    }
    if (p->bourse < p->enjeu.valeur) {
        l->ligneErreur = ligne;
        pnjEcrireErreur(cause, tailleCause, "bourse inferieure a la mise (%d < %d)", p->bourse, p->enjeu.valeur);
        return 0;
    }
    return 1;
}

/* Contrat : "deux PNJ ne partagent pas une tuile". */
static int pnjVerifierTuileLibre(LecturePnj *l, const Pnj *p, char *cause, size_t tailleCause) {
    int j;

    for (j = 0; j < l->nb; j++) {
        if (l->pnjs[j].section == p->section && l->pnjs[j].x == p->x && l->pnjs[j].y == p->y) {
            l->ligneErreur = l->lignes[INSTR_POSITION];
            pnjEcrireErreur(cause, tailleCause, "la tuile (%d, %d) est deja occupee par %s", p->x, p->y,
                            l->pnjs[j].identifiant);
            return 0;
        }
    }
    return 1;
}

/* fin : controle le bloc puis l'ajoute aux PNJ lus. */
static int pnjFermerBloc(LecturePnj *l, const char *reste, char *cause, size_t tailleCause) {
    Pnj *p = &l->pnjs[l->nb];

    if (reste[0] != '\0') {
        pnjEcrireErreur(cause, tailleCause, "syntaxe attendue : fin");
        return 0;
    }
    if (!pnjVerifierObligatoires(l, cause, tailleCause) || !pnjVerifierCoherence(l, p, cause, tailleCause)
        || !pnjVerifierBourse(l, p, cause, tailleCause) || !pnjVerifierTuileLibre(l, p, cause, tailleCause)) {
        return 0;
    }
    l->nb++;
    l->dansBloc = 0;
    return 1;
}

/* ---------------------------------------------------------------- texte complet */

/* Une ligne du texte : ignoree (vide, commentaire), ouverture ou fermeture de bloc, ou instruction. */
static int pnjTraiterLigne(LecturePnj *l, char *ligne, char *cause, size_t tailleCause) {
    char *mot = ligne + strspn(ligne, PNJ_SEPARATEURS);
    char *reste = mot + strcspn(mot, PNJ_SEPARATEURS);

    if (*mot == '\0' || *mot == '#') {
        return 1;
    }
    if (*reste != '\0') {
        *reste = '\0';
        reste++;
        reste += strspn(reste, PNJ_SEPARATEURS);
    }
    if (!l->dansBloc) {
        return pnjOuvrirBloc(l, mot, reste, cause, tailleCause);
    }
    if (textesEgaux(mot, "fin")) {
        return pnjFermerBloc(l, reste, cause, tailleCause);
    }
    return pnjExecuterInstruction(l, mot, reste, cause, tailleCause);
}

/*
 * Lit toutes les lignes de texte (une copie modifiable : chaque ligne y est terminee sur place). 1 si tout
 * est valide, 0 a la premiere erreur ("ligne N : cause" dans erreur).
 */
static int pnjLireLignes(LecturePnj *l, char *texte, char *erreur, size_t tailleErreur) {
    char *curseur = texte;
    char cause[PNJ_TAILLE_CAUSE];
    char *ligne;

    while ((ligne = pnjLigneSuivante(&curseur)) != NULL) {
        /* Le texte n'a pas de taille maximale : sans cette borne, numero (un int) deborderait au-dela de
         * INT_MAX lignes, ce qui est un comportement indefini. Le numero de la ligne refusee est ecrit en
         * long long, seul type ou INT_MAX + 1 tient a coup sur. */
        if (l->numero == INT_MAX) {
            pnjEcrireErreur(erreur, tailleErreur, "ligne %lld : texte trop long (plus de %d lignes)",
                            (long long)INT_MAX + 1, INT_MAX);
            return 0;
        }
        l->numero++;
        l->ligneErreur = l->numero;
        cause[0] = '\0';
        if (!pnjTraiterLigne(l, ligne, cause, sizeof cause)) {
            pnjEcrireErreur(erreur, tailleErreur, "ligne %d : %s", l->ligneErreur, cause);
            return 0;
        }
    }
    if (l->dansBloc) {
        pnjEcrireErreur(erreur, tailleErreur, "ligne %d : pnj %s : \"fin\" manquant", l->lignePnj,
                        l->pnjs[l->nb].identifiant);
        return 0;
    }
    return 1;
}

/* Contrat : "mission livrer exige un destinataire qui existe" (il peut etre decrit apres le donneur). */
static int pnjVerifierDestinataires(const LecturePnj *l, char *erreur, size_t tailleErreur) {
    int i;

    for (i = 0; i < l->nb; i++) {
        if (l->pnjs[i].typeMission == MISSION_LIVRER && pnjIndice(l->pnjs, l->nb, l->pnjs[i].destinataire) < 0) {
            pnjEcrireErreur(erreur, tailleErreur, "ligne %d : destinataire inconnu : %s", l->lignesMission[i],
                            l->pnjs[i].destinataire);
            return 0;
        }
    }
    return 1;
}

Pnj *pnjLireTexte(const char *texte, const Monde *monde, int *nbPnj, char *erreur, size_t tailleErreur) {
    LecturePnj lecture;
    char *copie;
    size_t taille;
    int valide;

    if (nbPnj != NULL) {
        *nbPnj = 0;
    }
    if (texte == NULL || monde == NULL || nbPnj == NULL) {
        pnjEcrireErreur(erreur, tailleErreur, "parametre absent");
        return NULL;
    }
    memset(&lecture, 0, sizeof lecture);
    lecture.monde = monde;
    lecture.capacite = PNJ_CAPACITE_INITIALE;
    lecture.pnjs = malloc(PNJ_CAPACITE_INITIALE * sizeof *lecture.pnjs);
    lecture.lignesMission = malloc(PNJ_CAPACITE_INITIALE * sizeof *lecture.lignesMission);
    /* copie modifiable du texte : les lignes y sont decoupees sur place, sans limite de longueur */
    taille = strlen(texte) + 1;
    copie = malloc(taille);
    valide = lecture.pnjs != NULL && lecture.lignesMission != NULL && copie != NULL;
    if (!valide) {
        pnjEcrireErreur(erreur, tailleErreur, "allocation impossible");
    } else {
        memcpy(copie, texte, taille);
    }
    valide = valide && pnjLireLignes(&lecture, copie, erreur, tailleErreur)
             && pnjVerifierDestinataires(&lecture, erreur, tailleErreur);
    free(copie);
    free(lecture.lignesMission);
    if (!valide) {
        free(lecture.pnjs);
        return NULL;
    }
    *nbPnj = lecture.nb;
    return lecture.pnjs;
}

/* ---------------------------------------------------------------- fichier */

/* Agrandit le tampon pour qu'il ait au moins PNJ_TAILLE_BLOC + 1 octets libres apres les taille premiers. */
static int pnjAgrandirTampon(char **texte, size_t *capacite, size_t taille) {
    char *agrandi;
    size_t nouvelle;

    if (*capacite - taille > PNJ_TAILLE_BLOC) {
        return 1;
    }
    if (*capacite > (SIZE_MAX - PNJ_TAILLE_BLOC - 1) / 2) {
        return 0;
    }
    nouvelle = *capacite * 2 + PNJ_TAILLE_BLOC + 1;
    agrandi = realloc(*texte, nouvelle);
    if (agrandi == NULL) {
        return 0;
    }
    *texte = agrandi;
    *capacite = nouvelle;
    return 1;
}

/*
 * Lit tout le fichier dans une chaine allouee et terminee (a liberer). 0 avec la cause dans erreur sinon.
 * La cause precede le chemin : un chemin trop long pour erreur ne peut couper que lui-meme.
 */
static int pnjLireFichier(const char *chemin, char **contenu, char *erreur, size_t tailleErreur) {
    FILE *fichier = fopen(chemin, "rb");
    char *texte = NULL;
    size_t capacite = 0;
    size_t taille = 0;
    size_t lus = PNJ_TAILLE_BLOC;

    *contenu = NULL;
    if (fichier == NULL) {
        pnjEcrireErreur(erreur, tailleErreur, "fichier introuvable ou illisible : %s", chemin);
        return 0;
    }
    while (lus == PNJ_TAILLE_BLOC) {
        if (!pnjAgrandirTampon(&texte, &capacite, taille)) {
            pnjEcrireErreur(erreur, tailleErreur, "allocation impossible : %s", chemin);
            free(texte);
            fclose(fichier);
            return 0;
        }
        lus = fread(texte + taille, 1, PNJ_TAILLE_BLOC, fichier);
        taille += lus;
    }
    if (ferror(fichier) || texte == NULL) {
        pnjEcrireErreur(erreur, tailleErreur, "lecture impossible : %s", chemin);
        free(texte);
        fclose(fichier);
        return 0;
    }
    fclose(fichier);
    texte[taille] = '\0';
    /* un octet nul couperait le texte sans que la suite soit lue : le fichier est refuse */
    if (memchr(texte, '\0', taille) != NULL) {
        pnjEcrireErreur(erreur, tailleErreur, "octet nul dans le fichier : %s", chemin);
        free(texte);
        return 0;
    }
    *contenu = texte;
    return 1;
}

Pnj *pnjCharger(const char *chemin, const Monde *monde, int *nbPnj, char *erreur, size_t tailleErreur) {
    char *texte;
    Pnj *pnjs;

    if (nbPnj != NULL) {
        *nbPnj = 0;
    }
    if (chemin == NULL) {
        pnjEcrireErreur(erreur, tailleErreur, "chemin absent");
        return NULL;
    }
    if (!pnjLireFichier(chemin, &texte, erreur, tailleErreur)) {
        return NULL;
    }
    pnjs = pnjLireTexte(texte, monde, nbPnj, erreur, tailleErreur);
    free(texte);
    return pnjs;
}

void pnjLiberer(Pnj *pnjs) {
    free(pnjs);
}
