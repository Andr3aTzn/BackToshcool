#include "collisions.h"

#include <limits.h>
#include <math.h>

#include "utilitaires.h"

/*
 * Collisions sur la grille de tuiles (objectif technique "gerer la carte par tuiles et les collisions") et
 * passage d'une section a sa voisine (3.3). La regle de circulation elle-meme (routes, passages pietons,
 * velo en interieur : 3.2.2, 3.2.3, P5, P6) n'est pas ici : elle est dans sectionTuileFranchissable.
 */

/* Marge sur les bords du carre : un corps pose exactement contre un mur n'y est pas (collisions.h). */
#define MARGE_BORD 1e-9
/* Plus grand pas sur un axe : plus petit qu'une tuile, un pas ne peut sauter aucun obstacle. */
#define PAS_MAX 0.25
/* Ecart laisse entre le corps et l'obstacle qui l'arrete. */
#define ECART_CONTACT 1e-6
/* Borne des indices de tuile calcules : la conversion double -> int et les decalages restent definis. */
#define INDICE_TUILE_MAX (INT_MAX / 2)
/* Borne technique d'un deplacement sur un axe : le nombre de pas doit tenir dans un int. */
#define DEPLACEMENT_MAX ((double)INT_MAX * PAS_MAX)

/* Ce qui ne change pas pendant un deplacement : le monde, la taille du corps, son mode, les obstacles. */
typedef struct {
    const Monde *monde;
    double demi;
    ModeDeplacement mode;
    const PositionTuile *obstacles;
    int nbObstacles;
} Corps;

/* ---------------------------------------------------------------- tuiles */

/* 1 si un PNJ se tient sur cette tuile de cette section. */
static int collisionsEstObstacle(int section, int tx, int ty, const PositionTuile *obstacles, int nbObstacles) {
    int i;

    if (obstacles == NULL) {
        return 0;
    }
    for (i = 0; i < nbObstacles; i++) {
        if (obstacles[i].section == section && obstacles[i].x == tx && obstacles[i].y == ty) {
            return 1;
        }
    }
    return 0;
}

/* Bord par lequel une tuile hors de la grille en sort ; 0 si elle sort par deux bords a la fois (coin). */
static int collisionsBordFranchi(const Section *section, int tx, int ty, Direction *bord) {
    int horsX = tx < 0 || tx >= section->largeur;
    int horsY = ty < 0 || ty >= section->hauteur;

    if (horsX && horsY) {
        return 0;
    }
    if (horsX) {
        *bord = tx < 0 ? DIR_GAUCHE : DIR_DROITE;
    } else {
        *bord = ty < 0 ? DIR_HAUT : DIR_BAS;
    }
    return 1;
}

/*
 * Section voisine par ce bord, ou NULL s'il n'y en a pas. Un lien a sens unique (la voisine ne renvoie pas
 * vers l'origine par le bord oppose) compte comme une absence de voisine : sinon le corps, une fois passe,
 * verrait derriere lui un bord sans voisine, et le passage dependrait de sa taille et de son pas.
 */
static const Section *collisionsVoisine(const Monde *monde, int section, Direction bord) {
    const Section *origine = mondeSection(monde, section);
    const Section *voisine;

    if (origine == NULL) {
        return NULL;
    }
    voisine = mondeSection(monde, origine->voisins[bord]);
    if (voisine == NULL || voisine->voisins[directionOpposee(bord)] != section) {
        return NULL;
    }
    return voisine;
}

int collisionsTuileLibre(const Monde *monde, int section, int tx, int ty, ModeDeplacement mode, const PositionTuile *obstacles, int nbObstacles) {
    const Section *origine = mondeSection(monde, section);
    PositionTuile arrivee;
    Direction bord;

    if (origine == NULL) {
        return 0;
    }
    if (sectionDansLimites(origine, tx, ty)) {
        return sectionTuileFranchissable(origine, tx, ty, mode)
               && !collisionsEstObstacle(section, tx, ty, obstacles, nbObstacles);
    }
    if (!collisionsBordFranchi(origine, tx, ty, &bord)
        || collisionsVoisine(monde, section, bord) == NULL
        || !mondeTransition(monde, section, tx, ty, bord, &arrivee)) {
        return 0;
    }
    /* 3.3 : le monde est continu ; la tuile d'arrivee est decalee d'autant que la tuile depasse le bord. */
    switch (bord) {
        case DIR_DROITE:
            arrivee.x += tx - origine->largeur;
            break;
        case DIR_GAUCHE:
            arrivee.x += tx + 1;
            break;
        case DIR_BAS:
            arrivee.y += ty - origine->hauteur;
            break;
        default:
            arrivee.y += ty + 1;
            break;
    }
    /* Un PNJ de la voisine bloque aussi : sinon le corps passerait le bord pour se retrouver dans le PNJ. */
    return sectionTuileFranchissable(mondeSection(monde, arrivee.section), arrivee.x, arrivee.y, mode)
           && !collisionsEstObstacle(arrivee.section, arrivee.x, arrivee.y, obstacles, nbObstacles);
}

/* Indice de la tuile qui contient la coordonnee, borne pour rester representable (NaN donne la borne basse). */
static int collisionsIndiceTuile(double coordonnee) {
    return (int)borner(floor(coordonnee), -(double)INDICE_TUILE_MAX, (double)INDICE_TUILE_MAX);
}

/*
 * Premiere et derniere tuile recouvertes sur un axe par [centre - demi, centre + demi]. La marge retire une
 * tuile a peine effleuree, jamais n'en ajoute : un corps plus petit que la marge (bornes croisees) recouvre
 * exactement la tuile de son centre, meme pose a moins de MARGE_BORD de la limite suivante.
 */
static void collisionsTuilesCouvertes(double centre, double demi, int *premiere, int *derniere) {
    *premiere = collisionsIndiceTuile(centre - demi + MARGE_BORD);
    *derniere = collisionsIndiceTuile(centre + demi - MARGE_BORD);
    if (*derniere < *premiere) {
        *premiere = collisionsIndiceTuile(centre);
        *derniere = *premiere;
    }
}

int collisionsPositionLibre(const Monde *monde, PositionMonde position, double demi, ModeDeplacement mode, const PositionTuile *obstacles, int nbObstacles) {
    int x0;
    int x1;
    int y0;
    int y1;
    int tx;
    int ty;

    if (!isfinite(position.x) || !isfinite(position.y) || !isfinite(demi) || demi < 0.0) {
        return 0;
    }
    collisionsTuilesCouvertes(position.x, demi, &x0, &x1);
    collisionsTuilesCouvertes(position.y, demi, &y0, &y1);
    for (ty = y0; ty <= y1; ty++) {
        for (tx = x0; tx <= x1; tx++) {
            if (!collisionsTuileLibre(monde, position.section, tx, ty, mode, obstacles, nbObstacles)) {
                return 0;
            }
        }
    }
    return 1;
}

/* ---------------------------------------------------------------- deplacement */

/* Coordonnee ramenee dans une grille de cette taille ([0, taille[, a ECART_CONTACT pres). */
static double collisionsRamener(double coordonnee, int taille) {
    return borner(coordonnee, 0.0, (double)taille - ECART_CONTACT);
}

/*
 * 3.3 : si le centre a franchi un bord qui a une voisine, la position passe dans la voisine (la coordonnee
 * qui traverse repart de l'autre cote, l'autre est ramenee dans la grille voisine). Retourne 0 si le centre
 * est sorti par un bord sans voisine.
 */
static int collisionsChangerSection(const Monde *monde, PositionMonde *position) {
    const Section *origine = mondeSection(monde, position->section);
    const Section *voisine;
    Direction bord;

    if (origine == NULL) {
        return 0;
    }
    if (position->x < 0.0) {
        bord = DIR_GAUCHE;
    } else if (position->x >= origine->largeur) {
        bord = DIR_DROITE;
    } else if (position->y < 0.0) {
        bord = DIR_HAUT;
    } else if (position->y >= origine->hauteur) {
        bord = DIR_BAS;
    } else {
        return 1;
    }
    voisine = collisionsVoisine(monde, position->section, bord);
    if (voisine == NULL) {
        return 0;
    }
    switch (bord) {
        case DIR_GAUCHE:
            position->x += voisine->largeur;
            break;
        case DIR_DROITE:
            position->x -= origine->largeur;
            break;
        case DIR_HAUT:
            position->y += voisine->hauteur;
            break;
        default:
            position->y -= origine->hauteur;
            break;
    }
    /* ramener aussi la coordonnee qui traverse protege d'un arrondi qui la poserait sur le bord oppose */
    position->x = collisionsRamener(position->x, voisine->largeur);
    position->y = collisionsRamener(position->y, voisine->hauteur);
    position->section = origine->voisins[bord];
    return 1;
}

/* Avance de `pas` sur un axe. 1 et remplit resultat si la position atteinte est libre, 0 sinon. */
static int collisionsEssayerPas(const Corps *corps, PositionMonde position, double pas, int surX, PositionMonde *resultat) {
    if (surX) {
        position.x += pas;
    } else {
        position.y += pas;
    }
    if (!collisionsChangerSection(corps->monde, &position)
        || !collisionsPositionLibre(corps->monde, position, corps->demi, corps->mode, corps->obstacles,
                                    corps->nbObstacles)) {
        return 0;
    }
    *resultat = position;
    return 1;
}

/*
 * Partie d'un pas bloque qui amene le bord avant du corps a ECART_CONTACT de la limite de tuile suivante.
 * Un pas fait moins d'une tuile : il ne franchit qu'une limite, celle de l'obstacle. Resultat entre 0 et pas.
 */
static double collisionsPasJusquAuContact(double centre, double demi, double pas) {
    int premiere;
    int derniere;

    /* memes tuiles que collisionsPositionLibre : la limite suivante est celle de la derniere tuile couverte */
    collisionsTuilesCouvertes(centre, demi, &premiere, &derniere);
    if (pas > 0.0) {
        return borner((double)derniere + 1.0 - ECART_CONTACT - (centre + demi), 0.0, pas);
    }
    return borner((double)premiere + ECART_CONTACT - (centre - demi), pas, 0.0);
}

/*
 * Partie d'un pas qui laisse le centre a ECART_CONTACT en deca du bord de la section qu'il franchirait
 * (resultat entre 0 et pas) ; le pas entier s'il ne franchit aucun bord. Sert quand c'est le changement de
 * section qui bloque (lien a sens unique, voisine plus petite) : la limite est alors le bord, pas une tuile.
 */
static double collisionsPasJusquAuBord(const Corps *corps, PositionMonde position, double pas, int surX) {
    const Section *section = mondeSection(corps->monde, position.section);
    double centre = surX ? position.x : position.y;
    double taille;

    if (section == NULL) {
        return pas;
    }
    taille = surX ? (double)section->largeur : (double)section->hauteur;
    if (pas > 0.0 && centre + pas >= taille) {
        return borner(taille - ECART_CONTACT - centre, 0.0, pas);
    }
    if (pas < 0.0 && centre + pas < 0.0) {
        return borner(ECART_CONTACT - centre, pas, 0.0);
    }
    return pas;
}

/*
 * Apres un pas bloque : avance jusqu'au contact. Deux choses peuvent arreter le corps : la limite de
 * tuile suivante (un obstacle) ou le bord de la section (changement de section refuse). Un pas fait moins
 * d'une tuile : il ne rencontre qu'une limite de chaque sorte. Le plus long des deux trajets est essaye
 * d'abord : s'il est libre, c'est le vrai contact ; sinon c'est l'autre qui arrete le corps.
 */
static PositionMonde collisionsAvancerAuContact(const Corps *corps, PositionMonde position, double pas, int surX) {
    PositionMonde suivante;
    double versTuile = collisionsPasJusquAuContact(surX ? position.x : position.y, corps->demi, pas);
    double versBord = collisionsPasJusquAuBord(corps, position, pas, surX);
    double plusLong = versTuile;
    double plusCourt = versBord;

    if (fabs(versBord) > fabs(versTuile)) {
        plusLong = versBord;
        plusCourt = versTuile;
    }
    if (plusLong != 0.0 && collisionsEssayerPas(corps, position, plusLong, surX, &suivante)) {
        return suivante;
    }
    if (plusCourt != 0.0 && collisionsEssayerPas(corps, position, plusCourt, surX, &suivante)) {
        return suivante;
    }
    return position;
}

/* Nombre de pas d'au plus PAS_MAX pour parcourir *distance (ramenee a DEPLACEMENT_MAX si plus longue). */
static int collisionsNombreDePas(double *distance) {
    *distance = borner(*distance, -DEPLACEMENT_MAX, DEPLACEMENT_MAX);
    return (int)ceil(fabs(*distance) / PAS_MAX);
}

/* Deplacement sur un seul axe, pas a pas ; au premier pas bloque, avance jusqu'au contact et s'arrete. */
static PositionMonde collisionsDeplacerAxe(const Corps *corps, PositionMonde position, double distance, int surX) {
    PositionMonde suivante;
    double pas;
    int nbPas;
    int i;

    nbPas = collisionsNombreDePas(&distance);
    if (nbPas == 0) {
        return position;
    }
    pas = distance / nbPas;
    for (i = 0; i < nbPas; i++) {
        if (!collisionsEssayerPas(corps, position, pas, surX, &suivante)) {
            return collisionsAvancerAuContact(corps, position, pas, surX);
        }
        position = suivante;
    }
    return position;
}

PositionMonde collisionsDeplacer(const Monde *monde, PositionMonde depart, double dx, double dy, double demi, ModeDeplacement mode, const PositionTuile *obstacles, int nbObstacles) {
    Corps corps;
    PositionMonde position;

    if (!isfinite(dx) || !isfinite(dy)
        || !collisionsPositionLibre(monde, depart, demi, mode, obstacles, nbObstacles)) {
        return depart;
    }
    corps.monde = monde;
    corps.demi = demi;
    corps.mode = mode;
    corps.obstacles = obstacles;
    corps.nbObstacles = nbObstacles;
    /* x puis y : un axe bloque n'arrete pas l'autre, le corps glisse le long des murs */
    position = collisionsDeplacerAxe(&corps, depart, dx, 1);
    return collisionsDeplacerAxe(&corps, position, dy, 0);
}
