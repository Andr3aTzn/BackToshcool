#ifndef JOUEUR_H
#define JOUEUR_H

#include "carte.h"
#include "collisions.h"
#include "reglages.h"

/*
 * Module joueur (3.2.2, 3.6.3) : la position du personnage, sa vitesse, la direction de son regard.
 * Le joueur recoit un vecteur de deplacement deja prepare par le module entrees (axeX, axeY, norme <= 1).
 */

#define DEMI_COTE_JOUEUR 0.3    /* le joueur est un carre de 0.6 tuile de cote */

typedef struct {
    int section;             /* indice de la section ou il se trouve */
    double x, y;             /* centre du joueur, en tuiles */
    Direction regard;        /* direction de son sprite : sert a viser les elements interactifs (3.4.1) */
    ModeDeplacement mode;    /* MODE_PIED ou MODE_VELO */
    int aLoueVelo;           /* 1 des que la location est payee : valable jusqu'a la fin de la partie */
    double bonusVitesse;     /* 0, ou BONUS_BOISSON tant que la boisson agit */
    double dureeBonus;       /* secondes restantes du bonus */
    int enMouvement;         /* 1 si le joueur s'est deplace au dernier tour (pour l'animation) */
} Joueur;

/*
 * Place le joueur au depart du monde (monde->sectionDepart, xDepart, yDepart), a pied, sans velo loue,
 * sans bonus, immobile, regard vers le bas.
 */
void joueurInitialiser(Joueur *j, const Monde *monde);

/*
 * Vitesse actuelle en tuiles par seconde : VITESSE_PIED (6) a pied, VITESSE_VELO (12) a velo, multipliee
 * par (1 + bonusVitesse) pendant la boisson energisante (3.4.3 : +10 %). 3.2.2 disait 3 et 6 : doublees (P59).
 */
double joueurVitesse(const Joueur *j);

/*
 * Un tour de deplacement. (axeX, axeY) est le vecteur demande, de norme <= 1 (une norme superieure est
 * ramenee a 1) : la vitesse est proportionnelle a l'inclinaison du stick (3.6.3).
 *  - Deplacement voulu = axe * joueurVitesse * dt, applique par collisionsDeplacer avec DEMI_COTE_JOUEUR
 *    et les obstacles donnes (tuiles occupees par des PNJ) : collisions et passage a la section voisine.
 *  - Regard : si l'axe n'est pas nul, il suit l'axe dominant (|axeX| >= |axeY| : DIR_GAUCHE ou
 *    DIR_DROITE ; sinon DIR_HAUT ou DIR_BAS). Il change meme si le joueur est bloque par un mur.
 *    Axe nul : le regard ne change pas.
 *  - enMouvement = 1 si la position a change, 0 sinon.
 * dt <= 0 ne fait rien.
 */
void joueurDeplacer(Joueur *j, const Monde *monde, double axeX, double axeY, double dt,
                    const PositionTuile *obstacles, int nbObstacles);

/* Pose le joueur ailleurs (passage d'une porte). Ne change ni son mode ni son regard. */
void joueurPlacer(Joueur *j, int section, double x, double y);

/* Tuile sous le centre du joueur. */
PositionTuile joueurTuile(const Joueur *j);

/* Boisson energisante : bonusVitesse = BONUS_BOISSON pendant DUREE_BOISSON_S (la duree repart si deja active). */
void joueurActiverBoisson(Joueur *j);

/* Fait vieillir le bonus ; a 0, bonusVitesse repasse a 0. dt <= 0 ne fait rien. */
void joueurMettreAJourBonus(Joueur *j, double dt);

#endif
