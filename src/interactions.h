#ifndef INTERACTIONS_H
#define INTERACTIONS_H

#include <stddef.h>

#include "carte.h"
#include "entrees.h"
#include "inventaire.h"
#include "joueur.h"
#include "pnj.h"

/*
 * Module interactions (3.4.1) : la touche d'interaction unique. Il trouve l'element que le joueur vise,
 * donne le texte de la bulle d'invite, et applique la fouille et le ramassage.
 * Il ne lit que les champs des structures Joueur et Pnj : il n'appelle ni joueur.c ni pnj.c.
 */

typedef enum { CIBLE_AUCUNE, CIBLE_ELEMENT, CIBLE_PNJ } TypeCible;

typedef enum {
    VERBE_AUCUN,
    VERBE_FOUILLER,     /* "Fouiller"  : poubelle, banc, buisson pas encore fouille */
    VERBE_RAMASSER,     /* "Ramasser"  : objet au sol */
    VERBE_LOUER,        /* "Louer"     : station Velo'v */
    VERBE_ENTRER,       /* "Entrer"    : porte */
    VERBE_PARLER        /* "Parler"    : PNJ */
} Verbe;

typedef struct {
    TypeCible type;
    int indice;        /* element : indice dans section->elements ; PNJ : indice dans le tableau des PNJ */
    Verbe verbe;
    double x, y;       /* centre de la tuile visee, en tuiles : la bulle s'affiche au-dessus */
    double distance;   /* distance du joueur a la tuile visee */
} Cible;

/*
 * Cherche ce que le joueur vise (3.4.1 : "a moins de 1 tuile d'un element interactif et le regarde").
 * Candidats de la section du joueur :
 *   - elements ELEM_FOUILLE actifs, ELEM_OBJET_AU_SOL actifs, ELEM_PORTE, ELEM_STATION_VELO ;
 *   - PNJ de cette section.
 * Distance : du centre du joueur au point le plus proche du carre de la tuile visee (0 si le joueur est
 *   sur la tuile). Le candidat est a portee si distance < PORTEE_INTERACTION (1 tuile) ; pour un PNJ qui
 *   peut dueller, si distance < PORTEE_DEFI (1,5 tuile, 3.5.2).
 * Regard : le candidat est regarde si le joueur est sur sa tuile, ou si le vecteur (centre du joueur ->
 *   centre de la tuile), une fois norme, a un produit scalaire >= COSINUS_REGARD avec la direction du
 *   regard (DIR_HAUT = (0, -1), DIR_BAS = (0, 1), DIR_GAUCHE = (-1, 0), DIR_DROITE = (1, 0)) (P25).
 * Parmi les candidats a portee et regardes, le plus proche est choisi ; a distance egale, celui dont le
 *   produit scalaire est le plus grand ; puis un element avant un PNJ ; puis le plus petit indice.
 * Aucun candidat : type CIBLE_AUCUNE, verbe VERBE_AUCUN, indice -1.
 * pnjs peut etre NULL si nbPnj vaut 0.
 */
Cible interactionsChercherCible(const Joueur *j, const Section *section, const Pnj *pnjs, int nbPnj);

/* Libelle d'un verbe : "Fouiller", "Ramasser", "Louer", "Entrer", "Parler" ("" pour VERBE_AUCUN). */
const char *interactionsTexteVerbe(Verbe verbe);

/*
 * Texte de la bulle d'invite : "<touche> : <verbe>", la touche etant celle du dernier peripherique utilise
 * (entreesNomAide(e, ACT_INTERAGIR)) : "E : Fouiller" au clavier, "A : Fouiller" a la manette (3.6.1).
 * Tampon vide si la cible est CIBLE_AUCUNE.
 */
void interactionsTexteInvite(const Cible *cible, const EtatEntrees *e, char *tampon, size_t taille);

/* ---------------------------------------------------------------- fouille et ramassage */

/* La fouille dure DUREE_FOUILLE_S (2 s) pendant lesquelles le joueur reste immobile (P24). */
typedef struct {
    int enCours;
    int section;       /* section de l'element fouille */
    int element;       /* indice de l'element */
    double restant;    /* secondes restantes */
} Fouille;

/* Aucune fouille en cours. */
void fouilleInitialiser(Fouille *f);

/* Commence la fouille de cet element : enCours = 1, restant = DUREE_FOUILLE_S. */
void fouilleCommencer(Fouille *f, int section, int element);

/*
 * Un tour de boucle. Retourne 1 le tour ou la fouille se termine (enCours repasse alors a 0), 0 sinon.
 * Ne fait rien si aucune fouille n'est en cours ou si dt <= 0.
 */
int fouilleMettreAJour(Fouille *f, double dt);

typedef enum {
    RECOLTE_RIEN,               /* l'element etait vide : il est marque "vide" (actif = 0) */
    RECOLTE_OK,                 /* tout a ete pris : actif = 0 */
    RECOLTE_INVENTAIRE_PLEIN    /* les pieces sont prises mais l'objet ne tient pas : il reste dans
                                   l'element, qui reste actif (3.4.2 : "l'objet n'est pas ramasse") */
} CodeRecolte;

typedef struct {
    CodeRecolte code;
    int pieces;         /* pieces gagnees */
    TypeObjet objet;    /* objet obtenu, OBJET_AUCUN sinon */
    int quantite;
} Recolte;

/*
 * Donne au joueur le contenu d'un element ELEM_FOUILLE (a la fin de la fouille) ou ELEM_OBJET_AU_SOL
 * (ramassage instantane) :
 *   - les pieces de l'element s'ajoutent a l'argent et l'element n'en a plus ; un objet PIECE_OBJET (des
 *     pieces posees au sol, P16) compte de meme : il s'ajoute a l'argent et a Recolte.pieces, pas a
 *     Recolte.objet ;
 *   - l'objet, s'il y en a un, est ajoute par inventaireAjouter (la CARTE passe donc par la, 3.2.1) ;
 *     s'il ne tient pas : RECOLTE_INVENTAIRE_PLEIN, l'objet reste dans l'element ;
 *   - sinon l'element est desactive (actif = 0) : RECOLTE_OK s'il contenait quelque chose, RECOLTE_RIEN
 *     s'il etait vide.
 * Un element deja inactif, ou d'un autre type : RECOLTE_RIEN, rien ne change.
 */
Recolte interactionsRecolter(Element *element, Inventaire *inv);

/*
 * Message a afficher apres une recolte : "Vous trouvez 2 pièces.", "Vous trouvez : Ticket.",
 * "Vous trouvez 2 pièces et : Ticket.", "Il n'y a rien.", "Inventaire plein." (precede des pieces
 * trouvees s'il y en a : "Vous trouvez 2 pièces. Inventaire plein."). "1 pièce" au singulier.
 */
void interactionsTexteRecolte(const Recolte *recolte, char *tampon, size_t taille);

#endif
