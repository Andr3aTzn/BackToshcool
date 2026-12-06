#include "menus.h"

#include <stddef.h>

#include "utilitaires.h"

/* Disposition des entrees donnee par le contrat (menus.h), en pixels de l'ecran 1280 x 720. */
#define LARGEUR_ENTREE 480
#define HAUTEUR_ENTREE 56
#define Y_PREMIERE_ENTREE 300
#define PAS_ENTREES 72

/* Places des entrees communes au menu principal et au menu pause. */
#define ENTREE_PREMIERE 0       /* "Jouer" ou "Reprendre" */
#define ENTREE_CONTROLES 1
#define ENTREE_OPTIONS 2
#define ENTREE_QUITTER 3        /* "Quitter" ou "Quitter vers le menu principal" */

/* Places des entrees des autres ecrans. */
#define ENTREE_VOLUME_MUSIQUE 0
#define ENTREE_VOLUME_EFFETS 1
#define ENTREE_NON 0
#define ENTREE_OUI 1

static const char *const ENTREES_PRINCIPAL[] = { "Jouer", "Contrôles", "Options", "Quitter" };
static const char *const ENTREES_PAUSE[] = { "Reprendre", "Contrôles", "Options",
                                             "Quitter vers le menu principal" };
static const char *const ENTREES_CONTROLES[] = { "Retour" };
static const char *const ENTREES_OPTIONS[] = { "Volume de la musique", "Volume des effets", "Retour" };
static const char *const ENTREES_CONFIRMATION[] = { "Non", "Oui" };

#define NB_ELEMENTS(tableau) ((int)(sizeof tableau / sizeof tableau[0]))

typedef struct {
    const char *titre;
    const char *const *entrees;
    int nbEntrees;
} DescriptionEcran;

/* Dans l'ordre de l'enumeration EcranMenu. */
static const DescriptionEcran ECRANS[] = {
    { "BackToSchool", ENTREES_PRINCIPAL, NB_ELEMENTS(ENTREES_PRINCIPAL) },
    { "Pause", ENTREES_PAUSE, NB_ELEMENTS(ENTREES_PAUSE) },
    { "Contrôles", ENTREES_CONTROLES, NB_ELEMENTS(ENTREES_CONTROLES) },
    { "Options", ENTREES_OPTIONS, NB_ELEMENTS(ENTREES_OPTIONS) },
    { "Quitter la partie ?", ENTREES_CONFIRMATION, NB_ELEMENTS(ENTREES_CONFIRMATION) }
};

/* Description de l'ecran courant, NULL si l'ecran est hors limites. */
static const DescriptionEcran *menuDescriptionCourante(const Menu *m) {
    if (m == NULL || (int)m->ecran < 0 || (int)m->ecran >= NB_ELEMENTS(ECRANS)) {
        return NULL;
    }
    return &ECRANS[m->ecran];
}

void menuInitialiser(Menu *m) {
    if (m == NULL) {
        return;
    }
    m->volumeMusique = VOLUME_MAX;
    m->volumeEffets = VOLUME_MAX;
    menuOuvrir(m, ECRAN_PRINCIPAL);
}

void menuOuvrir(Menu *m, EcranMenu racine) {
    if (m == NULL) {
        return;
    }
    if (racine != ECRAN_PAUSE) {
        racine = ECRAN_PRINCIPAL;
    }
    m->ecran = racine;
    m->racine = racine;
    m->selection = 0;
}

int menuNbEntrees(const Menu *m) {
    const DescriptionEcran *d = menuDescriptionCourante(m);

    return d == NULL ? 0 : d->nbEntrees;
}

const char *menuTitre(const Menu *m) {
    const DescriptionEcran *d = menuDescriptionCourante(m);

    return d == NULL ? "" : d->titre;
}

const char *menuTexteEntree(const Menu *m, int indice) {
    const DescriptionEcran *d = menuDescriptionCourante(m);

    if (d == NULL || indice < 0 || indice >= d->nbEntrees) {
        return "";
    }
    return d->entrees[indice];
}

RectanglePixels menuRectangleEntree(const Menu *m, int indice) {
    RectanglePixels r = { 0, 0, 0, 0 };

    if (indice < 0 || indice >= menuNbEntrees(m)) {
        return r;
    }
    r.x = (LARGEUR_ECRAN - LARGEUR_ENTREE) / 2;
    r.y = Y_PREMIERE_ENTREE + indice * PAS_ENTREES;
    r.largeur = LARGEUR_ENTREE;
    r.hauteur = HAUTEUR_ENTREE;
    return r;
}

/* ---------------------------------------------------------------- changements d'ecran */

static void menuAllerA(Menu *m, EcranMenu ecran, int selection) {
    m->ecran = ecran;
    m->selection = selection;
}

/* Retour a la racine, la selection sur l'entree d'ou l'on etait parti. Une racine invalide vaut le principal. */
static void menuRevenirALaRacine(Menu *m, int entreeDeDepart) {
    menuAllerA(m, m->racine == ECRAN_PAUSE ? ECRAN_PAUSE : ECRAN_PRINCIPAL, entreeDeDepart);
}

/* Le volume de l'entree selectionnee, NULL si ce n'est pas un volume. */
static int *menuVolumeSelectionne(Menu *m) {
    if (m->ecran != ECRAN_OPTIONS) {
        return NULL;
    }
    if (m->selection == ENTREE_VOLUME_MUSIQUE) {
        return &m->volumeMusique;
    }
    if (m->selection == ENTREE_VOLUME_EFFETS) {
        return &m->volumeEffets;
    }
    return NULL;
}

/* +1 ou -1, bornes 0 et VOLUME_MAX, sans boucle. */
static void menuDecalerVolume(int *volume, int pas) {
    *volume = bornerEntier(bornerEntier(*volume, 0, VOLUME_MAX) + pas, 0, VOLUME_MAX);
}

/* Valider un volume : +1, et au-dela de VOLUME_MAX retour a 0 (contrat de menus.h). */
static void menuTournerVolume(int *volume) {
    int valeur = bornerEntier(*volume, 0, VOLUME_MAX);

    *volume = valeur >= VOLUME_MAX ? 0 : valeur + 1;
}

/* ACT_ANNULER (et ACT_PAUSE sur la pause : Echap et Start referment la pause). */
static ResultatMenu menuRevenir(Menu *m, const EtatEntrees *e) {
    int annuler = e->appuyee[ACT_ANNULER];

    switch (m->ecran) {
    case ECRAN_PAUSE:
        return (annuler || e->appuyee[ACT_PAUSE]) ? MENU_REPRENDRE : MENU_RIEN;
    case ECRAN_CONTROLES:
        if (annuler) {
            menuRevenirALaRacine(m, ENTREE_CONTROLES);
        }
        return MENU_RIEN;
    case ECRAN_OPTIONS:
        if (annuler) {
            menuRevenirALaRacine(m, ENTREE_OPTIONS);
        }
        return MENU_RIEN;
    case ECRAN_CONFIRMATION:
        if (annuler) {
            menuAllerA(m, ECRAN_PAUSE, ENTREE_QUITTER);
        }
        return MENU_RIEN;
    default:
        return MENU_RIEN;
    }
}

/* Validation d'une entree de la racine (menu principal ou pause). */
static ResultatMenu menuValiderRacine(Menu *m) {
    int pause = m->ecran == ECRAN_PAUSE;

    switch (m->selection) {
    case ENTREE_PREMIERE:
        return pause ? MENU_REPRENDRE : MENU_JOUER;
    case ENTREE_CONTROLES:
        menuAllerA(m, ECRAN_CONTROLES, 0);
        return MENU_RIEN;
    case ENTREE_OPTIONS:
        menuAllerA(m, ECRAN_OPTIONS, 0);
        return MENU_RIEN;
    case ENTREE_QUITTER:
        /* 3.6.5 : quitter une partie demande confirmation ; le menu principal n'a pas de partie a perdre */
        if (!pause) {
            return MENU_QUITTER_JEU;
        }
        menuAllerA(m, ECRAN_CONFIRMATION, ENTREE_NON);
        return MENU_RIEN;
    default:
        return MENU_RIEN;
    }
}

/* Validation de l'entree selectionnee. */
static ResultatMenu menuValider(Menu *m) {
    int *volume = menuVolumeSelectionne(m);

    switch (m->ecran) {
    case ECRAN_PRINCIPAL:
    case ECRAN_PAUSE:
        return menuValiderRacine(m);
    case ECRAN_CONTROLES:
        menuRevenirALaRacine(m, ENTREE_CONTROLES);
        return MENU_RIEN;
    case ECRAN_OPTIONS:
        if (volume != NULL) {
            menuTournerVolume(volume);
        } else {
            menuRevenirALaRacine(m, ENTREE_OPTIONS);
        }
        return MENU_RIEN;
    case ECRAN_CONFIRMATION:
        if (m->selection == ENTREE_OUI) {
            return MENU_QUITTER_PARTIE;
        }
        menuAllerA(m, ECRAN_PAUSE, ENTREE_QUITTER);
        return MENU_RIEN;
    default:
        return MENU_RIEN;
    }
}

/* ---------------------------------------------------------------- souris */

/* 1 si le point est dans le rectangle (bord gauche et haut compris, droit et bas exclus). */
static int menuRectangleContient(RectanglePixels r, int x, int y) {
    return x >= r.x && x - r.x < r.largeur && y >= r.y && y - r.y < r.hauteur;
}

/* Indice de l'entree sous le point, -1 si aucune. */
static int menuEntreeSous(const Menu *m, int x, int y) {
    int i;
    int nb = menuNbEntrees(m);

    for (i = 0; i < nb; i++) {
        if (menuRectangleContient(menuRectangleEntree(m, i), x, y)) {
            return i;
        }
    }
    return -1;
}

/* Clic sur une entree : il la selectionne et la valide ; sur un volume, la moitie cliquee decide. */
static ResultatMenu menuCliquer(Menu *m, int indice, int sourisX) {
    RectanglePixels r = menuRectangleEntree(m, indice);
    int *volume;

    m->selection = indice;
    volume = menuVolumeSelectionne(m);
    if (volume == NULL) {
        return menuValider(m);
    }
    menuDecalerVolume(volume, sourisX - r.x < r.largeur / 2 ? -1 : 1);
    return MENU_RIEN;
}

/* ---------------------------------------------------------------- tour de boucle */

/* Fleches (en boucle), puis survol de la souris si elle a bouge. */
static void menuNaviguer(Menu *m, const EtatEntrees *e, int nb) {
    int survolee;

    if (e->appuyee[ACT_HAUT]) {
        m->selection = (m->selection - 1 + nb) % nb;
    }
    if (e->appuyee[ACT_BAS]) {
        m->selection = (m->selection + 1) % nb;
    }
    if (e->sourisBougee) {
        survolee = menuEntreeSous(m, e->sourisX, e->sourisY);
        if (survolee >= 0) {
            m->selection = survolee;
        }
    }
}

/*
 * Le retour passe en premier : sur la confirmation, annuler et valider dans le meme tour ramene a la pause,
 * on ne quitte donc jamais la partie par accident (3.6.5). Sur le menu principal, annuler ne fait rien et
 * la validation s'applique. Des qu'un ecran change ou qu'une decision tombe, le tour s'arrete.
 */
ResultatMenu menuMettreAJour(Menu *m, const EtatEntrees *e) {
    EcranMenu depart;
    ResultatMenu resultat;
    int nb = menuNbEntrees(m);
    int *volume;
    int clique;

    if (e == NULL || nb == 0) {
        return MENU_RIEN;
    }
    m->selection = bornerEntier(m->selection, 0, nb - 1);
    depart = m->ecran;
    resultat = menuRevenir(m, e);
    if (resultat != MENU_RIEN || m->ecran != depart) {
        return resultat;
    }
    menuNaviguer(m, e, nb);
    clique = e->sourisClic ? menuEntreeSous(m, e->sourisX, e->sourisY) : -1;
    if (clique >= 0) {
        return menuCliquer(m, clique, e->sourisX);
    }
    if (e->appuyee[ACT_INTERAGIR]) {
        return menuValider(m);
    }
    volume = menuVolumeSelectionne(m);
    if (volume != NULL && e->appuyee[ACT_GAUCHE]) {
        menuDecalerVolume(volume, -1);
    }
    if (volume != NULL && e->appuyee[ACT_DROITE]) {
        menuDecalerVolume(volume, 1);
    }
    return MENU_RIEN;
}
