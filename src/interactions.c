#include "interactions.h"

#include <limits.h>
#include <math.h>
#include <stdio.h>

#include "constantes.h"
#include "reglages.h"
#include "utilitaires.h"

/* Libelles, dans l'ordre de l'enumeration Verbe. */
static const char *const TEXTES_VERBES[] = { "", "Fouiller", "Ramasser", "Louer", "Entrer", "Parler" };

#define NB_VERBES ((int)(sizeof TEXTES_VERBES / sizeof TEXTES_VERBES[0]))

/* Erreur d'arrondi admise sur une duree, en secondes : negligeable devant un tour (1/60 s). */
#define TOLERANCE_DUREE_S 1e-9

/* ---------------------------------------------------------------- recherche de la cible */

/* Ecart entre une coordonnee et l'intervalle [debut, debut + 1] d'une tuile (0 a l'interieur). */
static double interactionsEcartIntervalle(double valeur, int debut) {
    double bas = (double)debut;
    double haut = bas + 1.0;

    if (valeur < bas) {
        return bas - valeur;
    }
    if (valeur > haut) {
        return valeur - haut;
    }
    return 0.0;
}

/* Distance du centre du joueur au point le plus proche du carre de la tuile (3.4.1). */
static double interactionsDistanceTuile(const Joueur *j, int tx, int ty) {
    double dx = interactionsEcartIntervalle(j->x, tx);
    double dy = interactionsEcartIntervalle(j->y, ty);

    return sqrt(dx * dx + dy * dy);
}

/* 1 si le centre du joueur est dans cette tuile (meme convention que la tuile sous le joueur). */
static int interactionsSurTuile(const Joueur *j, int tx, int ty) {
    return floor(j->x) == (double)tx && floor(j->y) == (double)ty;
}

/*
 * Produit scalaire entre le vecteur norme (joueur -> centre de la tuile) et la direction du regard (P25).
 * Si le joueur est exactement au centre de la tuile, le vecteur est nul : la tuile l'entoure, elle est
 * regardee au mieux (1). Une direction hors limites ne regarde rien (0).
 */
static double interactionsProduitRegard(const Joueur *j, int tx, int ty) {
    double vx = (double)tx + 0.5 - j->x;
    double vy = (double)ty + 0.5 - j->y;
    double norme = sqrt(vx * vx + vy * vy);

    if (norme == 0.0) {
        return 1.0;
    }
    switch (j->regard) {
    case DIR_HAUT:
        return -vy / norme;
    case DIR_BAS:
        return vy / norme;
    case DIR_GAUCHE:
        return -vx / norme;
    case DIR_DROITE:
        return vx / norme;
    default:
        return 0.0;
    }
}

/* Verbe d'un element s'il est un candidat (3.4.1), VERBE_AUCUN sinon. */
static Verbe interactionsVerbeElement(const Element *element) {
    switch (element->type) {
    case ELEM_FOUILLE:
        return element->actif ? VERBE_FOUILLER : VERBE_AUCUN;
    case ELEM_OBJET_AU_SOL:
        return element->actif ? VERBE_RAMASSER : VERBE_AUCUN;
    case ELEM_PORTE:
        return VERBE_ENTRER;
    case ELEM_STATION_VELO:
        return VERBE_LOUER;
    default:
        return VERBE_AUCUN;
    }
}

/* Meilleur candidat retenu jusqu'ici, avec son produit scalaire pour departager les egalites. */
typedef struct {
    Cible cible;
    double produit;
} Choix;

/*
 * Propose la tuile (tx, ty) comme cible. Elle n'est retenue que si elle est a portee, regardee, et meilleure
 * que le choix courant : plus proche, ou aussi proche et mieux dans l'axe du regard. A egalite parfaite, le
 * premier propose reste : les elements sont proposes avant les PNJ, par indice croissant.
 */
static void interactionsProposerCandidat(Choix *choix, const Joueur *j, Cible candidat, int tx, int ty,
                                         double portee) {
    double distance = interactionsDistanceTuile(j, tx, ty);
    double produit = interactionsProduitRegard(j, tx, ty);

    if (!(distance < portee)) {
        return;
    }
    if (!interactionsSurTuile(j, tx, ty) && !(produit >= COSINUS_REGARD)) {
        return;
    }
    if (choix->cible.type != CIBLE_AUCUNE) {
        if (distance > choix->cible.distance) {
            return;
        }
        if (distance == choix->cible.distance && !(produit > choix->produit)) {
            return;
        }
    }
    candidat.x = (double)tx + 0.5;
    candidat.y = (double)ty + 0.5;
    candidat.distance = distance;
    choix->cible = candidat;
    choix->produit = produit;
}

/* Cible a proposer : seuls le type, l'indice et le verbe sont connus avant la mesure. */
static Cible interactionsNouveauCandidat(TypeCible type, int indice, Verbe verbe) {
    Cible candidat;

    candidat.type = type;
    candidat.indice = indice;
    candidat.verbe = verbe;
    candidat.x = 0.0;
    candidat.y = 0.0;
    candidat.distance = 0.0;
    return candidat;
}

static void interactionsProposerElements(Choix *choix, const Joueur *j, const Section *section) {
    int i;

    if (section == NULL || section->elements == NULL) {
        return;
    }
    for (i = 0; i < section->nbElements; i++) {
        const Element *element = &section->elements[i];
        Verbe verbe = interactionsVerbeElement(element);

        if (verbe != VERBE_AUCUN) {
            interactionsProposerCandidat(choix, j, interactionsNouveauCandidat(CIBLE_ELEMENT, i, verbe),
                                         element->x, element->y, PORTEE_INTERACTION);
        }
    }
}

/* 3.5.2 : un duelliste se defie a moins de 1,5 tuile, les autres PNJ se parlent a moins de 1 tuile. */
static void interactionsProposerPnjs(Choix *choix, const Joueur *j, const Pnj *pnjs, int nbPnj) {
    int i;

    if (pnjs == NULL) {
        return;
    }
    for (i = 0; i < nbPnj; i++) {
        const Pnj *p = &pnjs[i];
        double portee = p->peutDueller ? PORTEE_DEFI : PORTEE_INTERACTION;

        if (p->section == j->section) {
            interactionsProposerCandidat(choix, j, interactionsNouveauCandidat(CIBLE_PNJ, i, VERBE_PARLER),
                                         p->x, p->y, portee);
        }
    }
}

Cible interactionsChercherCible(const Joueur *j, const Section *section, const Pnj *pnjs, int nbPnj) {
    Choix choix;

    choix.cible = interactionsNouveauCandidat(CIBLE_AUCUNE, -1, VERBE_AUCUN);
    choix.produit = 0.0;
    if (j == NULL) {
        return choix.cible;
    }
    interactionsProposerElements(&choix, j, section);
    interactionsProposerPnjs(&choix, j, pnjs, nbPnj);
    return choix.cible;
}

const char *interactionsTexteVerbe(Verbe verbe) {
    if ((int)verbe < 0 || (int)verbe >= NB_VERBES) {
        return "";
    }
    return TEXTES_VERBES[verbe];
}

void interactionsTexteInvite(const Cible *cible, const EtatEntrees *e, char *tampon, size_t taille) {
    char texte[MAX_TEXTE];

    if (tampon == NULL || taille == 0) {
        return;
    }
    tampon[0] = '\0';
    if (cible == NULL || e == NULL || cible->type == CIBLE_AUCUNE) {
        return;
    }
    /* 3.6.1 : la touche affichee est celle du dernier peripherique utilise */
    snprintf(texte, sizeof texte, "%s : %s", entreesNomAide(e, ACT_INTERAGIR),
             interactionsTexteVerbe(cible->verbe));
    copierTexte(tampon, taille, texte);
}

/* ---------------------------------------------------------------- fouille et ramassage */

void fouilleInitialiser(Fouille *f) {
    if (f == NULL) {
        return;
    }
    f->enCours = 0;
    f->section = -1;
    f->element = -1;
    f->restant = 0.0;
}

void fouilleCommencer(Fouille *f, int section, int element) {
    if (f == NULL) {
        return;
    }
    f->enCours = 1;
    f->section = section;
    f->element = element;
    f->restant = DUREE_FOUILLE_S;
}

/*
 * P24 : la fouille ne s'annule pas, elle va toujours a son terme. PAS_DE_TEMPS (1/60) n'est pas exact
 * en binaire : apres 120 tours, restant vaut encore environ 1e-15 au lieu de 0. La fin est donc
 * acceptee sous une tolerance tres inferieure a un tour, pour tomber au 120e tour et non au 121e.
 */
int fouilleMettreAJour(Fouille *f, double dt) {
    if (f == NULL || !f->enCours || !(dt > 0.0)) {
        return 0;
    }
    f->restant -= dt;
    if (f->restant > TOLERANCE_DUREE_S) {
        return 0;
    }
    f->restant = 0.0;
    f->enCours = 0;
    return 1;
}

static Recolte interactionsRecolteVide(void) {
    Recolte recolte;

    recolte.code = RECOLTE_RIEN;
    recolte.pieces = 0;
    recolte.objet = OBJET_AUCUN;
    recolte.quantite = 0;
    return recolte;
}

/* Somme de deux nombres positifs, plafonnee a INT_MAX au lieu de deborder. */
static int interactionsSommeBornee(int a, int b) {
    return (a > INT_MAX - b) ? INT_MAX : a + b;
}

/*
 * 3.4.1 et 3.4.2. Un objet invalide (type ou quantite) ne peut pas etre donne : il compte comme un
 * element sans objet.
 */
Recolte interactionsRecolter(Element *element, Inventaire *inv) {
    Recolte recolte = interactionsRecolteVide();
    ResultatAjout ajout = AJOUT_INVALIDE;

    if (element == NULL || inv == NULL || !element->actif) {
        return recolte;
    }
    if (element->type != ELEM_FOUILLE && element->type != ELEM_OBJET_AU_SOL) {
        return recolte;
    }
    if (element->pieces > 0) {
        inventaireAjouterArgent(inv, element->pieces);
        recolte.pieces = element->pieces;
    }
    element->pieces = 0;
    /* P16 : des pieces posees au sol sont de l'argent ; elles s'annoncent comme des pieces, avec leur nombre */
    if (element->objet == PIECE_OBJET && element->quantite > 0) {
        inventaireAjouterArgent(inv, element->quantite);
        recolte.pieces = interactionsSommeBornee(recolte.pieces, element->quantite);
        element->objet = OBJET_AUCUN;
        element->quantite = 0;
    }
    if (element->objet != OBJET_AUCUN) {
        ajout = inventaireAjouter(inv, element->objet, element->quantite);
    }
    if (ajout == AJOUT_INVENTAIRE_PLEIN) {
        /* 3.4.2 : "l'objet n'est pas ramasse", l'element le garde */
        recolte.code = RECOLTE_INVENTAIRE_PLEIN;
        return recolte;
    }
    if (ajout == AJOUT_OK) {
        recolte.objet = element->objet;
        recolte.quantite = element->quantite;
    }
    element->actif = 0;
    recolte.code = (recolte.pieces > 0 || recolte.objet != OBJET_AUCUN) ? RECOLTE_OK : RECOLTE_RIEN;
    return recolte;
}

/* Accord du mot : singulier pour 1 seulement (contrat de interactionsTexteRecolte). */
static const char *interactionsAccordPieces(int pieces) {
    return pieces == 1 ? "pièce" : "pièces";
}

void interactionsTexteRecolte(const Recolte *recolte, char *tampon, size_t taille) {
    char texte[MAX_TEXTE];
    int pieces;

    if (tampon == NULL || taille == 0) {
        return;
    }
    tampon[0] = '\0';
    if (recolte == NULL) {
        return;
    }
    pieces = recolte->pieces;
    if (recolte->code == RECOLTE_INVENTAIRE_PLEIN && pieces > 0) {
        snprintf(texte, sizeof texte, "Vous trouvez %d %s. Inventaire plein.", pieces,
                 interactionsAccordPieces(pieces));
    } else if (recolte->code == RECOLTE_INVENTAIRE_PLEIN) {
        snprintf(texte, sizeof texte, "Inventaire plein.");
    } else if (recolte->code != RECOLTE_OK || (pieces <= 0 && recolte->objet == OBJET_AUCUN)) {
        snprintf(texte, sizeof texte, "Il n'y a rien.");
    } else if (pieces > 0 && recolte->objet != OBJET_AUCUN) {
        snprintf(texte, sizeof texte, "Vous trouvez %d %s et : %s.", pieces, interactionsAccordPieces(pieces),
                 objetNom(recolte->objet));
    } else if (pieces > 0) {
        snprintf(texte, sizeof texte, "Vous trouvez %d %s.", pieces, interactionsAccordPieces(pieces));
    } else {
        snprintf(texte, sizeof texte, "Vous trouvez : %s.", objetNom(recolte->objet));
    }
    copierTexte(tampon, taille, texte);
}
