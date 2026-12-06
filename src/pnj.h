#ifndef PNJ_H
#define PNJ_H

#include <stddef.h>

#include "carte.h"
#include "constantes.h"
#include "duel.h"
#include "objets.h"
#include "reglages.h"

/*
 * Module pnj (3.4.3, 3.5.2, 3.2.1) : les personnages non-joueurs, leurs donnees et leur etat.
 * Un PNJ ne se deplace pas : il occupe une tuile. Ce module ne gere pas l'ecran de dialogue
 * (voir dialogue.h) ; il dit qui est la, qui bloque, qui defie, et qui est "neutre".
 *
 * Le FORMAT du fichier des PNJ est provisoire (P19), et son contenu reel n'est pas construit (P21).
 */

#define MAX_ARTICLES 6

/* Les cinq lignes du tableau 3.4.3 ; "Duelliste / rival" y est une seule ligne, 3.5.2 les distingue. */
typedef enum {
    PNJ_PASSANT,
    PNJ_COMMERCANT,
    PNJ_INFORMATEUR,
    PNJ_DONNEUR_MISSION,
    PNJ_DUELLISTE,      /* defi volontaire : c'est le joueur qui decide */
    PNJ_RIVAL           /* defi impose : il detecte le joueur dans son rayon de vision */
} TypePnj;

/* Ce qu'il faut reussir pour obtenir un indice ou la carte (3.2.1 : argent, mission ou duel). */
typedef enum { CONDITION_AUCUNE, CONDITION_PAYER, CONDITION_MISSION, CONDITION_DUEL } Condition;

/* 3.2.2 : "livrer un colis, retrouver un objet". */
typedef enum { MISSION_AUCUNE, MISSION_LIVRER, MISSION_RETROUVER } TypeMission;

typedef enum { MISSION_NON_COMMENCEE, MISSION_EN_COURS, MISSION_TERMINEE } EtatMission;

typedef struct {
    TypeObjet objet;
    int prix;       /* prix fixe (3.4.3) */
    int stock;      /* exemplaires restants */
} Article;

typedef struct {
    char identifiant[MAX_NOM];      /* nom interne, unique, sans espace */
    char nom[MAX_NOM];              /* nom affiche dans la boite de dialogue */
    TypePnj type;
    int section;                    /* indice de la section ou il se tient */
    int x, y;                       /* sa tuile */

    char phrases[MAX_PHRASES_SANS_CHOIX][MAX_TEXTE];   /* au plus 3 phrases d'affilee (3.4.3) */
    int nbPhrases;

    /* commerce (commercant seulement) */
    Article articles[MAX_ARTICLES];
    int nbArticles;

    /* indice sur la carte etudiante (3.2.1) */
    int aIndice;
    Condition conditionIndice;      /* CONDITION_AUCUNE = donne sans contrepartie */
    int prixIndice;                 /* si CONDITION_PAYER */
    char texteIndice[MAX_TEXTE];
    int indiceDonne;                /* 1 une fois l'indice remis au joueur */

    /* mission (3.2.2) */
    TypeMission typeMission;
    TypeObjet objetMission;         /* LIVRER : objet remis au joueur ; RETROUVER : objet a rapporter */
    char destinataire[MAX_NOM];     /* LIVRER : identifiant du PNJ a qui apporter l'objet */
    int recompense;                 /* pieces gagnees a la fin de la mission */
    char texteMission[MAX_TEXTE];   /* ligne ecrite dans le journal de quete */
    EtatMission etatMission;

    /* duel (3.5) */
    int peutDueller;
    PnjProfil profil;
    Coup coupFavori;                /* profil BIAISE */
    Enjeu enjeu;
    int bourse;                     /* ENJEU_ARGENT : pieces que ce PNJ peut encore perdre en duel (reponse de
                                       Constantin n. 12 : la bourse de chaque PNJ est limitee) */
    int objetGagne;                 /* ENJEU_OBJET : 1 quand le joueur a deja gagne l'objet (une seule fois) */
    double tempsNeutre;             /* > 0 : vaincu, "neutre" encore ce nombre de secondes (3.5.2) */
    int aEteVaincu;                 /* 1 des que le joueur l'a battu une fois */
    int passageLibere;              /* rival a enjeu PASSAGE vaincu : il ne bloque plus (3.5.5) */
    int joueurDansRayon;            /* rival : le joueur etait dans son rayon au tour precedent (P23) */

    /* carte etudiante confiee a ce PNJ (3.2.1, cas 2) */
    int detientCarte;
    Condition conditionCarte;       /* CONDITION_PAYER ou CONDITION_DUEL */
    int prixCarte;
} Pnj;

/* ---------------------------------------------------------------- chargement (pnj_fichiers.c) */

/*
 * Lit la description des PNJ. Lignes vides et lignes commencant par '#' ignorees ; les espaces de debut de
 * ligne sont ignores. Un PNJ = un bloc :
 *   pnj <identifiant>
 *   nom <texte jusqu'a la fin de la ligne>
 *   type <passant|commercant|informateur|mission|duelliste|rival>
 *   position <nom de section> <x> <y>
 *   phrase <texte>                                     0 a MAX_PHRASES_SANS_CHOIX fois
 *   vend <IDENTIFIANT_OBJET> <prix> <stock>            0 a MAX_ARTICLES fois, commercant seulement
 *   indice <texte>
 *   indice_condition <aucune | payer <prix> | mission | duel>     (defaut : aucune)
 *   mission <livrer|retrouver> <IDENTIFIANT_OBJET> <recompense> [<identifiant du destinataire>]
 *   mission_texte <texte>
 *   duel <aleatoire | biaise <pierre|feuille|ciseaux> | reactif>
 *   enjeu <argent <n> | objet <IDENTIFIANT_OBJET> | passage | temps>
 *   bourse <n>                                         total que ce PNJ peut perdre en duels d'argent
 *                                                      (defaut : la mise, soit une seule victoire payante)
 *   carte <payer <prix> | duel>                        ce PNJ a ramasse la carte etudiante
 *   fin
 * Controles (toute erreur donne NULL et "ligne N : cause" dans erreur) :
 *   identifiant unique ; nom, type et position obligatoires ; la position est une tuile franchissable a
 *   pied d'une section existante, et deux PNJ ne partagent pas une tuile ; une 4e phrase est une erreur ;
 *   "vend" hors commercant est une erreur ; les types duelliste et rival exigent "duel" ; "enjeu" exige
 *   "duel" (sans "enjeu", l'enjeu est ENJEU_TEMPS) ; "mission livrer" exige un destinataire qui existe et
 *   qui n'est pas lui-meme, "mission retrouver" n'en prend pas ; l'objet d'une mission doit etre un objet
 *   de mission (objetInfo()->estMission) ; "indice_condition mission" exige une mission sur ce PNJ ;
 *   "indice_condition duel" et "carte duel" exigent "duel" ; prix, stock, recompense et mise >= 0 ;
 *   "bourse" exige un enjeu d'argent et une valeur au moins egale a la mise.
 * Retourne un tableau alloue (a liberer par pnjLiberer) et ecrit le nombre de PNJ dans *nbPnj. Un texte
 * sans aucun PNJ est valide : tableau non NULL, *nbPnj = 0.
 */
Pnj *pnjLireTexte(const char *texte, const Monde *monde, int *nbPnj,
                  char *erreur, size_t tailleErreur);

/* Lit le fichier `chemin` puis appelle pnjLireTexte. Fichier illisible : NULL et la cause dans erreur. */
Pnj *pnjCharger(const char *chemin, const Monde *monde, int *nbPnj,
                char *erreur, size_t tailleErreur);

/* Libere le tableau. Accepte NULL. */
void pnjLiberer(Pnj *pnjs);

/* ---------------------------------------------------------------- etat (pnj.c) */

/* Indice du PNJ portant cet identifiant, -1 si aucun. */
int pnjIndice(const Pnj *pnjs, int nbPnj, const char *identifiant);

/* Fait vieillir le delai "neutre" de chaque PNJ (plancher 0). dt <= 0 ne fait rien. */
void pnjMettreAJour(Pnj *pnjs, int nbPnj, double dt);

/* 1 si le PNJ est neutre (tempsNeutre > 0) : on ne peut pas le defier et il ne defie pas (3.5.2). */
int pnjEstNeutre(const Pnj *p);

/* 1 si le PNJ bloque sa tuile : toujours, sauf un rival dont le passage est libere. */
int pnjBloque(const Pnj *p);

/*
 * Remplit `obstacles` avec les tuiles des PNJ de cette section qui bloquent (pnjBloque), dans l'ordre du
 * tableau, au plus tailleMax. Retourne le nombre de tuiles ecrites.
 */
int pnjObstacles(const Pnj *pnjs, int nbPnj, int section, PositionTuile *obstacles, int tailleMax);

/*
 * Le joueur vient de battre ce PNJ en duel : tempsNeutre = DUREE_NEUTRE_PNJ_S, aEteVaincu = 1, et selon son
 * enjeu : ENJEU_PASSAGE -> passageLibere = 1 ; ENJEU_ARGENT -> la bourse diminue de la mise (plancher 0) ;
 * ENJEU_OBJET -> objetGagne = 1.
 */
void pnjMarquerVaincu(Pnj *p);

/*
 * 1 si ce PNJ a encore quelque chose a mettre en jeu (reponse de Constantin n. 12, pour que l'argent du
 * niveau soit borne, 3.4.4) : ENJEU_ARGENT -> bourse >= mise ; ENJEU_OBJET -> objet pas encore gagne ;
 * ENJEU_PASSAGE -> passage pas encore libere ; ENJEU_TEMPS -> toujours. 0 pour un PNJ qui ne peut pas
 * dueller. Un PNJ qui n'a plus rien a mettre en jeu n'est plus defie et ne defie plus.
 */
int pnjPeutMiser(const Pnj *p);

/*
 * Defi impose (3.5.2), a appeler une fois par tour d'exploration avec la position du joueur.
 * Pour chaque PNJ_RIVAL de la meme section qui n'est pas neutre et qui peut encore miser (pnjPeutMiser) :
 * le joueur est "dans le rayon" si la distance entre lui et le centre de la tuile du rival est
 * < RAYON_VISION_RIVAL. Le rival defie a l'instant ou le joueur ENTRE dans le rayon (il n'y etait pas au
 * tour precedent) : apres une fuite ou une defaite, il ne redefie donc que si le joueur est ressorti puis
 * rentre (P23). joueurDansRayon est mis a jour pour tous les rivaux a chaque appel (0 pour ceux d'une
 * autre section).
 * Retourne l'indice du premier rival qui defie ce tour, -1 si aucun.
 */
int pnjRivalQuiDefie(Pnj *pnjs, int nbPnj, int sectionJoueur, double xJoueur, double yJoueur);

#endif
