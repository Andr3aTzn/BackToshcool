#ifndef DUEL_H
#define DUEL_H

#include "entrees.h"
#include "objets.h"
#include "reglages.h"

/*
 * Module duel : le "Pierre-Feuille-Ciseaux" (3.5, annexe 5.2).
 * C'est une machine a etats appelee une fois par tour de boucle de jeu (figure 2 du document).
 * Le duel ne touche ni a l'inventaire ni au compte a rebours : il expose son issue, et le jeu applique
 * les gains et les malus (3.5.5).
 */

typedef enum { PIERRE = 0, FEUILLE = 1, CISEAUX = 2 } Coup;

typedef enum { D_MISE, D_CHOIX, D_REVELATION, D_RESOLUTION, D_FIN } EtatDuel;

typedef enum { ALEATOIRE, BIAISE, REACTIF } PnjProfil;

/* Les quatre lignes du tableau 3.5.5 (P14). */
typedef enum { ENJEU_ARGENT, ENJEU_OBJET, ENJEU_PASSAGE, ENJEU_TEMPS } TypeEnjeu;

typedef struct {
    TypeEnjeu type;
    int valeur;        /* ENJEU_ARGENT : la mise, identique des deux cotes ("5 pieces contre 5 pieces") */
    TypeObjet objet;   /* ENJEU_OBJET : l'objet que le joueur recoit s'il gagne */
} Enjeu;

typedef enum { DUEL_EN_COURS, DUEL_VICTOIRE, DUEL_DEFAITE, DUEL_FUITE } IssueDuel;

/* Valeurs de retour de resoudre(), telles qu'annoncees par l'annexe 5.2. */
#define RESULTAT_EGALITE 0
#define RESULTAT_VICTOIRE_PNJ 1
#define RESULTAT_VICTOIRE_JOUEUR 2

/* Structure de l'annexe 5.2, champ pour champ, suivie des champs qui lui manquaient. */
typedef struct {
    EtatDuel  etat;
    int       scoreJoueur, scorePnj;
    Coup      coupJoueur, coupPnj, dernierCoupJoueur;
    int       timerChoix;            /* en frames, ex. 5 s * 60 FPS = 300 */
    int       timerAnim;             /* animation de revelation */
    int       egalitesConsecutives;
    PnjProfil profil;                /* ALEATOIRE, BIAISE, REACTIF */
    Enjeu     enjeu;                 /* type + valeur */
    /* --- ajouts (absents de l'annexe) --- */
    Coup      coupFavori;            /* utilise par choisirCoupPnj pour le profil BIAISE (P7) */
    int       aDernierCoupJoueur;    /* 0 tant que le joueur n'a joue aucun coup dans ce duel */
    int       selection;             /* coup en surbrillance : 0 Pierre, 1 Feuille, 2 Ciseaux */
    int       resultatManche;        /* dernier resultat de resoudre() */
    int       timerResultat;         /* en frames : affichage de "Gagne ! / Perdu ! / Egalite !" */
    IssueDuel issue;
} Duel;

/*
 * Regle de resolution, tableau du 3.5.3 (c'est lui qui fait foi, P27).
 * Retourne RESULTAT_EGALITE (0), RESULTAT_VICTOIRE_PNJ (1) ou RESULTAT_VICTOIRE_JOUEUR (2).
 * Formule : (pnj - joueur + 3) % 3. Feuille bat Pierre, Ciseaux bat Feuille, Pierre bat Ciseaux.
 */
int resoudre(Coup joueur, Coup pnj);

/*
 * Tire le coup du PNJ selon son profil (3.5.4). Utilise rand().
 *  - ALEATOIRE : uniforme, 1/3 chacun.
 *  - BIAISE : coupFavori PROBA_COUP_FAVORI % du temps (50 %), sinon l'un des deux AUTRES coups a egalite
 *    (25 % chacun). C'est le tableau 3.5.4 qui fait foi (P7).
 *  - REACTIF : si le joueur a deja joue dans ce duel (aDernierCoupJoueur), PROBA_REACTIF % du temps (60 %)
 *    le coup qui bat dernierCoupJoueur, c'est-a-dire (dernierCoupJoueur + 1) % 3 ; sinon uniforme.
 */
Coup choisirCoupPnj(Duel *d);

/*
 * Commence un duel : etat D_MISE, scores a 0, aucune egalite, aucun dernier coup, selection sur Pierre,
 * tous les timers a 0, issue DUEL_EN_COURS.
 */
void duelDemarrer(Duel *d, PnjProfil profil, Coup coupFavori, Enjeu enjeu);

/*
 * Un tour de boucle de jeu (1/FPS seconde). Le jeu ne l'appelle pas pendant le menu pause (3.5.7).
 *
 * D_MISE (avant la premiere manche) :
 *   ACT_ANNULER appuyee  -> fuite : issue = DUEL_FUITE, etat = D_FIN. Prioritaire sur ACT_INTERAGIR.
 *   ACT_INTERAGIR appuyee -> la manche commence : coupPnj = choisirCoupPnj(d) (tire MAINTENANT, 3.5.3),
 *                            timerChoix = DUREE_CHOIX_DUEL_S * FPS, etat = D_CHOIX.
 * D_CHOIX : dans cet ordre,
 *   ACT_DUEL_PIERRE / ACT_DUEL_FEUILLE / ACT_DUEL_CISEAUX appuyee -> le joueur joue directement ce coup
 *     (clavier 1 / 2 / 3, manette X / Y / B ; si plusieurs sont appuyees, la premiere de cette liste) ;
 *   ACT_INTERAGIR appuyee -> le joueur joue le coup en surbrillance ;
 *   ACT_GAUCHE / ACT_DROITE appuyee -> la surbrillance recule / avance d'un cran, en boucle
 *                                      (a gauche de Pierre : Ciseaux ; a droite de Ciseaux : Pierre) ;
 *   puis, si aucun coup n'a ete joue ce tour : timerChoix diminue de 1 ; arrive a 0, un coup est tire au
 *   hasard a la place du joueur (rand() % 3).
 *   Des qu'un coup est joue : coupJoueur est fixe, selection = coupJoueur,
 *   timerAnim = DUREE_REVELATION_S * FPS, etat = D_REVELATION.
 *   COUP IMPOSE (3.5.7, reponse de Constantin n. 15) : si egalitesConsecutives vaut au moins
 *   EGALITES_AVANT_COUP_IMPOSE (3 egalites de suite), le coup du PNJ tire au debut de la manche est
 *   remplace, a l'instant ou le joueur joue, par l'un des deux coups DIFFERENTS de celui du joueur, a
 *   chances egales : (coupJoueur + 1 + rand() % 2) % 3. La manche ne peut donc plus etre nulle, et elle
 *   est gagnee ou perdue une fois sur deux : le duel ne s'eternise pas.
 *   ACT_ANNULER est ignoree : on ne fuit plus apres la mise (3.5.7).
 * D_REVELATION : timerAnim diminue de 1 ; arrive a 0 : resultatManche = resoudre(coupJoueur, coupPnj) ;
 *   victoire du joueur -> scoreJoueur + 1, egalitesConsecutives = 0 ;
 *   victoire du PNJ    -> scorePnj + 1,    egalitesConsecutives = 0 ;
 *   egalite            -> scores inchanges, egalitesConsecutives + 1 (la manche sera rejouee) ;
 *   puis dernierCoupJoueur = coupJoueur, aDernierCoupJoueur = 1,
 *   timerResultat = DUREE_RESULTAT_S * FPS, etat = D_RESOLUTION.
 * D_RESOLUTION : timerResultat diminue de 1 ; arrive a 0 :
 *   scoreJoueur >= MANCHES_POUR_GAGNER -> issue = DUEL_VICTOIRE, etat = D_FIN ;
 *   scorePnj >= MANCHES_POUR_GAGNER    -> issue = DUEL_DEFAITE,  etat = D_FIN ;
 *   sinon nouvelle manche : coupPnj = choisirCoupPnj(d), timerChoix remis, etat = D_CHOIX.
 * D_FIN : ne fait plus rien.
 */
void duelMettreAJour(Duel *d, const EtatEntrees *e);

/*
 * 3.5.5 : "un duel avec mise d'argent n'est propose que si le joueur possede au moins la mise".
 * Retourne 1 si le duel peut etre propose : toujours pour les enjeux autres que ENJEU_ARGENT ; pour
 * ENJEU_ARGENT, seulement si argentJoueur >= enjeu.valeur.
 */
int duelMisePossible(Enjeu enjeu, int argentJoueur);

/* Nom affiche d'un coup : "Pierre", "Feuille", "Ciseaux" ("" hors limites). */
const char *duelNomCoup(Coup coup);

#endif
