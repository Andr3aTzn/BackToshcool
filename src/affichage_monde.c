#include <math.h>
#include <stddef.h>
#include <stdint.h>

#include <allegro5/allegro_primitives.h>

#include "affichage_zones.h"
#include "utilitaires.h"

/*
 * La ville vue par la camera (objectif fonctionnel 1, 3.3, 3.4.1), dessinee avec les planches dans l'ordre
 * de affichage.h, sur le modele de la maquette du script de preparation des images (non livre).
 */

#define DEMI_TUILE (TAILLE_TUILE / 2.0f)
#define CADENCE_EAU 2             /* affichage.h : l'eau avance d'un cran deux fois par seconde de jeu */
#define CADENCE_MARCHE 6          /* affichage.h : la pose de marche alterne six fois par seconde de jeu */
#define SANS_ROUTE 1000000        /* distance d'un passage pieton a une route absente */
/* Un decor (case de TAILLE_CASE_DECOR pose en bas au centre de sa tuile) deborde d'une tuile de chaque cote
 * et de deux tuiles vers le haut : les lignes sous l'ecran et les colonnes voisines peuvent s'y voir. */
#define DEBORD_COTE ((TAILLE_CASE_DECOR / TAILLE_TUILE - 1) / 2)
#define DEBORD_HAUT (TAILLE_CASE_DECOR / TAILLE_TUILE - 1)
/* Point jaune d'un element a fouiller : un carre pris dans le tapis dore de tuiles.png, uni a cet endroit. */
#define POINT_COTE 6
#define POINT_DANS_TAPIS 2        /* le tapis a une bordure de 2 pixels ; l'interieur est uni */
#define MARGE_BULLE 8.0f          /* bulle d'invite : marge autour du texte */
#define POINTE_BULLE 8.0f         /* hauteur de la pointe sous la bulle */
#define LARGEUR_JAUGE 48.0f       /* jauge de la fouille, sous le joueur */
#define HAUTEUR_JAUGE 8.0f
#define ECART_JAUGE 2.0f          /* entre la jauge et le dessin du joueur */
#define ECART_BORD 4.0            /* bulle et jauge : ecart minimal au bord de l'ecran ou de la mini-carte */

_Static_assert(POINT_DANS_TAPIS + POINT_COTE <= TAILLE_TUILE - POINT_DANS_TAPIS, "le point reste dans le tapis");

/*
 * Couleur de chaque sol sur la mini-carte, dans l'ordre de TypeSol, toutes differentes : le passage pieton
 * s'y distingue de la route. SOL_VIDE garde le fond de l'ecran.
 */
static const unsigned char COULEURS_SOL[NB_TYPES_SOL][3] = {
    { RGB_FOND },        /* SOL_VIDE */
    { 172, 172, 166 },   /* SOL_TROTTOIR */
    { 92, 160, 72 },     /* SOL_HERBE */
    { 62, 62, 70 },      /* SOL_ROUTE */
    { 118, 118, 132 },   /* SOL_PASSAGE_PIETON */
    { 52, 110, 190 },    /* SOL_EAU */
    { 150, 128, 98 },    /* SOL_QUAI */
    { 188, 162, 122 }    /* SOL_INTERIEUR */
};

/* Bords de toit, dans l'ordre des colonnes de la ligne LIGNE_BORDS_TOIT : nord, sud, ouest, est. */
static const int VOISINS_TOIT[4][2] = { { 0, -1 }, { 0, 1 }, { -1, 0 }, { 1, 0 } };

/* La section vue, la camera (au pixel pres) et la plage de tuiles visibles a l'ecran. */
typedef struct {
    const Section *section;
    Camera camera;
    int x0, y0, x1, y1;   /* tuiles visibles, bornes comprises (x1 < x0 si aucune) */
} Vue;

/* Ce que le dessin d'une image de la ville calcule une fois pour toutes ses tuiles. */
typedef struct {
    const Ressources *r;
    const Jeu *jeu;
    const Vue *vue;
    int cranEau;          /* decalage de variante de SOL_EAU a cet instant */
    int xEcole, yEcole;   /* premiere tuile d'entree de l'ECE de la section ; -1 si aucune */
    int ligneJoueur;      /* ligne de tuiles du bas du corps du joueur */
    int caseJoueur;       /* colonne de sa case dans personnages.png : 2 x direction + pose */
} Scene;

ALLEGRO_COLOR affichageCouleurSol(TypeSol sol) {
    if ((int)sol < 0 || (int)sol >= NB_TYPES_SOL) {
        sol = SOL_VIDE;
    }
    return al_map_rgb(COULEURS_SOL[sol][0], COULEURS_SOL[sol][1], COULEURS_SOL[sol][2]);
}

/* Premiere et derniere tuile visibles sur un axe : la vue commence a `debut` pixels et en fait `ecran`. */
static void affichagePlageVisible(double debut, int ecran, int nbTuiles, int *premiere, int *derniere) {
    *premiere = (int)floor(debut / TAILLE_TUILE);
    *derniere = (int)floor((debut + ecran - 1.0) / TAILLE_TUILE);
    *premiere = bornerEntier(*premiere, 0, nbTuiles);
    *derniere = bornerEntier(*derniere, -1, nbTuiles - 1);
}

/*
 * 1 et remplit la vue si le joueur est dans une section existante, 0 sinon. La camera est arrondie au pixel :
 * chaque tuile tombe sur des pixels entiers, l'image reste stable d'un tour a l'autre.
 */
static int affichageVue(const Jeu *jeu, Vue *vue) {
    vue->section = jeu->monde != NULL ? mondeSection(jeu->monde, jeu->joueur.section) : NULL;
    if (vue->section == NULL || vue->section->largeur <= 0 || vue->section->hauteur <= 0) {
        return 0;
    }
    vue->camera = cameraCalculer(jeu->joueur.x, jeu->joueur.y, vue->section->largeur, vue->section->hauteur);
    vue->camera.x = floor(vue->camera.x);
    vue->camera.y = floor(vue->camera.y);
    affichagePlageVisible(vue->camera.x, LARGEUR_ECRAN, vue->section->largeur, &vue->x0, &vue->x1);
    affichagePlageVisible(vue->camera.y, HAUTEUR_ECRAN, vue->section->hauteur, &vue->y0, &vue->y1);
    return 1;
}

/* Coin haut-gauche de la tuile (x, y) a l'ecran. */
static void affichageCoinTuile(const Vue *vue, int x, int y, float *px, float *py) {
    double ex;
    double ey;

    cameraVersEcran(vue->camera, x, y, &ex, &ey);
    *px = (float)ex;
    *py = (float)ey;
}

/*
 * Place du dessin du joueur : centre de sa case sur joueur.x, bas de sa case au bas de son corps
 * (joueur.y + DEMI_COTE_JOUEUR), arrondis au pixel (affichage.h).
 */
static void affichagePiedsJoueur(const Vue *vue, const Joueur *j, float *centre, float *bas) {
    double ex;
    double ey;

    cameraVersEcran(vue->camera, j->x, j->y + DEMI_COTE_JOUEUR, &ex, &ey);
    *centre = (float)floor(ex + 0.5);
    *bas = (float)floor(ey + 0.5);
}

/* Rectangle de la case du joueur a l'ecran. */
static RectangleEcran affichageRectangleJoueur(const Vue *vue, const Joueur *j) {
    RectangleEcran c;
    float centre;
    float bas;

    affichagePiedsJoueur(vue, j, &centre, &bas);
    c.x1 = centre - TAILLE_SPRITE / 2.0f;
    c.x2 = centre + TAILLE_SPRITE / 2.0f;
    c.y1 = bas - TAILLE_SPRITE;
    c.y2 = bas;
    return c;
}

/* ---------------------------------------------------------------- sols, toits, tapis (temps 1 a 3) */

/*
 * Variante d'une tuile, de 0 a NB_VARIANTES_SOL - 1 : un brassage de ses coordonnees en entiers non signes
 * de 32 bits (le meme calcul que maquette.py). Elle ne depend que de la position et ne dessine aucun motif
 * regulier.
 */
static int affichageVariante(int x, int y) {
    uint32_t n = (uint32_t)x * 374761393u + (uint32_t)y * 668265263u;

    n = (n ^ (n >> 13)) * 1274126177u;
    return (int)((n ^ (n >> 16)) % NB_VARIANTES_SOL);
}

/*
 * Cran d'une animation qui avance `cadence` fois par seconde de jeu, d'apres le temps restant (0 a
 * nbCrans - 1). Il avance quand `restant` diminue ; un temps negatif, enorme ou qui n'est pas un nombre
 * donne 0 (aucune conversion hors des entiers).
 */
static int affichageCran(double restant, int cadence, int nbCrans) {
    double t = restant * cadence;

    if (!(t >= 0.0 && t < 1e15) || nbCrans <= 0) {
        return 0;
    }
    return nbCrans - 1 - (int)fmod(floor(t), (double)nbCrans);
}

/* Nombre de tuiles de la tuile (x, y) a la route, en traversant le passage pieton dans le sens (dx, dy). */
static int affichageDistanceRoute(const Section *s, int x, int y, int dx, int dy) {
    int n = 1;

    x += dx;
    y += dy;
    while (sectionSol(s, x, y) == SOL_PASSAGE_PIETON) {
        x += dx;
        y += dy;
        n++;
    }
    return sectionSol(s, x, y) == SOL_ROUTE ? n : SANS_ROUTE;
}

/* 1 si le passage pieton (x, y) coupe une chaussee nord-sud : la route la plus proche est en haut ou en bas. */
static int affichagePassageNordSud(const Section *s, int x, int y) {
    int vertical = affichageDistanceRoute(s, x, y, 0, -1);
    int horizontal = affichageDistanceRoute(s, x, y, -1, 0);
    int bas = affichageDistanceRoute(s, x, y, 0, 1);
    int droite = affichageDistanceRoute(s, x, y, 1, 0);

    vertical = bas < vertical ? bas : vertical;
    horizontal = droite < horizontal ? droite : horizontal;
    return vertical < horizontal;
}

/* Temps 1 : la case de sol de la tuile (colonne TypeSol, ligne variante). */
static void affichageDessinerSol(const Scene *sc, int x, int y, float px, float py) {
    const Section *s = sc->vue->section;
    TypeSol sol = sectionSol(s, x, y);
    int colonne = (int)sol;
    int variante = affichageVariante(x, y);

    if (colonne < 0 || colonne >= NB_TYPES_SOL) {
        colonne = SOL_VIDE;
    } else if (sol == SOL_PASSAGE_PIETON && affichagePassageNordSud(s, x, y)) {
        colonne = COLONNE_PASSAGE_NORD_SUD;
    } else if (sol == SOL_EAU) {
        variante = (variante + sc->cranEau) % NB_VARIANTES_SOL;
    }
    affichageDessinerCase(sc->r->tuiles, TAILLE_TUILE, colonne, variante, px, py, 1, TEINTE_NORMALE);
}

/*
 * Temps 1 a 3, tuile par tuile comme maquette.py : le sol, puis le toit d'un batiment (meme variante) ou le
 * tapis dore d'une entree de l'ECE. Ces cases sont opaques et ne couvrent que leur tuile.
 */
static void affichageDessinerFonds(const Scene *sc) {
    const Vue *vue = sc->vue;
    int x;
    int y;

    for (y = vue->y0; y <= vue->y1; y++) {
        for (x = vue->x0; x <= vue->x1; x++) {
            TypeDecor decor = sectionDecor(vue->section, x, y);
            float px;
            float py;

            affichageCoinTuile(vue, x, y, &px, &py);
            affichageDessinerSol(sc, x, y, px, py);
            if (decor == DECOR_BATIMENT) {
                affichageDessinerCase(sc->r->tuiles, TAILLE_TUILE, COLONNE_TOIT, affichageVariante(x, y), px, py, 1,
                                      TEINTE_NORMALE);
            } else if (decor == DECOR_ENTREE_ECOLE) {
                affichageDessinerCase(sc->r->tuiles, TAILLE_TUILE, COLONNE_TAPIS_ECOLE, LIGNE_BORDS_TOIT, px, py, 1,
                                      TEINTE_NORMALE);
            }
        }
    }
}

/* 1 si la tuile est un batiment, ou hors de la section (affichage.h : pas de bord au bord de la section). */
static int affichageBatimentOuHors(const Section *s, int x, int y) {
    return !sectionDansLimites(s, x, y) || sectionDecor(s, x, y) == DECOR_BATIMENT;
}

/*
 * Temps 2 (suite) : un bord de toit sur chaque cote d'un batiment dont la voisine n'est pas un batiment.
 * Chaque bord ne couvre que sa tuile : le poser apres tous les fonds donne la meme image que tuile par tuile.
 */
static void affichageDessinerBordsToits(const Scene *sc) {
    const Vue *vue = sc->vue;
    int x;
    int y;
    int k;

    for (y = vue->y0; y <= vue->y1; y++) {
        for (x = vue->x0; x <= vue->x1; x++) {
            float px;
            float py;

            if (sectionDecor(vue->section, x, y) != DECOR_BATIMENT) {
                continue;
            }
            affichageCoinTuile(vue, x, y, &px, &py);
            for (k = 0; k < 4; k++) {
                if (!affichageBatimentOuHors(vue->section, x + VOISINS_TOIT[k][0], y + VOISINS_TOIT[k][1])) {
                    affichageDessinerCase(sc->r->tuiles, TAILLE_TUILE, k, LIGNE_BORDS_TOIT, px, py, 1, TEINTE_NORMALE);
                }
            }
        }
    }
}

/* ---------------------------------------------------------------- ligne par ligne (temps 4) */

/* Point jaune d'un element a fouiller, au-dessus du coin droit de sa tuile. */
static void affichageDessinerPointFouille(const Scene *sc, float px, float py) {
    if (sc->r->tuiles == NULL) {
        return;
    }
    al_draw_bitmap_region(sc->r->tuiles, (float)(COLONNE_TAPIS_ECOLE * TAILLE_TUILE + POINT_DANS_TAPIS),
                          (float)(LIGNE_BORDS_TOIT * TAILLE_TUILE + POINT_DANS_TAPIS), POINT_COTE, POINT_COTE,
                          px + TAILLE_TUILE - POINT_COTE / 2.0f, py - TAILLE_TUILE, 0);
}

/*
 * Le decor de la tuile, sauf le batiment : sa case de decors.png posee en bas au centre de la tuile. Un
 * element deja fouille prend la ligne grise (3.4.1, « vide ») ; un element a fouiller porte un point jaune ;
 * l'enseigne de l'ECE n'est posee que sur la premiere tuile d'entree de la section.
 */
static void affichageDessinerDecor(const Scene *sc, int x, int y) {
    const Section *s = sc->vue->section;
    TypeDecor decor = sectionDecor(s, x, y);
    int vide = 0;
    float px;
    float py;

    if (decor == DECOR_AUCUN || decor == DECOR_BATIMENT
        || (decor == DECOR_ENTREE_ECOLE && (x != sc->xEcole || y != sc->yEcole))) {
        return;
    }
    if (decorEstFouillable(decor)) {
        int indice = sectionIndiceElement(s, x, y);

        vide = indice >= 0 && !s->elements[indice].actif;
    }
    affichageCoinTuile(sc->vue, x, y, &px, &py);
    affichageDessinerCase(sc->r->decors, TAILLE_CASE_DECOR, (int)decor, vide ? LIGNE_DECORS_FOUILLES : 0,
                          px + DEMI_TUILE - TAILLE_CASE_DECOR / 2.0f, py + TAILLE_TUILE - TAILLE_CASE_DECOR, 1,
                          TEINTE_NORMALE);
    if (decorEstFouillable(decor) && !vide) {
        affichageDessinerPointFouille(sc, px, py);
    }
}

/* Les objets au sol encore actifs de la ligne : leur icone centree sur la tuile. */
static void affichageDessinerObjetsLigne(const Scene *sc, int y) {
    const Section *s = sc->vue->section;
    int i;

    if (s->elements == NULL) {
        return;
    }
    for (i = 0; i < s->nbElements; i++) {
        const Element *el = &s->elements[i];
        float px;
        float py;

        if (el->type != ELEM_OBJET_AU_SOL || !el->actif || el->y != y) {
            continue;
        }
        affichageCoinTuile(sc->vue, el->x, el->y, &px, &py);
        affichageDessinerIcone(sc->r, el->objet, px + DEMI_TUILE - TAILLE_SPRITE / 2.0f,
                               py + DEMI_TUILE - TAILLE_SPRITE / 2.0f, TEINTE_NORMALE);
    }
}

/* Les PNJ de la section dont la tuile est sur la ligne, les pieds en bas de leur tuile. */
static void affichageDessinerPnjsLigne(const Scene *sc, int y) {
    const Jeu *jeu = sc->jeu;
    int i;

    if (jeu->pnjs == NULL) {
        return;
    }
    for (i = 0; i < jeu->nbPnj; i++) {
        const Pnj *p = &jeu->pnjs[i];
        float px;
        float py;

        if (p->section != jeu->joueur.section || p->y != y) {
            continue;
        }
        affichageCoinTuile(sc->vue, p->x, p->y, &px, &py);
        affichageDessinerPnj(sc->r, jeu, i, px + DEMI_TUILE - TAILLE_SPRITE / 2.0f, py + TAILLE_TUILE - TAILLE_SPRITE,
                             1);
    }
}

/* Le joueur : ligne 0 a pied, 1 a velo ; colonne 2 x direction + pose (affichageScene). */
static void affichageDessinerJoueur(const Scene *sc) {
    RectangleEcran c = affichageRectangleJoueur(sc->vue, &sc->jeu->joueur);
    int ligne = sc->jeu->joueur.mode == MODE_VELO ? LIGNE_JOUEUR_VELO : LIGNE_JOUEUR_PIED;

    affichageDessinerCase(sc->r->personnages, TAILLE_SPRITE, sc->caseJoueur, ligne, c.x1, c.y1, 1, TEINTE_NORMALE);
}

/* Temps 4 pour une ligne : decors, objets, PNJ, puis le joueur si le bas de son corps est sur elle. */
static void affichageDessinerLigne(const Scene *sc, int y) {
    int premiere = bornerEntier(sc->vue->x0 - DEBORD_COTE, 0, sc->vue->section->largeur);
    int derniere = bornerEntier(sc->vue->x1 + DEBORD_COTE, -1, sc->vue->section->largeur - 1);
    int x;

    for (x = premiere; x <= derniere; x++) {
        affichageDessinerDecor(sc, x, y);
    }
    affichageDessinerObjetsLigne(sc, y);
    affichageDessinerPnjsLigne(sc, y);
    if (y == sc->ligneJoueur) {
        affichageDessinerJoueur(sc);
    }
}

/* ---------------------------------------------------------------- l'image de la ville */

/* Premiere tuile d'entree de l'ECE de la section, ligne apres ligne ; (-1, -1) s'il n'y en a pas. */
static void affichagePremiereEntree(const Section *s, int *x, int *y) {
    int tx;
    int ty;

    for (ty = 0; ty < s->hauteur; ty++) {
        for (tx = 0; tx < s->largeur; tx++) {
            if (sectionDecor(s, tx, ty) == DECOR_ENTREE_ECOLE) {
                *x = tx;
                *y = ty;
                return;
            }
        }
    }
    *x = -1;
    *y = -1;
}

/*
 * Pose du joueur (affichage.h) : la pose 1 alterne avec la pose 0 CADENCE_MARCHE fois par seconde de jeu tant
 * qu'il se deplace (JEU_EXPLORATION et un axe de `e` non nul), sinon pose 0.
 */
static int affichagePoseJoueur(const Jeu *jeu, const EtatEntrees *e) {
    if (jeu->etat != JEU_EXPLORATION || e == NULL || (e->axeX == 0.0 && e->axeY == 0.0)) {
        return 0;
    }
    return affichageCran(jeu->chrono.restant, CADENCE_MARCHE, NB_POSES);
}

static void affichagePreparerScene(Scene *sc, const Ressources *r, const Jeu *jeu, const Vue *vue,
                                   const EtatEntrees *e) {
    RectangleEcran joueur = affichageRectangleJoueur(vue, &jeu->joueur);
    int direction = (int)jeu->joueur.regard;

    sc->r = r;
    sc->jeu = jeu;
    sc->vue = vue;
    sc->cranEau = affichageCran(jeu->chrono.restant, CADENCE_EAU, NB_VARIANTES_SOL);
    affichagePremiereEntree(vue->section, &sc->xEcole, &sc->yEcole);
    /* la ligne qui contient le pixel juste au-dessus du bas du corps : des pieds poses sur le bord haut d'une
     * tuile sont encore sur la ligne du dessus (le decor de la tuile, plus bas, passe devant eux). Bornee aux
     * lignes de la section : quand le bas du corps passe le bord vers une voisine (le centre n'a pas encore
     * change de section, P46), le joueur reste dessine, sur la derniere ligne, devant tout ce qu'elle porte. */
    sc->ligneJoueur = (int)floor(borner((joueur.y2 - 1.0 + vue->camera.y) / TAILLE_TUILE, 0.0,
                                        vue->section->hauteur - 1.0));
    if (direction < 0 || direction >= NB_DIRECTIONS) {
        direction = DIR_BAS;
    }
    sc->caseJoueur = NB_POSES * direction + affichagePoseJoueur(jeu, e);
}

void affichageDessinerVille(const Ressources *r, const Jeu *jeu, const EtatEntrees *e) {
    Vue vue;
    Scene sc;
    int operation;
    int source;
    int destination;
    int y;
    int derniere;

    if (r == NULL || jeu == NULL || !affichageVue(jeu, &vue)) {
        return;
    }
    affichagePreparerScene(&sc, r, jeu, &vue, e);
    /* temps 1 a 3 : des cases opaques, copiees sans melange de couleurs (meme image, bien plus rapide) */
    al_get_blender(&operation, &source, &destination);
    al_set_blender(ALLEGRO_ADD, ALLEGRO_ONE, ALLEGRO_ZERO);
    al_hold_bitmap_drawing(1);
    affichageDessinerFonds(&sc);
    al_hold_bitmap_drawing(0);
    al_set_blender(operation, source, destination);
    /* bords de toit et temps 4 : des cases transparentes, une seule passe groupee */
    al_hold_bitmap_drawing(1);
    affichageDessinerBordsToits(&sc);
    /* une ligne au-dessus (une icone d'objet deborde vers le bas) et DEBORD_HAUT lignes sous l'ecran */
    derniere = bornerEntier(vue.y1 + DEBORD_HAUT, -1, vue.section->hauteur - 1);
    for (y = bornerEntier(vue.y0 - 1, 0, vue.section->hauteur); y <= derniere; y++) {
        affichageDessinerLigne(&sc, y);
    }
    al_hold_bitmap_drawing(0);
}

/* ---------------------------------------------------------------- places a l'ecran */

int affichageSeRecouvrent(const RectangleEcran *a, const RectangleEcran *b) {
    return a->x1 < b->x2 && b->x1 < a->x2 && a->y1 < b->y2 && b->y1 < a->y2;
}

int affichagePlaceJoueur(const Jeu *jeu, RectangleEcran *place) {
    RectangleEcran zero = { 0.0f, 0.0f, 0.0f, 0.0f };
    Vue vue;
    double cx;
    double cy;

    if (place == NULL) {
        return 0;
    }
    *place = zero;
    if (jeu == NULL || !affichageVue(jeu, &vue)) {
        return 0;
    }
    *place = affichageRectangleJoueur(&vue, &jeu->joueur);
    if (jeu->cible.type != CIBLE_AUCUNE) {
        cameraVersEcran(vue.camera, jeu->cible.x, jeu->cible.y, &cx, &cy);
        place->x1 = fminf(place->x1, (float)cx - DEMI_TUILE);
        place->y1 = fminf(place->y1, (float)cy - DEMI_TUILE);
        place->x2 = fmaxf(place->x2, (float)cx + DEMI_TUILE);
        place->y2 = fmaxf(place->y2, (float)cy + DEMI_TUILE);
    }
    return 1;
}

RectangleEcran affichageRectangleMiniCarte(const Jeu *jeu) {
    RectangleEcran droite = { MINI_X1, (float)HAUT_PANNEAUX, MINI_X2, MINI_Y2 };
    RectangleEcran gauche = { LARGEUR_ECRAN - MINI_X2, (float)HAUT_PANNEAUX, LARGEUR_ECRAN - MINI_X1, MINI_Y2 };
    RectangleEcran joueur;
    Vue vue;

    if (jeu == NULL || jeu->etat != JEU_EXPLORATION || !affichageVue(jeu, &vue)) {
        return droite;
    }
    joueur = affichageRectangleJoueur(&vue, &jeu->joueur);
    return (joueur.x1 + joueur.x2) / 2.0f >= LARGEUR_ECRAN / 2.0f ? gauche : droite;
}

/*
 * x du coin gauche d'une forme de cette largeur, au plus pres de `centre`, dans l'ecran. La bulle et la jauge
 * sont centrees a moins d'une tuile du joueur et la mini-carte est dans l'autre moitie de l'ecran
 * (affichageRectangleMiniCarte) : a 280 pixels du milieu, elle ne les croise jamais.
 */
static float affichageXLibre(double centre, float largeur) {
    return (float)borner(centre - largeur / 2.0, ECART_BORD, LARGEUR_ECRAN - ECART_BORD - largeur);
}

/* ---------------------------------------------------------------- bulle d'invite et jauge (3.4.1) */

/*
 * Hauteurs entre lesquelles la bulle et la jauge se placent : la zone libre, privee de la boite du message
 * quand il y en a un (la bulle ne recouvre jamais le message). Le message est au bas de la zone libre, ou en
 * haut quand le joueur est sur les dernieres lignes : la partie retiree est celle du cote de la boite.
 */
static void affichagePlaceInvite(const Ressources *r, const Jeu *jeu, float *haut, float *bas) {
    BoiteMessage boite;

    *haut = HAUT_VUE_LIBRE;
    *bas = BAS_VUE_LIBRE;
    if (!affichageBoiteMessage(r, jeu, &boite)) {
        return;
    }
    if (boite.cadre.y1 + boite.cadre.y2 > HAUT_VUE_LIBRE + BAS_VUE_LIBRE) {
        *bas = boite.cadre.y1;
    } else {
        *haut = boite.cadre.y2;
    }
}

/*
 * Haut a l'ecran du dessin de l'element vise (cy : centre de sa tuile). Un decor de decors.png est pose en bas
 * de sa tuile et monte jusqu'a TAILLE_CASE_DECOR pixels (le panneau d'une station Velo'v, 3.2.2) : la bulle
 * passe au-dessus de sa case pour ne pas le cacher. Sans decor (objet au sol, porte, PNJ) : le haut de la tuile.
 */
static float affichageHautVise(const Jeu *jeu, double cy) {
    Vue vue;
    const Element *el;
    TypeDecor decor;
    float hautTuile = (float)cy - DEMI_TUILE;

    if (jeu->cible.type != CIBLE_ELEMENT || !affichageVue(jeu, &vue) || vue.section->elements == NULL
        || jeu->cible.indice < 0 || jeu->cible.indice >= vue.section->nbElements) {
        return hautTuile;
    }
    el = &vue.section->elements[jeu->cible.indice];
    decor = sectionDecor(vue.section, el->x, el->y);
    if (decor == DECOR_AUCUN || decor == DECOR_BATIMENT) {
        return hautTuile;
    }
    return (float)cy + DEMI_TUILE - TAILLE_CASE_DECOR;
}

/*
 * Ordonnee du haut de la bulle : au-dessus du joueur et du dessin vise (la place de affichagePlaceJoueur,
 * montee jusqu'au haut du decor vise), sinon dessous ; sans place ni au-dessus ni au-dessous des deux, contre
 * le dessin vise seul (au-dessus, sinon sous sa tuile). Elle et sa pointe restent entre `haut` et `bas`.
 */
static float affichageYBulle(const Jeu *jeu, double cy, float hauteur, float haut, float bas) {
    RectangleEcran place;
    float hautVise = affichageHautVise(jeu, cy);
    float y;

    affichagePlaceJoueur(jeu, &place);
    y = fminf(place.y1, hautVise) - POINTE_BULLE - hauteur;
    if (y < haut) {
        y = place.y2 + POINTE_BULLE;
    }
    if (y + hauteur + POINTE_BULLE > bas) {
        y = hautVise - POINTE_BULLE - hauteur;
        if (y < haut) {
            y = (float)cy + DEMI_TUILE + POINTE_BULLE;
        }
    }
    return (float)borner(y, haut + POINTE_BULLE, bas - POINTE_BULLE - hauteur);
}

/*
 * Bulle d'invite "E : Fouiller" au-dessus de l'element vise (3.4.1). Elle passe au-dessus du joueur aussi :
 * quand il regarde vers le bas, elle ne le cache pas. Elle reste entiere dans la place que donne
 * affichagePlaceInvite et a cote de la mini-carte, meme quand la tuile est sur la premiere ou la derniere
 * ligne de la section ; sa pointe part du bord tourne vers la tuile.
 */
static void affichageDessinerBulle(const Ressources *r, const Jeu *jeu, const Vue *vue, const char *texte) {
    float largeur = (float)affichageLargeurTexte(r, ECHELLE_TEXTE_MIN, texte) + 2.0f * MARGE_BULLE;
    float hauteur = (float)affichageHauteurLigne(ECHELLE_TEXTE_MIN) + 2.0f * MARGE_BULLE;
    ALLEGRO_COLOR fond = al_map_rgb(248, 246, 236);
    double cx;
    double cy;
    float x;
    float y;
    float base;
    float pointe;
    float xPointe;
    float haut;
    float bas;

    affichagePlaceInvite(r, jeu, &haut, &bas);
    cameraVersEcran(vue->camera, jeu->cible.x, jeu->cible.y, &cx, &cy);
    y = affichageYBulle(jeu, cy, hauteur, haut, bas);
    x = affichageXLibre(cx, largeur);
    if (y > cy) {
        base = y;               /* bulle sous la tuile : pointe vers le haut */
        pointe = y - POINTE_BULLE;
    } else {
        base = y + hauteur;     /* bulle au-dessus : pointe vers le bas */
        pointe = base + POINTE_BULLE;
    }
    xPointe = (float)borner(cx, x + MARGE_BULLE, x + largeur - MARGE_BULLE);
    al_draw_filled_triangle(xPointe - 6.0f, base, xPointe + 6.0f, base, xPointe, pointe, fond);
    affichageCadre(x, y, x + largeur, y + hauteur, fond, al_map_rgb(30, 30, 36), EPAISSEUR_BORD);
    affichageTexte(r, x + MARGE_BULLE, y + MARGE_BULLE, ECHELLE_TEXTE_MIN, COULEUR_TEXTE_FONCE,
                   ALLEGRO_ALIGN_LEFT, texte);
}

/*
 * Jauge de la fouille (2 s, P24), sous le dessin du joueur : elle se remplit a mesure que la fouille avance.
 * Pres du bas de sa place (bande du bas ou message), elle passe au-dessus de lui ; comme la bulle, elle reste
 * dans la place que donne affichagePlaceInvite et a cote de la mini-carte.
 */
static void affichageDessinerJaugeFouille(const Ressources *r, const Jeu *jeu, const Vue *vue) {
    RectangleEcran joueur = affichageRectangleJoueur(vue, &jeu->joueur);
    double fait = 1.0 - jeu->fouille.restant / DUREE_FOUILLE_S;
    float x;
    float y;
    float haut;
    float bas;

    affichagePlaceInvite(r, jeu, &haut, &bas);
    y = joueur.y2 + ECART_JAUGE + 2.0f;
    if (y + HAUTEUR_JAUGE + 2.0f > bas) {
        y = joueur.y1 - ECART_JAUGE - 2.0f - HAUTEUR_JAUGE;
    }
    y = (float)borner(y, haut + 2.0f, bas - HAUTEUR_JAUGE - 2.0f);
    x = affichageXLibre((joueur.x1 + joueur.x2) / 2.0, LARGEUR_JAUGE + 4.0f) + 2.0f;
    affichageCadre(x - 2.0f, y - 2.0f, x + LARGEUR_JAUGE + 2.0f, y + HAUTEUR_JAUGE + 2.0f, COULEUR_NOIR,
                   COULEUR_NOIR, 0.0f);
    al_draw_filled_rectangle(x, y, x + LARGEUR_JAUGE * (float)borner(fait, 0.0, 1.0), y + HAUTEUR_JAUGE,
                             COULEUR_SURBRILLANCE);
}

void affichageDessinerInvite(const Ressources *r, const Jeu *jeu, const EtatEntrees *e) {
    char texte[MAX_TEXTE];
    Vue vue;

    if (jeu == NULL || !affichageVue(jeu, &vue)) {
        return;
    }
    if (jeu->fouille.enCours) {
        affichageDessinerJaugeFouille(r, jeu, &vue);
    }
    interactionsTexteInvite(&jeu->cible, e, texte, sizeof texte);
    if (texte[0] != '\0') {
        affichageDessinerBulle(r, jeu, &vue, texte);
    }
}
