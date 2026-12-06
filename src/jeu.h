#ifndef JEU_H
#define JEU_H

#include <stddef.h>

#include "carte.h"
#include "dialogue.h"
#include "duel.h"
#include "entrees.h"
#include "interactions.h"
#include "inventaire.h"
#include "joueur.h"
#include "menus.h"
#include "pnj.h"
#include "quete.h"
#include "temps.h"
#include "transports.h"

/*
 * Module jeu : l'etat complet d'une partie et la machine a etats qui relie tous les modules.
 * Toute la logique passe par jeuMettreAJour, appelee une fois par tour de boucle (1/FPS seconde) avec le
 * tableau d'etats des entrees. Ce module ne dessine rien et n'appelle pas Allegro : l'affichage lit la
 * structure Jeu, le son lit le tableau `sons`.
 */

#define MAX_CHEMIN 4096             /* tuiles memorisees pour la route du plan */
#define TAILLE_DOSSIER 260
#define DUREE_MESSAGE_S 3.0         /* duree d'affichage d'un message a l'ecran (non precisee) */
#define NB_CASES_CURSEUR (NB_CASES + NB_RAPIDES)

typedef enum {
    JEU_MENU,            /* menu principal et ses ecrans */
    JEU_PRESENTATION,    /* ecran de presentation du niveau : le decompte n'a pas commence (3.1.5) */
    JEU_EXPLORATION,     /* le joueur se deplace dans la ville */
    JEU_INVENTAIRE,      /* inventaire complet ouvert : "pause visuelle", le temps continue (3.4.2 b) */
    JEU_DIALOGUE,        /* conversation avec un PNJ : le temps continue (3.4.3) */
    JEU_DUEL,            /* duel : le temps continue (3.5.6) */
    JEU_PORTE,           /* fondu de 0,3 s pendant le passage d'une porte (3.4.1) */
    JEU_PAUSE,           /* menu pause : tout est fige, compte a rebours compris (3.6.5) */
    JEU_VICTOIRE,        /* ecran de victoire avec le temps restant (3.1.6) */
    JEU_DEFAITE,         /* le temps est ecoule (3.1.4) */
    JEU_QUITTER          /* le programme doit se fermer */
} EtatJeu;

/*
 * Les sons que le jeu peut demander. 3.1.5 ne definit que SON_ALERTE ; les autres accompagnent ce que le
 * joueur vient de faire. Le module son associe un fichier a chaque valeur (sonNomFichier).
 */
typedef enum {
    SON_ALERTE,         /* 3.1.5 : chaque seconde sous 10 s */
    SON_CURSEUR,        /* la selection a change : menu, inventaire, choix d'un dialogue, coup d'un duel */
    SON_VALIDER,        /* la touche de validation dans un menu ou un texte */
    SON_ANNULER,        /* la touche d'annulation dans un menu ou un texte */
    SON_PIECE,          /* le joueur a plus d'argent qu'au debut du tour */
    SON_OBJET,          /* le joueur a recu un objet, ou sa carte */
    SON_ACHAT,          /* le joueur a paye : commercant, indice, carte, velo */
    SON_REFUS,          /* action impossible */
    SON_FOUILLE,        /* une fouille commence */
    SON_VELO,           /* le joueur monte a velo ou le repose */
    SON_PORTE,          /* une porte est franchie */
    SON_DIALOGUE,       /* un dialogue s'ouvre */
    SON_DUEL_DEBUT,     /* un duel commence */
    SON_DUEL_GAGNE,     /* manche gagnee */
    SON_DUEL_PERDU,     /* manche perdue */
    SON_DUEL_EGALITE,   /* egalite */
    SON_VICTOIRE,       /* la partie est gagnee */
    SON_DEFAITE,        /* le temps est ecoule */
    NB_SONS
} Son;

typedef struct {
    EtatJeu etat;
    EtatJeu etatAvantPause;         /* etat a retrouver quand la pause se referme */
    char dossier[TAILLE_DOSSIER];   /* dossier des donnees, pour recharger le monde a chaque partie */

    Monde *monde;                   /* NULL tant qu'aucune partie n'est lancee */
    Pnj *pnjs;
    int nbPnj;

    Joueur joueur;
    Inventaire inventaire;
    int rapideActif;                /* emplacement actif de la barre rapide, 0 a NB_RAPIDES - 1 */
    CompteARebours chrono;
    Journal journal;

    Menu menu;
    Dialogue dialogue;
    Duel duel;
    int pnjDuel;                    /* indice du PNJ affronte, -1 hors duel */
    Fouille fouille;
    Cible cible;                    /* ce que le joueur vise ce tour : sert a la bulle d'invite */

    int miniCarteVisible;           /* la mini-carte est une incrustation qu'on affiche ou masque (P31) */
    PositionTuile *chemin;          /* route du plan, MAX_CHEMIN cases allouees */
    int longueurChemin;             /* 0 si aucune route a afficher */
    PositionTuile tuileChemin;      /* tuile du joueur lors de la derniere mise a jour de la route */
    double delaiRoute;              /* secondes avant qu'un nouveau calcul de route soit permis */

    double fonduRestant;            /* JEU_PORTE : secondes restantes du fondu */
    int porteSection;               /* JEU_PORTE : destination */
    double porteX, porteY;
    int porteFranchie;              /* JEU_PORTE : 1 quand le joueur a deja ete deplace (moitie du fondu) */

    char message[MAX_TEXTE];        /* message affiche a l'ecran, vide si aucun */
    double dureeMessage;

    int curseurInventaire;          /* JEU_INVENTAIRE : 0 a 11 = grille, 12 a 16 = barre rapide */
    int confirmationJeter;          /* JEU_INVENTAIRE : 1 quand le jeu demande "Jeter ... ?" (P28) */

    int dansZoneEcole;              /* le joueur etait deja dans la zone d'entree de l'ECE au tour precedent */
    int sons[NB_SONS];              /* 1 si ce son doit etre joue ce tour */
} Jeu;

/*
 * Prepare le jeu : tout a zero, menu principal ouvert (etat JEU_MENU), dossier des donnees memorise.
 * Verifie que le monde se charge (mondeCharger sur <dossier>, pnjCharger sur <dossier>/pnj.txt) puis le
 * libere : une erreur de donnees est signalee tout de suite. Alloue `chemin`.
 * Retourne 1 si tout va bien, 0 sinon en ecrivant la cause dans erreur.
 */
int jeuInitialiser(Jeu *jeu, const char *dossier, char *erreur, size_t tailleErreur);

/* Libere le monde, les PNJ et le chemin. Peut etre appelee plusieurs fois. */
void jeuLiberer(Jeu *jeu);

/*
 * Lance une partie neuve : recharge le monde et les PNJ depuis le dossier (les fouilles et les PNJ
 * repartent de zero), place le joueur au depart, vide l'inventaire et le journal, emplacement rapide 0,
 * compte a rebours a DUREE_PARTIE_S non demarre, mini-carte masquee, aucun message, etat
 * JEU_PRESENTATION. Retourne 1, ou 0 si le rechargement echoue (l'etat reste JEU_MENU).
 */
int jeuNouvellePartie(Jeu *jeu);

/* Affiche un message pendant DUREE_MESSAGE_S (il remplace le precedent). Texte NULL = efface. */
void jeuAfficherMessage(Jeu *jeu, const char *texte);

/* 1 si l'etat est JEU_QUITTER. */
int jeuDoitQuitter(const Jeu *jeu);

/*
 * UN TOUR DE BOUCLE (dt = PAS_DE_TEMPS). Au debut de chaque tour, le tableau `sons` est remis a zero.
 *
 * LES SONS. Le tableau `sons` est remis a zero au debut du tour, puis rempli ainsi. La plupart des sons se
 * deduisent de ce qui a CHANGE pendant le tour : le jeu compare son etat a la fin du tour a ce qu'il etait
 * au debut. Un tour peut demander plusieurs sons.
 *   SON_ALERTE        tempsSignalSonore (3.1.5), dans les cinq etats ou la partie se joue.
 *   SON_VICTOIRE      l'etat vient de devenir JEU_VICTOIRE.
 *   SON_DEFAITE       l'etat vient de devenir JEU_DEFAITE.
 *   SON_PORTE         l'etat vient de devenir JEU_PORTE.
 *   SON_DIALOGUE      l'etat vient de devenir JEU_DIALOGUE.
 *   SON_DUEL_DEBUT    l'etat vient de devenir JEU_DUEL.
 *   SON_DUEL_GAGNE, SON_DUEL_PERDU, SON_DUEL_EGALITE
 *                     pendant un duel, l'etat du duel vient de devenir D_RESOLUTION : le son suit
 *                     duel.resultatManche (une fois par manche).
 *   Les quatre sons suivants (SON_VELO, SON_PIECE, SON_ACHAT, SON_OBJET) ne se deduisent que si l'etat au
 *   debut du tour est l'un des cinq ou la partie se joue : depuis le menu, "Jouer" remplace la partie
 *   precedente par une neuve, et les comparer donnerait de faux sons.
 *   SON_VELO          joueur.mode n'est plus le meme qu'au debut du tour (il monte a velo ou le repose).
 *   SON_PIECE         inventaire.argent est plus grand qu'au debut du tour.
 *   SON_ACHAT         inventaire.argent est plus petit qu'au debut du tour, sauf si l'etat au debut du tour
 *                     etait JEU_DUEL (une mise perdue se signale par SON_DUEL_PERDU, pas par un achat).
 *   SON_OBJET         le nombre total d'objets des cases de l'inventaire est plus grand qu'au debut du tour,
 *                     ou aCarteEtudiante vient de passer a 1.
 *   SON_FOUILLE       une fouille vient de commencer (fouilleCommencer a ete appelee ce tour).
 *   SON_REFUS         le jeu vient d'afficher un refus : "Accès refusé, il vous faut votre carte",
 *                     "Il vous manque <n> pièces." a une station, "Garez-vous sur le trottoir pour rendre le
 *                     vélo." ou "Descendez du vélo pour entrer." ; ou bien, l'etat etant JEU_DIALOGUE au
 *                     debut et a la fin du tour, ACT_INTERAGIR est appuyee hors de l'etat DLG_MESSAGE (une
 *                     action, pas la fermeture d'un message) et la reponse du PNJ est un refus
 *                     (dialogueMessageEstRefus) : argent manquant, rupture de stock, inventaire plein.
 *   SON_CURSEUR       la selection a change pendant le tour sans que l'etat du jeu change : menu.selection
 *                     (JEU_MENU, JEU_PAUSE, l'ecran du menu restant le meme), curseurInventaire
 *                     (JEU_INVENTAIRE), dialogue.selection en DLG_CHOIX et dialogue.selectionListe en DLG_ACHAT
 *                     et DLG_VENTE (JEU_DIALOGUE, l'etat du dialogue restant le meme), duel.selection
 *                     (JEU_DUEL, pendant D_CHOIX seulement). Jamais au meme tour que SON_VALIDER ou
 *                     SON_ANNULER : une seule action, un seul son.
 *   SON_VALIDER       ACT_INTERAGIR est appuyee et l'etat au debut du tour etait JEU_MENU, JEU_PAUSE,
 *                     JEU_PRESENTATION, JEU_INVENTAIRE, JEU_DIALOGUE, JEU_VICTOIRE ou JEU_DEFAITE ; ou bien
 *                     un clic de souris (sourisClic) a valide une entree du menu, l'etat au debut du tour
 *                     etant JEU_MENU ou JEU_PAUSE : l'etat du jeu, l'ecran du menu ou un volume a change.
 *   SON_ANNULER       ACT_ANNULER est appuyee et l'etat au debut du tour etait JEU_MENU, JEU_PAUSE,
 *                     JEU_INVENTAIRE ou JEU_DIALOGUE.
 * Quand l'etat AU DEBUT du tour est JEU_PAUSE, seuls SON_CURSEUR, SON_VALIDER et SON_ANNULER peuvent etre
 * demandes (reprendre un dialogue ou un duel ne le "commence" pas). Le tour ou la pause s'ouvre se joue
 * encore : son signal d'alerte, s'il tombe ce tour-la, est demande.
 *
 * LE TEMPS (3.1.5, 3.6.5). Dans les cinq etats ou la partie se joue (JEU_EXPLORATION, JEU_INVENTAIRE,
 * JEU_DIALOGUE, JEU_DUEL, JEU_PORTE), le compte a rebours avance (tempsMettreAJour), le delai neutre des
 * PNJ et le bonus de boisson vieillissent, le message a l'ecran vieillit, et sons[SON_ALERTE] recoit
 * tempsSignalSonore. En JEU_PRESENTATION et en JEU_PAUSE, rien ne bouge. En JEU_VICTOIRE et JEU_DEFAITE le
 * temps est arrete : l'ecran de victoire montre le temps restant au moment de l'entree dans l'ecole.
 * DEFAITE : des que tempsEstEcoule, l'etat passe a JEU_DEFAITE ; exception 3.5.6 : pendant un duel dont
 * l'etat est D_CHOIX ou D_REVELATION, la manche en cours se termine d'abord (la defaite est prononcee des
 * que le duel quitte ces deux etats).
 *
 * LA PAUSE (3.6.5, 3.5.7, P8). Seule ACT_PAUSE ouvre la pause (Echap ou Start) ; ACT_ANNULER seule (Retour
 * arriere, bouton B) ne l'ouvre jamais. En JEU_EXPLORATION, ACT_PAUSE appuyee ouvre la pause. En
 * JEU_INVENTAIRE, JEU_DIALOGUE et JEU_DUEL, ACT_ANNULER est traitee d'abord par l'etat (fermer, fuir) ; si
 * ACT_PAUSE est appuyee, la pause s'ouvre quand ACT_ANNULER n'est pas appuyee (bouton Start) ou quand elle
 * n'a rien eu a annuler ce tour (Echap pendant un duel, hors de l'etape de la mise). Ouvrir la pause :
 * etatAvantPause = etat, tempsMettreEnPause(1), menuOuvrir(ECRAN_PAUSE), etat = JEU_PAUSE.
 *
 * JEU_MENU : menuMettreAJour. MENU_JOUER -> jeuNouvellePartie (en cas d'echec, jeuNouvellePartie ecrit la
 *   cause dans `message` et le menu reste ouvert). MENU_QUITTER_JEU -> JEU_QUITTER.
 * JEU_PRESENTATION : ACT_INTERAGIR appuyee -> tempsDemarrer, etat = JEU_EXPLORATION (P32).
 * JEU_PAUSE : menuMettreAJour. MENU_REPRENDRE -> tempsMettreEnPause(0), etat = etatAvantPause.
 *   MENU_QUITTER_PARTIE -> la partie est abandonnee : menuOuvrir(ECRAN_PRINCIPAL), etat = JEU_MENU.
 * JEU_VICTOIRE, JEU_DEFAITE : ACT_INTERAGIR appuyee -> menuOuvrir(ECRAN_PRINCIPAL), etat = JEU_MENU.
 *
 * JEU_EXPLORATION, dans cet ordre :
 *  1. Fouille en cours (P24) : le joueur ne bouge pas et aucune touche n'agit, sauf la pause ;
 *     fouilleMettreAJour ; a la fin : interactionsRecolter sur l'element, message interactionsTexteRecolte.
 *     Le tour s'arrete la.
 *  2. Barre rapide (3.4.2 a) : ACT_RAPIDE_1 a 5 choisissent l'emplacement ; ACT_RAPIDE_PRECEDENT /
 *     SUIVANT reculent / avancent d'un emplacement, en boucle.
 *  3. ACT_MINICARTE appuyee : affiche ou masque la mini-carte. ACT_INVENTAIRE appuyee : curseur 0,
 *     confirmation a 0, etat = JEU_INVENTAIRE (le tour s'arrete la).
 *  4. Deplacement : joueurDeplacer avec les axes des entrees et pnjObstacles de la section.
 *  5. Entree de l'ECE (3.1.4) : si la tuile du joueur porte DECOR_ENTREE_ECOLE et qu'il n'y etait pas au
 *     tour precedent : avec la carte (aCarteEtudiante) -> etat = JEU_VICTOIRE et le tour s'arrete la ;
 *     sans la carte -> message "Accès refusé, il vous faut votre carte" et la partie continue.
 *     dansZoneEcole est mis a jour.
 *  6. Defi impose (3.5.2) : pnjRivalQuiDefie (qui ne rend qu'un rival ayant encore de quoi miser) ; si un
 *     rival defie et que duelMisePossible(son enjeu, argent) -> le duel commence contre lui (voir LANCER UN
 *     DUEL). Le tour s'arrete la.
 *  7. Cible : cible = interactionsChercherCible.
 *  8. ACT_INTERAGIR appuyee :
 *     cible VERBE_FOUILLER -> fouilleCommencer.
 *     cible VERBE_RAMASSER -> interactionsRecolter, message.
 *     cible VERBE_LOUER -> transportsUtiliserStation au prix de l'element ; message "Vélo loué.",
 *        "Vous reprenez votre vélo.", "Vélo rendu.", "Il vous manque <n> pièces." (1 pièce au singulier)
 *        ou "Garez-vous sur le trottoir pour rendre le vélo." (STATION_RETOUR_IMPOSSIBLE).
 *     cible VERBE_ENTRER -> si transportsPeutPasserPorte : etat = JEU_PORTE, fonduRestant =
 *        DUREE_FONDU_PORTE_S, destination = celle de l'element, porteFranchie = 0 ; sinon message
 *        "Descendez du vélo pour entrer.".
 *     cible VERBE_PARLER -> dialogueOuvrir ; si le dialogue s'est ouvert, etat = JEU_DIALOGUE.
 *     aucune cible -> l'objet actif de la barre rapide s'utilise s'il est pertinent (P29, P33) :
 *        BOISSON : retire 1, joueurActiverBoisson, message "Boisson énergisante : +10 % de vitesse." ;
 *        PLAN : retire 1, journal.planActif = 1, message "La route la plus courte est sur la mini-carte." ;
 *        INDICE : retire 1, journal.sectionCarteRevelee = la section ou se trouve la carte (element dont
 *          l'objet est CARTE, ou PNJ qui la detient), message "La carte est dans : <titre de la section>."
 *          (si le joueur a deja sa carte : rien n'est retire, message "Vous avez déjà votre carte.") ;
 *        sinon rien : on ne descend de velo qu'a une station (reponse de Constantin n. 14).
 *  9. Route du plan (3.4.3, P34) : si journal.planActif, `chemin` tient la route de la tuile du joueur a
 *     l'entree de l'ECE (mondeChercherChemin, dans le mode du joueur). Sur un grand plan, la recalculer a
 *     chaque tuile couterait trop : quand la tuile du joueur change,
 *       - s'il vient d'avancer sur la tuile suivante de la route, la route est simplement raccourcie de sa
 *         premiere tuile (aucun calcul) ;
 *       - sinon il a quitte la route : elle est recalculee, mais au plus une fois par
 *         DELAI_RECALCUL_ROUTE_S (delaiRoute, en secondes, decompte a chaque tour d'exploration).
 *     Elle est recalculee tout de suite, sans attendre ce delai, quand le plan vient d'etre utilise et
 *     quand le joueur monte a velo ou en descend (la route n'est pas la meme a pied et a velo).
 *
 * JEU_PORTE : fonduRestant diminue ; a la moitie du fondu le joueur est deplace (joueurPlacer) une seule
 *   fois ; a 0, etat = JEU_EXPLORATION. Aucune touche n'agit.
 *
 * JEU_INVENTAIRE (3.4.2 b) : ACT_GAUCHE / DROITE / HAUT / BAS deplacent le curseur dans la grille de
 *   NB_COLONNES_INVENTAIRE colonnes (cases 0 a 11) puis la barre rapide (cases 12 a 16), sans boucle.
 *   Sans confirmation en cours : ACT_INTERAGIR appuyee sur une case non vide et non verrouillee ->
 *   confirmationJeter = 1 (P28) ; ACT_ANNULER ou ACT_INVENTAIRE appuyee -> etat = JEU_EXPLORATION.
 *   Avec confirmation : le curseur est fige (les directions sont ignorees, pour que la case jetee soit bien
 *   celle de la question) ; ACT_INTERAGIR -> inventaireJeter, confirmation a 0 ; ACT_ANNULER ->
 *   confirmation a 0 ; ACT_INVENTAIRE -> confirmation a 0 et etat = JEU_EXPLORATION.
 *
 * JEU_DIALOGUE : dialogueMettreAJour. DLG_TERMINE -> JEU_EXPLORATION. DLG_DUEL -> LANCER UN DUEL contre
 *   dialogue.pnj.
 *
 * LANCER UN DUEL : pnjDuel = indice du PNJ, duelDemarrer(profil, coupFavori, enjeu du PNJ), etat = JEU_DUEL.
 *   Pendant un duel, les touches 1, 2, 3 et les boutons X, Y, B sont lus par le duel (ACT_DUEL_...) : ni la
 *   barre rapide ni l'inventaire ne reagissent.
 * JEU_DUEL : duelMettreAJour. Quand le duel atteint D_FIN (3.5.5, 3.5.7), puis retour a JEU_EXPLORATION :
 *   DUEL_VICTOIRE : pnjMarquerVaincu ; ENJEU_ARGENT : + valeur ; ENJEU_OBJET : inventaireAjouter(objet, 1),
 *     et si l'inventaire est plein l'objet n'est pas recu (P30) : le message le dit sans accorder de
 *     participe au nom de l'objet ("Gagné ! Inventaire plein : impossible de recevoir <objet>.") ;
 *     sinon message "Gagné !" suivi du gain.
 *   DUEL_DEFAITE : ENJEU_ARGENT : - valeur (jamais sous 0) ; ENJEU_OBJET : inventairePerdreObjetNonEssentiel ;
 *     ENJEU_TEMPS : tempsAppliquerVariation(-MALUS_DEFAITE_S) ; ENJEU_PASSAGE : rien (le PNJ bloque
 *     toujours : detour) ; message "Perdu !" suivi de la perte.
 *   DUEL_FUITE : tempsAppliquerVariation(-MALUS_FUITE_S) ; le PNJ reste hostile.
 *   Dans tous les cas pnjDuel = -1.
 */
void jeuMettreAJour(Jeu *jeu, const EtatEntrees *e);

#endif
