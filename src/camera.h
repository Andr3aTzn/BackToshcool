#ifndef CAMERA_H
#define CAMERA_H

#include "constantes.h"
#include "reglages.h"

/*
 * Module camera : "deplacer le personnage dans une carte de Lyon avec une camera qui le suit" (objectif
 * fonctionnel 1). Calcul seulement : aucune fonction d'Allegro.
 * La vue fait LARGEUR_ECRAN x HAUTEUR_ECRAN pixels ; une tuile fait TAILLE_TUILE pixels.
 *
 * L'habillage du jeu couvre une bande en haut de l'ecran (horloge, pieces) et une bande en bas (ligne
 * d'aide, barre d'acces rapide). La ville se lit dans la ZONE LIBRE entre les deux : c'est elle que la
 * camera cadre en hauteur, pour que le joueur ne passe jamais sous l'habillage, meme au bord d'une section.
 */

#define MARGE_HAUT_VUE 64       /* hauteur de la bande du haut, en pixels */
#define MARGE_BAS_VUE 136       /* hauteur de la bande du bas, en pixels */
#define HAUTEUR_ZONE_LIBRE (HAUTEUR_ECRAN - MARGE_HAUT_VUE - MARGE_BAS_VUE)

typedef struct {
    double x, y;    /* coin haut-gauche de la vue, en pixels du monde (peut etre negatif, voir plus bas) */
} Camera;

/*
 * Place la camera pour une section de largeurSection x hauteurSection tuiles, le joueur etant au point
 * (joueurX, joueurY) en tuiles. Chaque axe est traite separement.
 * En largeur (toute la largeur de l'ecran) :
 *  - la vue est centree sur le joueur : x = joueurX * TAILLE_TUILE - LARGEUR_ECRAN / 2 ;
 *  - elle ne sort jamais de la section : x est ramene dans [0, largeur de la section en pixels -
 *    LARGEUR_ECRAN] ;
 *  - si la section est plus etroite que l'ecran, elle est centree a l'ecran :
 *    x = (largeur de la section en pixels - LARGEUR_ECRAN) / 2, valeur negative.
 * En hauteur (la zone libre, de l'ordonnee ecran MARGE_HAUT_VUE a HAUTEUR_ECRAN - MARGE_BAS_VUE) :
 *  - le joueur est centre dans la zone libre :
 *    y = joueurY * TAILLE_TUILE - (MARGE_HAUT_VUE + HAUTEUR_ZONE_LIBRE / 2) ;
 *  - la section ne quitte jamais la zone libre : y est ramene dans
 *    [-MARGE_HAUT_VUE, hauteur de la section en pixels - (HAUTEUR_ECRAN - MARGE_BAS_VUE)] ;
 *  - si la section est moins haute que la zone libre, elle y est centree :
 *    y = -MARGE_HAUT_VUE - (HAUTEUR_ZONE_LIBRE - hauteur de la section en pixels) / 2.
 * Des dimensions <= 0 (l'une ou l'autre) donnent la camera (0, 0).
 */
Camera cameraCalculer(double joueurX, double joueurY, int largeurSection, int hauteurSection);

/* Convertit un point du monde (en tuiles) en point de l'ecran (en pixels) : tuiles * TAILLE_TUILE - camera. */
void cameraVersEcran(Camera camera, double xTuiles, double yTuiles, double *xEcran, double *yEcran);

#endif
