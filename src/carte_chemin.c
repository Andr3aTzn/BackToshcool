#include "carte.h"

#include <limits.h>
#include <stdlib.h>

#include "carte_interne.h"

/*
 * Route la plus courte (3.4.3, "Raccourci (plan)") : parcours en largeur sur toutes les tuiles du monde.
 * Chaque tuile recoit un numero unique : les tuiles de la section 0 ligne par ligne, puis celles de la
 * section 1, etc. Chaque pas (tuile voisine, bord de section, porte) compte pour une tuile.
 */

/* Marque d'une tuile que le parcours n'a pas encore atteinte. */
#define NON_ATTEINTE (-1)

/* Deplacement d'une tuile dans chaque Direction (DIR_BAS, DIR_HAUT, DIR_GAUCHE, DIR_DROITE ; y vers le bas). */
static const int DECALAGE_X[NB_DIRECTIONS] = { 0, 0, -1, 1 };
static const int DECALAGE_Y[NB_DIRECTIONS] = { 1, -1, 0, 0 };

typedef struct {
    const Monde *monde;
    ModeDeplacement mode;
    int *debut;       /* debut[s] = numero de la tuile (0, 0) de la section s ; debut[nbSections] = total */
    int *precedent;   /* tuile d'ou l'on vient, NON_ATTEINTE sinon ; le depart est son propre precedent */
    int *file;        /* tuiles atteintes, dans l'ordre du parcours */
    int nbEnFile;
} Parcours;

static void carteParcoursLiberer(Parcours *parcours) {
    free(parcours->debut);
    free(parcours->precedent);
    free(parcours->file);
}

/* Numerote les tuiles et alloue les tableaux. 0 si le monde est trop grand ou si l'allocation echoue. */
static int carteParcoursPreparer(Parcours *parcours, const Monde *monde, ModeDeplacement mode) {
    long long total = 0;
    int s;
    int i;

    parcours->monde = monde;
    parcours->mode = mode;
    parcours->nbEnFile = 0;
    parcours->precedent = NULL;
    parcours->file = NULL;
    parcours->debut = malloc(((size_t)monde->nbSections + 1) * sizeof *parcours->debut);
    if (parcours->debut == NULL) {
        return 0;
    }
    for (s = 0; s < monde->nbSections; s++) {
        parcours->debut[s] = (int)total;
        total += (long long)monde->sections[s].largeur * monde->sections[s].hauteur;
        if (total > INT_MAX) {
            carteParcoursLiberer(parcours);
            return 0;
        }
    }
    parcours->debut[monde->nbSections] = (int)total;
    parcours->precedent = calloc((size_t)total, sizeof *parcours->precedent);
    parcours->file = calloc((size_t)total, sizeof *parcours->file);
    if (parcours->precedent == NULL || parcours->file == NULL) {
        carteParcoursLiberer(parcours);
        return 0;
    }
    for (i = 0; i < (int)total; i++) {
        parcours->precedent[i] = NON_ATTEINTE;
    }
    return 1;
}

static int carteNumeroTuile(const Parcours *parcours, PositionTuile position) {
    return parcours->debut[position.section] + position.y * parcours->monde->sections[position.section].largeur
           + position.x;
}

static PositionTuile cartePositionDuNumero(const Parcours *parcours, int numero) {
    PositionTuile position;
    int largeur;
    int s = 0;

    while (numero >= parcours->debut[s + 1]) {
        s++;
    }
    largeur = parcours->monde->sections[s].largeur;
    position.section = s;
    position.x = (numero - parcours->debut[s]) % largeur;
    position.y = (numero - parcours->debut[s]) / largeur;
    return position;
}

/* Met cible dans la file si elle est franchissable dans ce mode et pas encore atteinte. */
static void carteParcoursAtteindre(Parcours *parcours, int depuis, PositionTuile cible) {
    int numero;

    if (!sectionTuileFranchissable(mondeSection(parcours->monde, cible.section), cible.x, cible.y,
                                   parcours->mode)) {
        return;
    }
    numero = carteNumeroTuile(parcours, cible);
    if (parcours->precedent[numero] != NON_ATTEINTE) {
        return;
    }
    parcours->precedent[numero] = depuis;
    parcours->file[parcours->nbEnFile] = numero;
    parcours->nbEnFile++;
}

/* Une porte (decor PORTE) en (x, y) mene a sa tuile d'arrivee : 1 et remplit arrivee si elle est decrite. */
static int carteArriveePorte(const Monde *monde, const Section *section, int x, int y, PositionTuile *arrivee) {
    const Element *porte;
    int indice;
    int destination;

    if (sectionDecor(section, x, y) != DECOR_PORTE) {
        return 0;
    }
    indice = sectionIndiceElement(section, x, y);
    if (indice < 0 || section->elements[indice].type != ELEM_PORTE) {
        return 0;
    }
    porte = &section->elements[indice];
    destination = mondeIndiceSection(monde, porte->sectionDestination);
    if (destination < 0) {
        return 0;
    }
    arrivee->section = destination;
    arrivee->x = carteTuileDuPoint(porte->xArrivee);
    arrivee->y = carteTuileDuPoint(porte->yArrivee);
    return 1;
}

/* Atteint tout ce qui est accessible en un pas depuis la tuile numero. */
static void carteParcoursVoisins(Parcours *parcours, int numero) {
    PositionTuile ici = cartePositionDuNumero(parcours, numero);
    const Section *section = &parcours->monde->sections[ici.section];
    PositionTuile cible;
    PositionTuile ailleurs;
    int d;

    for (d = 0; d < NB_DIRECTIONS; d++) {
        cible.section = ici.section;
        cible.x = ici.x + DECALAGE_X[d];
        cible.y = ici.y + DECALAGE_Y[d];
        if (!sectionDansLimites(section, cible.x, cible.y)) {
            /* 3.3 : sortir par un bord mene a la section adjacente */
            if (mondeTransition(parcours->monde, ici.section, ici.x, ici.y, (Direction)d, &ailleurs)) {
                carteParcoursAtteindre(parcours, numero, ailleurs);
            }
        } else if (parcours->mode == MODE_PIED
                   && carteArriveePorte(parcours->monde, section, cible.x, cible.y, &ailleurs)) {
            /* 3.3 : les batiments sont accessibles via leurs portes ; 3.2.2 : pas a velo */
            carteParcoursAtteindre(parcours, numero, ailleurs);
        } else {
            carteParcoursAtteindre(parcours, numero, cible);
        }
    }
}

/* Longueur du chemin qui finit en arrivee ; ecrit ses tailleMax premieres tuiles dans chemin. */
static int carteParcoursReconstruire(const Parcours *parcours, int arrivee, PositionTuile *chemin, int tailleMax) {
    int longueur = 1;
    int numero;
    int rang;

    for (numero = arrivee; parcours->precedent[numero] != numero; numero = parcours->precedent[numero]) {
        longueur++;
    }
    numero = arrivee;
    for (rang = longueur - 1; rang >= 0; rang--) {
        if (rang < tailleMax) {
            chemin[rang] = cartePositionDuNumero(parcours, numero);
        }
        numero = parcours->precedent[numero];
    }
    return longueur;
}

int mondeChercherChemin(const Monde *monde, PositionTuile depart, PositionTuile arrivee, ModeDeplacement mode, PositionTuile *chemin, int tailleMax) {
    Parcours parcours;
    int numeroDepart;
    int numeroArrivee;
    int tete = 0;
    int longueur = 0;

    if (!sectionTuileFranchissable(mondeSection(monde, depart.section), depart.x, depart.y, mode)
        || !sectionTuileFranchissable(mondeSection(monde, arrivee.section), arrivee.x, arrivee.y, mode)
        || !carteParcoursPreparer(&parcours, monde, mode)) {
        return 0;
    }
    if (chemin == NULL || tailleMax < 0) {
        tailleMax = 0;
    }
    numeroDepart = carteNumeroTuile(&parcours, depart);
    numeroArrivee = carteNumeroTuile(&parcours, arrivee);
    parcours.precedent[numeroDepart] = numeroDepart;
    parcours.file[0] = numeroDepart;
    parcours.nbEnFile = 1;
    while (tete < parcours.nbEnFile && parcours.precedent[numeroArrivee] == NON_ATTEINTE) {
        carteParcoursVoisins(&parcours, parcours.file[tete]);
        tete++;
    }
    if (parcours.precedent[numeroArrivee] != NON_ATTEINTE) {
        longueur = carteParcoursReconstruire(&parcours, numeroArrivee, chemin, tailleMax);
    }
    carteParcoursLiberer(&parcours);
    return longueur;
}
