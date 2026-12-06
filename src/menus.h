#ifndef MENUS_H
#define MENUS_H

#include "constantes.h"
#include "entrees.h"

/*
 * Module menus (3.6.5, 3.6.6) : menu principal, menu pause, ecran des controles, options de volume et
 * confirmation avant de quitter une partie. Logique seulement : l'affichage lit la structure Menu et les
 * fonctions de description ci-dessous. Les menus se pilotent au clavier, a la manette et a la souris.
 */

#define VOLUME_MAX 10

typedef enum {
    ECRAN_PRINCIPAL,      /* "Jouer", "Contrôles", "Options", "Quitter" */
    ECRAN_PAUSE,          /* 3.6.5 : "Reprendre", "Contrôles", "Options", "Quitter vers le menu principal" */
    ECRAN_CONTROLES,      /* le tableau des controles ; une seule entree : "Retour" */
    ECRAN_OPTIONS,        /* 3.6.6 : "Volume de la musique", "Volume des effets", "Retour" */
    ECRAN_CONFIRMATION    /* 3.6.5 : "Quitter la partie ?" -> "Non", "Oui" */
} EcranMenu;

typedef enum {
    MENU_RIEN,              /* le menu reste ouvert */
    MENU_JOUER,             /* menu principal : lancer une partie */
    MENU_REPRENDRE,         /* menu pause : fermer la pause */
    MENU_QUITTER_PARTIE,    /* pause, apres confirmation : retour au menu principal */
    MENU_QUITTER_JEU        /* menu principal : fermer le programme */
} ResultatMenu;

/*
 * Rectangle de l'ecran. Il ne s'appelle pas « Rectangle » : sous Windows, Allegro 5.0 inclut windows.h, qui
 * declare deja une fonction Rectangle().
 */
typedef struct {
    int x, y, largeur, hauteur;   /* en pixels, dans l'ecran 1280 x 720 */
} RectanglePixels;

typedef struct {
    EcranMenu ecran;
    EcranMenu racine;      /* ECRAN_PRINCIPAL ou ECRAN_PAUSE : l'ecran auquel "Retour" ramene */
    int selection;         /* entree en surbrillance */
    int volumeMusique;     /* 0 a VOLUME_MAX */
    int volumeEffets;      /* 0 a VOLUME_MAX */
} Menu;

/* Menu principal, selection 0, les deux volumes a VOLUME_MAX. */
void menuInitialiser(Menu *m);

/*
 * Ouvre le menu principal ou le menu pause (seules valeurs acceptees pour `racine` ; une autre valeur est
 * traitee comme ECRAN_PRINCIPAL) : ecran = racine, selection 0. Les volumes sont conserves.
 */
void menuOuvrir(Menu *m, EcranMenu racine);

/* Nombre d'entrees de l'ecran courant. */
int menuNbEntrees(const Menu *m);

/* Titre de l'ecran : "BackToSchool", "Pause", "Contrôles", "Options", "Quitter la partie ?". */
const char *menuTitre(const Menu *m);

/* Libelle d'une entree de l'ecran courant, tel que liste dans EcranMenu ("" hors limites). */
const char *menuTexteEntree(const Menu *m, int indice);

/*
 * Zone cliquable d'une entree : rectangles de 480 x 56 pixels centres horizontalement (x = 400), la
 * premiere entree a y = 300, les suivantes tous les 72 pixels. Hors limites : rectangle nul (0, 0, 0, 0).
 * L'affichage dessine les entrees dans ces memes rectangles.
 */
RectanglePixels menuRectangleEntree(const Menu *m, int indice);

/*
 * Un tour de boucle. Retourne ce que le joueur a decide, MENU_RIEN le plus souvent.
 * Navigation : ACT_HAUT / ACT_BAS appuyee -> la selection monte / descend, en boucle. Si la souris a
 *   bouge (sourisBougee) et survole une entree, cette entree devient la selection. Un clic gauche
 *   (sourisClic) sur une entree la selectionne et la valide ; un clic hors de toute entree ne fait rien.
 * Validation : ACT_INTERAGIR appuyee, ou clic sur l'entree.
 *   ECRAN_PRINCIPAL : "Jouer" -> MENU_JOUER ; "Contrôles" -> ECRAN_CONTROLES ; "Options" ->
 *     ECRAN_OPTIONS ; "Quitter" -> MENU_QUITTER_JEU (pas de confirmation : aucune partie a perdre).
 *   ECRAN_PAUSE : "Reprendre" -> MENU_REPRENDRE ; "Contrôles" ; "Options" ; "Quitter vers le menu
 *     principal" -> ECRAN_CONFIRMATION, selection sur "Non".
 *   ECRAN_CONTROLES : "Retour" -> ecran racine.
 *   ECRAN_OPTIONS : "Retour" -> ecran racine ; valider un volume l'augmente de 1 et, au-dela de
 *     VOLUME_MAX, le ramene a 0. Un clic sur la moitie gauche du rectangle d'un volume le diminue de 1,
 *     sur la moitie droite l'augmente de 1 (bornes 0 et VOLUME_MAX, sans boucle).
 *   ECRAN_CONFIRMATION : "Non" -> ECRAN_PAUSE ; "Oui" -> MENU_QUITTER_PARTIE.
 * ECRAN_OPTIONS, sur un volume : ACT_GAUCHE appuyee -> -1, ACT_DROITE appuyee -> +1 (bornes 0 et
 *   VOLUME_MAX, sans boucle).
 * Retour : ACT_ANNULER appuyee -> ECRAN_CONTROLES, ECRAN_OPTIONS : ecran racine ; ECRAN_CONFIRMATION :
 *   ECRAN_PAUSE ; ECRAN_PAUSE : MENU_REPRENDRE ; ECRAN_PRINCIPAL : rien.
 *   ACT_PAUSE appuyee sur ECRAN_PAUSE -> MENU_REPRENDRE (Echap et Start referment la pause).
 * Quand on revient a l'ecran racine, la selection se replace sur l'entree d'ou l'on etait parti
 *   ("Contrôles" ou "Options"). Un seul changement d'ecran par tour.
 */
ResultatMenu menuMettreAJour(Menu *m, const EtatEntrees *e);

#endif
