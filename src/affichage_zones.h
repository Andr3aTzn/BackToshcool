#ifndef AFFICHAGE_ZONES_H
#define AFFICHAGE_ZONES_H

#include "affichage_interne.h"

/*
 * En-tete PRIVE du module affichage, complement de affichage_interne.h : les places de l'ecran qui suivent la
 * zone libre de camera.h. Inclus par affichage.c, affichage_monde.c, affichage_hud.c et le fichier de tests
 * du module.
 *
 * L'habillage tient dans deux bandes : celle du haut (horloge, pieces) dans MARGE_HAUT_VUE pixels, celle du
 * bas (ligne d'aide, barre rapide) dans MARGE_BAS_VUE pixels. La camera cadre la ville entre les deux : c'est
 * la zone libre, [HAUT_VUE_LIBRE, BAS_VUE_LIBRE], ou restent aussi le message de l'exploration, la bulle
 * d'invite et la jauge de la fouille.
 */

#define HAUT_VUE_LIBRE ((float)MARGE_HAUT_VUE)
#define BAS_VUE_LIBRE ((float)(HAUTEUR_ECRAN - MARGE_BAS_VUE))

/* Rectangle de l'ecran, en pixels. */
typedef struct {
    float x1, y1, x2, y2;
} RectangleEcran;

/* Boite du message du jeu et zone de son texte. */
typedef struct {
    RectangleEcran cadre;
    ZoneTexte texte;
} BoiteMessage;

/*
 * Place a l'ecran du dessin du joueur (sa case de TAILLE_SPRITE pixels, posee comme dans la ville) et, s'il
 * y en a une, de la tuile visee (le plus petit rectangle qui contient les deux). Retourne 0 (rectangle nul)
 * si le joueur n'est dans aucune section. (affichage_monde.c)
 */
int affichagePlaceJoueur(const Jeu *jeu, RectangleEcran *place);

/* 1 si les deux rectangles se recouvrent. (affichage_monde.c) */
int affichageSeRecouvrent(const RectangleEcran *a, const RectangleEcran *b);

/*
 * Rectangle de la mini-carte : MINI_X1 a MINI_X2, sauf en JEU_EXPLORATION quand le centre du dessin du
 * joueur est dans la moitie droite de l'ecran : elle passe alors a gauche, a la place symetrique, et ne
 * cache jamais le joueur (affichage.h). (affichage_monde.c)
 */
RectangleEcran affichageRectangleMiniCarte(const Jeu *jeu);

/*
 * Place du message du jeu (jeu->message). En JEU_EXPLORATION et JEU_PORTE (la ville seule), il est dans la
 * zone libre, juste au-dessus de la bande du bas ; s'il y cachait le joueur ou la tuile visee (dernieres
 * lignes d'une section), il passe en haut de la zone libre. Dans les autres etats, il est sous la bande du
 * haut, au-dessus des panneaux. Retourne 0 si le message est vide (ou si jeu est NULL). (affichage_hud.c)
 */
int affichageBoiteMessage(const Ressources *r, const Jeu *jeu, BoiteMessage *boite);

#endif
