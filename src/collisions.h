#ifndef COLLISIONS_H
#define COLLISIONS_H

#include "carte.h"

/*
 * Module collisions : dit ou un corps peut se tenir et le deplace sans traverser les obstacles
 * (objectif technique du document : "gerer la carte par tuiles et les collisions pour definir les zones
 * accessibles"). Il ne connait que la carte : le joueur lui passe sa position.
 *
 * Un corps est un carre centre sur (x, y), de demi-cote `demi`, en tuiles. La tuile (tx, ty) couvre le
 * carre [tx, tx + 1[ x [ty, ty + 1[ : son centre est (tx + 0.5, ty + 0.5).
 */

typedef struct {
    int section;
    double x, y;    /* en tuiles */
} PositionMonde;

/*
 * Tuile vue DEPUIS une section, y compris au-dela de ses bords : le monde est continu d'une section a sa
 * voisine (3.3). Retourne 1 si la tuile (tx, ty) peut etre occupee dans ce mode :
 *   - dans la grille : sectionTuileFranchissable ;
 *   - hors de la grille par UN seul bord qui a une section voisine : la tuile correspondante de la voisine
 *     (celle que donne mondeTransition, decalee du depassement) doit etre franchissable ;
 *   - hors de la grille par un bord sans voisine, ou par deux bords a la fois (coin) : 0.
 * Une voisine ne compte que si le lien est reciproque (elle renvoie vers `section` par le bord oppose) :
 * un lien a sens unique est traite comme un bord sans voisine, ici et dans collisionsDeplacer.
 * De plus, une tuile qui figure dans `obstacles` n'est jamais libre (un PNJ s'y tient), qu'elle soit dans
 * `section` ou vue dans la voisine a travers le bord. obstacles peut etre NULL si nbObstacles vaut 0.
 */
int collisionsTuileLibre(const Monde *monde, int section, int tx, int ty, ModeDeplacement mode,
                         const PositionTuile *obstacles, int nbObstacles);

/*
 * 1 si le carre de demi-cote `demi` centre sur `position` ne recouvre que des tuiles libres
 * (collisionsTuileLibre). Les bords du carre sont testes avec une marge de 1e-9 pour qu'un carre pose
 * exactement contre un mur ne soit pas considere comme dedans.
 */
int collisionsPositionLibre(const Monde *monde, PositionMonde position, double demi,
                            ModeDeplacement mode, const PositionTuile *obstacles, int nbObstacles);

/*
 * Deplace le corps de (dx, dy) et retourne sa nouvelle position.
 *  - Les deux axes sont traites l'un apres l'autre (x puis y) : si un axe est bloque, l'autre continue,
 *    ce qui fait glisser le corps le long des murs.
 *  - Un deplacement de plus de 0.25 tuile sur un axe est decoupe en pas de 0.25 au plus, pour ne jamais
 *    traverser un obstacle.
 *  - Quand un pas est bloque, le corps avance jusqu'au contact (a 1e-6 pres) et s'arrete sur cet axe.
 *  - Si le CENTRE du corps sort de la grille par un bord qui a une voisine, le corps passe dans la section
 *    voisine : la coordonnee qui traverse le bord repart de l'autre cote (x - largeur a l'est, x + largeur
 *    de la voisine a l'ouest, de meme en y), l'autre coordonnee est conservee, ramenee dans la grille
 *    voisine si elle est plus petite. Le centre ne sort jamais par un bord sans voisine.
 * Si la position de depart n'est pas libre, elle est retournee telle quelle (le corps ne bouge pas).
 */
PositionMonde collisionsDeplacer(const Monde *monde, PositionMonde depart, double dx, double dy,
                                 double demi, ModeDeplacement mode,
                                 const PositionTuile *obstacles, int nbObstacles);

#endif
