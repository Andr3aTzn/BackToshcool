#include "quete.h"

#include <string.h>

#include "utilitaires.h"

/* Objectifs du journal (3.1.6, 3.2), dans l'ordre des numeros de journalObjectif. */
static const char *const TEXTES_OBJECTIFS[NB_OBJECTIFS] = {
    "Retrouver la carte étudiante",
    "Louer un Vélo'v",
    "Rejoindre l'ECE"
};

#define OBJECTIF_CARTE 0
#define OBJECTIF_VELO 1

void journalInitialiser(Journal *j) {
    if (j == NULL) {
        return;
    }
    /* aucun indice, aucune mission, planActif = 0 ; seule la section revelee a une valeur non nulle */
    memset(j, 0, sizeof *j);
    j->sectionCarteRevelee = -1;
}

/* Le compteur peut avoir ete abime par l'appelant : on ne lit jamais au-dela du tableau. */
static int journalNbIndices(const Journal *j) {
    return bornerEntier(j->nbIndices, 0, MAX_INDICES);
}

static int journalNbMissions(const Journal *j) {
    return bornerEntier(j->nbMissions, 0, MAX_MISSIONS);
}

int journalAjouterIndice(Journal *j, const char *texte) {
    char copie[MAX_TEXTE];
    int nb;
    int i;

    if (j == NULL || texte == NULL || texte[0] == '\0') {
        return 0;
    }
    /* on compare le texte tel qu'il sera range (tronque a MAX_TEXTE), pour qu'un doublon long soit vu */
    copierTexte(copie, sizeof copie, texte);
    nb = journalNbIndices(j);
    for (i = 0; i < nb; i++) {
        if (strcmp(j->indices[i], copie) == 0) {
            return 0;
        }
    }
    if (nb >= MAX_INDICES) {
        return 0;
    }
    copierTexte(j->indices[nb], sizeof j->indices[nb], copie);
    j->nbIndices = nb + 1;
    return 1;
}

/* Indice dans le journal de la mission donnee par ce PNJ, -1 si aucune. */
static int journalChercherMission(const Journal *j, int pnj) {
    int nb = journalNbMissions(j);
    int i;

    for (i = 0; i < nb; i++) {
        if (j->missions[i].pnj == pnj) {
            return i;
        }
    }
    return -1;
}

int journalAjouterMission(Journal *j, int pnj, const char *texte) {
    MissionJournal *m;
    int nb;

    if (j == NULL || texte == NULL || texte[0] == '\0') {
        return 0;
    }
    if (journalChercherMission(j, pnj) >= 0) {
        return 0;
    }
    nb = journalNbMissions(j);
    if (nb >= MAX_MISSIONS) {
        return 0;
    }
    m = &j->missions[nb];
    copierTexte(m->texte, sizeof m->texte, texte);
    m->pnj = pnj;
    m->terminee = 0;
    j->nbMissions = nb + 1;
    return 1;
}

int journalTerminerMission(Journal *j, int pnj) {
    int i;

    if (j == NULL) {
        return 0;
    }
    i = journalChercherMission(j, pnj);
    if (i < 0 || j->missions[i].terminee) {
        return 0;
    }
    j->missions[i].terminee = 1;
    return 1;
}

int journalObjectif(int numero, int aCarte, int aVelo, char *tampon, size_t taille) {
    if (numero < 0 || numero >= NB_OBJECTIFS) {
        copierTexte(tampon, taille, "");
        return 0;
    }
    copierTexte(tampon, taille, TEXTES_OBJECTIFS[numero]);
    if (numero == OBJECTIF_CARTE) {
        return aCarte != 0;
    }
    if (numero == OBJECTIF_VELO) {
        return aVelo != 0;
    }
    /* rejoindre l'ECE, c'est la victoire : l'objectif n'est jamais coche pendant la partie */
    return 0;
}
