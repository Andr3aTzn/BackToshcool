#ifndef INVENTAIRE_H
#define INVENTAIRE_H

#include "objets.h"
#include "reglages.h"

/*
 * Module inventaire (3.4.2, 3.2.1, annexe 5.1).
 * Les deux structures ci-dessous sont celles de l'annexe 5.1, champ pour champ.
 */

typedef struct {
    TypeObjet type;      /* PIECE_OBJET, TICKET, INDICE, CARTE... */
    int quantite;
    int verrouille;      /* 1 pour la carte etudiante */
} Case;

typedef struct {
    Case cases[NB_CASES];      /* NB_CASES vaut 12 : grille 4 x 3 */
    Case rapide[NB_RAPIDES];   /* NB_RAPIDES vaut 5 : barre d'acces rapide */
    int argent;
    int aCarteEtudiante;
} Inventaire;

typedef enum { ZONE_CASES, ZONE_RAPIDE } ZoneInventaire;

typedef enum {
    AJOUT_OK,
    AJOUT_INVENTAIRE_PLEIN,    /* rien n'a ete ajoute : "l'objet n'est pas ramasse" (3.4.2) */
    AJOUT_INVALIDE             /* type OBJET_AUCUN ou hors limites, ou quantite <= 0 */
} ResultatAjout;

/* Vide tout : cases vides (OBJET_AUCUN, quantite 0, non verrouillees), argent 0, pas de carte. */
void inventaireInitialiser(Inventaire *inv);

/*
 * Ajoute `quantite` objets du type donne. Tout ou rien : si tout ne tient pas, rien n'est ajoute.
 * Un type invalide ou une quantite <= 0 donne AJOUT_INVALIDE, quel que soit le type.
 *  - PIECE_OBJET : s'ajoute a l'argent, ne prend aucune case (P16). AJOUT_OK des que quantite > 0.
 *  - CARTE : met aCarteEtudiante a 1, ne prend aucune des 12 cases (P15). AJOUT_OK des que quantite > 0.
 *  - une case verrouillee ne recoit jamais rien (P15).
 *  - autres types : complete d'abord les piles existantes du meme type (barre rapide puis grille) jusqu'a
 *    LIMITE_PILE, puis ouvre de nouvelles piles dans les cases vides. Un objet utilisable
 *    (objetInfo()->estUtilisable) ouvre ses nouvelles piles dans la barre rapide d'abord, puis dans la
 *    grille ; un objet non utilisable n'ouvre de pile que dans la grille.
 */
ResultatAjout inventaireAjouter(Inventaire *inv, TypeObjet type, int quantite);

/* 1 si inventaireAjouter reussirait avec les memes arguments, 0 sinon. Ne modifie rien. */
int inventairePeutAjouter(const Inventaire *inv, TypeObjet type, int quantite);

/* Nombre total d'objets de ce type (grille + barre rapide). CARTE : 0 ou 1. PIECE_OBJET : l'argent. */
int inventaireCompter(const Inventaire *inv, TypeObjet type);

/*
 * Retire `quantite` objets du type donne (barre rapide d'abord, puis grille). Tout ou rien.
 * Retourne 1 si retire, 0 sinon. Une case videe redevient OBJET_AUCUN / 0 / non verrouillee.
 * Refuse CARTE (protection 3.2.1), PIECE_OBJET, toute case verrouillee, et quantite <= 0.
 */
int inventaireRetirer(Inventaire *inv, TypeObjet type, int quantite);

/* Adresse d'une case, ou NULL si la zone ou l'indice est hors limites. */
Case *inventaireCase(Inventaire *inv, ZoneInventaire zone, int indice);

/*
 * Jette tout le contenu d'une case pour la liberer (3.4.2). Retourne 1 si jete, 0 sinon.
 * Refuse une case vide, une case verrouillee et le type CARTE.
 */
int inventaireJeter(Inventaire *inv, ZoneInventaire zone, int indice);

/*
 * Vend UN objet de la case : retire 1 a la pile, ajoute le prix de revente a l'argent et retourne ce prix.
 * Retourne 0 et ne change rien si la case est vide ou verrouillee, si l'objet est un objet de mission
 * (3.4.2), si c'est la CARTE (3.2.1), ou si son prix de revente vaut 0.
 */
int inventaireVendre(Inventaire *inv, ZoneInventaire zone, int indice);

/* Ajoute (ou retire si montant < 0) de l'argent. L'argent ne descend jamais sous 0 (3.5.5). */
void inventaireAjouterArgent(Inventaire *inv, int montant);

/*
 * Paie `prix` pieces. Retourne 1 et retire l'argent si le joueur en a assez ; retourne 0 sans rien changer
 * sinon, ou si prix < 0.
 */
int inventairePayer(Inventaire *inv, int prix);

/* 1 si aucune case (grille et barre rapide) ne contient d'objet. L'argent et la carte ne comptent pas. */
int inventaireEstVide(const Inventaire *inv);

/*
 * Defaite d'un duel a enjeu "objet" (3.5.5) : retire UN objet non essentiel et retourne son type, ou
 * OBJET_AUCUN s'il n'y a rien a perdre. Sont essentiels, donc jamais perdus : la CARTE, les objets de
 * mission et les cases verrouillees. L'objet perdu est pris dans la premiere case eligible, la grille
 * d'abord (indice croissant), puis la barre rapide.
 */
TypeObjet inventairePerdreObjetNonEssentiel(Inventaire *inv);

#endif
