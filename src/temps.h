#ifndef TEMPS_H
#define TEMPS_H

#include <stddef.h>

/*
 * Module temps : le compte a rebours de la partie (3.1.5).
 * Ce module ne connait ni Allegro ni les autres modules : il recoit le temps ecoule (dt) a chaque tour.
 */

typedef struct {
    double restant;             /* secondes restantes, jamais negatif */
    int demarre;                /* 0 pendant l'ecran de presentation, 1 ensuite */
    int enPause;                /* 1 dans le menu pause : tout est fige */
    double variation;           /* derniere variation appliquee (ex. -15.0), 0 si rien a afficher */
    double dureeVariation;      /* secondes d'affichage restantes de cette variation */
    int derniereSecondeSonnee;  /* derniere seconde affichee pour laquelle le signal sonore a ete demande ;
                                   -1 s'il n'y en a pas (depart, ou temps remonte au-dessus du seuil) */
} CompteARebours;

/* Prepare un compte a rebours de `duree` secondes, non demarre, sans pause, sans variation. */
void tempsInitialiser(CompteARebours *c, double duree);

/* Lance le decompte (fin de l'ecran de presentation). */
void tempsDemarrer(CompteARebours *c);

/* enPause = 1 fige le decompte (menu pause seulement), 0 le relance. */
void tempsMettreEnPause(CompteARebours *c, int enPause);

/*
 * Un tour de boucle. Si le decompte est demarre et pas en pause : retire dt a `restant` (plancher 0) et
 * fait vieillir l'affichage de la variation (a 0, `variation` repasse a 0). Sinon ne change rien.
 * dt negatif est ignore. Un reste inferieur a un milliardieme de seconde compte pour 0 : 480 s retirees
 * par pas de 1/60 s s'epuisent en 28 800 tours exactement, sans tour de retard du aux arrondis.
 */
void tempsMettreAJour(CompteARebours *c, double dt);

/*
 * Ajoute (secondes > 0) ou retire (secondes < 0) du temps : malus de duel, fuite... `restant` ne descend
 * jamais sous 0. La variation est memorisee pour etre affichee a cote de l'horloge pendant
 * DUREE_AFFICHAGE_VARIATION_S. S'applique meme si le decompte est en pause ou pas encore demarre.
 * secondes == 0 ne fait rien, de meme qu'une valeur qui n'est pas une duree (NaN, infini).
 */
void tempsAppliquerVariation(CompteARebours *c, double secondes);

/* 1 si le decompte est demarre et que `restant` vaut 0 : c'est la defaite. */
int tempsEstEcoule(const CompteARebours *c);

/* Secondes a afficher : `restant` arrondi a l'entier superieur (480.0 -> 480, 479.2 -> 480, 0.0 -> 0). */
int tempsSecondesAffichees(const CompteARebours *c);

/* Ecrit l'horloge au format MM:SS ("08:00", "00:59") dans tampon. Ne deborde jamais. */
void tempsFormater(const CompteARebours *c, char *tampon, size_t taille);

/* 1 si restant < SEUIL_ALERTE_VISUELLE_S (60 s) : l'horloge est rouge. */
int tempsEnAlerte(const CompteARebours *c);

/*
 * Clignotement : 1 si l'horloge doit etre dessinee ce tour. Hors alerte : toujours 1.
 * En alerte : 1 pendant la moitie haute de chaque seconde (partie decimale de `restant` >= 0.5), 0 sinon.
 */
int tempsHorlogeVisible(const CompteARebours *c);

/*
 * Signal sonore : sous SEUIL_ALERTE_SONORE_S (restant < 10 s, restant > 0, decompte demarre et pas en
 * pause), retourne 1 une seule fois pour chaque nouvelle valeur de tempsSecondesAffichees, 0 sinon.
 * Si le temps remonte au-dessus du seuil (variation positive), le signal est rearme : chaque seconde
 * sonnera de nouveau en redescendant. Appele une fois par tour par le jeu.
 */
int tempsSignalSonore(CompteARebours *c);

/*
 * Ecrit la variation a afficher ("-15 s", "+10 s") dans tampon et retourne 1 ; retourne 0 (tampon vide)
 * s'il n'y a rien a afficher. Le signe moins est le caractere ASCII '-'.
 */
int tempsFormaterVariation(const CompteARebours *c, char *tampon, size_t taille);

#endif
