#ifndef ENTREES_H
#define ENTREES_H

#include <allegro5/allegro.h>

/*
 * Module entrees (3.6, 3.5.8, annexe 5.3).
 * Il traduit les evenements Allegro (clavier, souris, manette) en actions abstraites et tient a jour un
 * tableau d'etats. Les autres modules ne lisent QUE ce tableau : ils ne savent pas quel peripherique est
 * utilise. Ajouter un peripherique ne demande de modifier que entrees.c.
 */

/* Annexe 5.3, completee des actions exigees par le tableau des controles 3.6.2 (P13). */
typedef enum {
    ACT_HAUT, ACT_BAS, ACT_GAUCHE, ACT_DROITE,
    ACT_INTERAGIR, ACT_ANNULER, ACT_INVENTAIRE,
    ACT_MINICARTE, ACT_PAUSE,
    /* ajouts : selection rapide d'un objet (touches 1 a 5, molette, LB / RB) */
    ACT_RAPIDE_PRECEDENT, ACT_RAPIDE_SUIVANT,
    ACT_RAPIDE_1, ACT_RAPIDE_2, ACT_RAPIDE_3, ACT_RAPIDE_4, ACT_RAPIDE_5,
    /* ajouts : choix direct d'un coup en duel (3.5.8 ; manette : reponse de Constantin n. 10) */
    ACT_DUEL_PIERRE, ACT_DUEL_FEUILLE, ACT_DUEL_CISEAUX,
    NB_ACTIONS
} Action;

typedef enum { PERIPH_CLAVIER, PERIPH_MANETTE } Peripherique;

/*
 * Disposition d'une manette Xbox sous Windows, MESUREE sur ce projet avec une manette Xbox 360
 * (virtuelle). La croix directionnelle est un stick, pas des boutons ; vers le haut, l'axe 1
 * vaut -1 pour la croix comme pour le stick gauche. Les boutons ont les memes numeros dans les deux versions
 * d'Allegro, mais pas les sticks : Allegro 5.0 (la version de l'equipe) lit la manette par DirectInput, ou
 * le stick 0 est le stick gauche (son axe 2 est la paire de gachettes) et le stick 2 la croix ; Allegro 5.2
 * la lit par XInput, ou le stick 0 est la croix et le stick 1 le stick gauche.
 */
#if ALLEGRO_VERSION == 5 && ALLEGRO_SUB_VERSION == 0
#define MANETTE_STICK_CROIX 2
#define MANETTE_STICK_GAUCHE 0
#define MANETTE_STICK_DROIT 1     /* ignore par le jeu */
#else
#define MANETTE_STICK_CROIX 0
#define MANETTE_STICK_GAUCHE 1
#define MANETTE_STICK_DROIT 2     /* ignore par le jeu */
#endif
#define MANETTE_BOUTON_A 0
#define MANETTE_BOUTON_B 1
#define MANETTE_BOUTON_X 2
#define MANETTE_BOUTON_Y 3
#define MANETTE_BOUTON_LB 4
#define MANETTE_BOUTON_RB 5
#define MANETTE_BOUTON_BACK 6
#define MANETTE_BOUTON_START 7

typedef struct {
    /* --- le tableau d'etats, lu par les autres modules --- */
    int maintenue[NB_ACTIONS];   /* 1 tant que l'action est tenue (clavier ou manette) */
    int appuyee[NB_ACTIONS];     /* 1 si l'action a ete declenchee depuis le dernier entreesFinTour */
    double axeX, axeY;           /* deplacement demande, norme <= 1 ; x vers la droite, y vers le bas */
    int sourisX, sourisY;        /* position de la souris dans la fenetre, en pixels */
    int sourisClic;              /* 1 si un clic gauche a eu lieu depuis le dernier entreesFinTour */
    int sourisBougee;            /* 1 si la souris a bouge depuis le dernier entreesFinTour */
    Peripherique dernierPeripherique;   /* 3.6.1 : pour adapter les icones d'aide */
    /* --- etat interne du module --- */
    int touches[NB_ACTIONS];     /* nombre de touches du clavier actuellement tenues pour cette action */
    int boutons[NB_ACTIONS];     /* 1 si un bouton de manette tient cette action */
    double stickX, stickY;       /* stick gauche brut, chaque axe dans [-1, 1] */
    double croixX, croixY;       /* croix directionnelle brute, chaque axe dans [-1, 1] */
} EtatEntrees;

/* Tout a zero, dernier peripherique = clavier. */
void entreesInitialiser(EtatEntrees *e);

/*
 * Traite un evenement Allegro et met le tableau a jour. Les evenements non concernes sont ignores.
 *
 * Clavier (ALLEGRO_EVENT_KEY_DOWN / KEY_UP), tableau 3.6.2 :
 *   Z ou fleche haut -> ACT_HAUT        S ou fleche bas -> ACT_BAS
 *   Q ou fleche gauche -> ACT_GAUCHE    D ou fleche droite -> ACT_DROITE
 *   E, Entree, Entree du pave numerique -> ACT_INTERAGIR
 *   Echap -> ACT_ANNULER ET ACT_PAUSE (les deux a la fois, P8)      Retour arriere -> ACT_ANNULER
 *   TAB -> ACT_INVENTAIRE               M -> ACT_MINICARTE
 *   1 a 5 (rangee du haut et pave numerique) -> ACT_RAPIDE_1 a ACT_RAPIDE_5
 *   1, 2, 3 commandent AUSSI ACT_DUEL_PIERRE, ACT_DUEL_FEUILLE, ACT_DUEL_CISEAUX (3.5.8) : c'est le jeu
 *   qui lit l'une ou l'autre action selon qu'un duel est en cours.
 *   Deux touches peuvent tenir la meme action : elle reste maintenue tant qu'il en reste une enfoncee.
 *
 * Souris : ALLEGRO_EVENT_MOUSE_AXES met a jour sourisX / sourisY (et sourisBougee si la position change) ;
 *   molette (dz) : dz > 0 -> ACT_RAPIDE_PRECEDENT appuyee, dz < 0 -> ACT_RAPIDE_SUIVANT appuyee ;
 *   ALLEGRO_EVENT_MOUSE_BUTTON_DOWN bouton 1 -> sourisClic (et position mise a jour).
 *
 * Manette (toutes les manettes sont confondues) :
 *   A -> ACT_INTERAGIR   B -> ACT_ANNULER   Y -> ACT_INVENTAIRE   LB -> ACT_RAPIDE_PRECEDENT
 *   RB -> ACT_RAPIDE_SUIVANT   Back -> ACT_MINICARTE   Start -> ACT_PAUSE
 *   Choix direct en duel (reponse n. 10) : X -> ACT_DUEL_PIERRE ; Y commande AUSSI ACT_DUEL_FEUILLE ;
 *   B commande AUSSI ACT_DUEL_CISEAUX. Un bouton commande donc au plus deux actions.
 *   ALLEGRO_EVENT_JOYSTICK_AXIS : stick MANETTE_STICK_GAUCHE -> stickX (axe 0), stickY (axe 1) ;
 *     stick MANETTE_STICK_CROIX -> croixX (axe 0), croixY (axe 1). Les autres sticks sont ignores.
 *   Une direction est "tenue par la manette" si la croix ou le stick gauche depasse SEUIL_STICK_MENU dans
 *     ce sens (ex. ACT_GAUCHE si croixX < -0.5 ou stickX < -0.5) : c'est ce qui navigue dans les menus.
 *   ALLEGRO_EVENT_JOYSTICK_CONFIGURATION (branchement a chaud) : appelle al_reconfigure_joysticks() et
 *     remet a zero tout l'etat de la manette (boutons, stick, croix).
 *
 * maintenue[a] vaut 1 si le clavier ou la manette tient l'action. appuyee[a] passe a 1 a l'instant ou
 * maintenue[a] passe de 0 a 1 (et pour chaque cran de molette), et y reste jusqu'a entreesFinTour.
 * appuyee[] est un drapeau : plusieurs appuis ou plusieurs crans dans le meme tour n'en font qu'un.
 *
 * dernierPeripherique : PERIPH_CLAVIER apres une touche enfoncee, un clic ou un mouvement de souris ;
 * PERIPH_MANETTE apres un bouton de manette enfonce ou un axe pousse au-dela de ZONE_MORTE_STICK.
 */
void entreesTraiterEvenement(EtatEntrees *e, const ALLEGRO_EVENT *evenement);

/*
 * A appeler au debut de chaque tour de boucle de jeu, avant la logique : calcule axeX / axeY (3.6.3).
 *  - Si au moins une touche de direction du clavier est tenue, le clavier l'emporte : chaque axe vaut
 *    -1, 0 ou +1 (deux touches opposees s'annulent) ; si les deux axes sont non nuls, le vecteur est
 *    divise par racine de 2.
 *  - Sinon le stick gauche : si sa norme est < ZONE_MORTE_STICK, (0, 0) ; sinon le vecteur du stick,
 *    ramene a une norme de 1 s'il la depasse (P22). La croix directionnelle ne deplace pas le joueur.
 */
void entreesPreparerTour(EtatEntrees *e);

/* A appeler a la fin de chaque tour, apres la logique : remet appuyee[], sourisClic, sourisBougee a 0. */
void entreesFinTour(EtatEntrees *e);

/* Relache tout (la fenetre a perdu le focus) : plus aucune action maintenue ni appuyee, axes a zero. */
void entreesRelacherTout(EtatEntrees *e);

/*
 * Nom de la touche ou du bouton a afficher dans les aides a l'ecran, selon le dernier peripherique
 * (3.6.1, 3.6.6). Exemples : ACT_INTERAGIR -> "E" ou "A" ; ACT_INVENTAIRE -> "TAB" ou "Y" ;
 * ACT_ANNULER -> "Échap" ou "B" ; ACT_PAUSE -> "Échap" ou "Start" ; ACT_MINICARTE -> "M" ou "Back" ;
 * ACT_DUEL_PIERRE -> "1" ou "X" ; ACT_DUEL_FEUILLE -> "2" ou "Y" ; ACT_DUEL_CISEAUX -> "3" ou "B".
 * Jamais NULL : une action sans touche donne "".
 */
const char *entreesNomAide(const EtatEntrees *e, Action action);

#endif
