#include "transports.h"

#include <stddef.h>

/*
 * Location de velo aux stations Velo'v (3.2.2). Le tram et le metro ne sont pas construits (P4).
 * La location est payee une seule fois et vaut jusqu'a la fin de la partie (3.2.2, etape 4) : remonter a
 * une station est ensuite gratuit. Reponse de Constantin n. 14 : le velo se repose a une station, on n'en
 * descend nulle part ailleurs.
 */

/* 1 si la tuile sous le centre du joueur peut etre occupee a pied (la route ne l'est pas, reponse n. 8). */
static int transportsPietonPossible(const Joueur *j, const Monde *monde) {
    PositionTuile tuile = joueurTuile(j);

    return sectionTuileFranchissable(mondeSection(monde, tuile.section), tuile.x, tuile.y, MODE_PIED);
}

ResultatStation transportsUtiliserStation(Joueur *j, const Monde *monde, Inventaire *inv, int prix,
                                          int *manque) {
    int argent;

    if (manque != NULL) {
        *manque = 0;
    }
    if (prix < 0) {
        prix = 0;
    }
    if (j == NULL || monde == NULL || inv == NULL) {
        return STATION_ARGENT_INSUFFISANT;
    }
    if (j->mode == MODE_VELO) {
        /* rendu sur la route, le velo laisserait un pieton la ou il ne peut pas etre */
        if (!transportsPietonPossible(j, monde)) {
            return STATION_RETOUR_IMPOSSIBLE;
        }
        j->mode = MODE_PIED;
        return STATION_VELO_RENDU;
    }
    if (j->aLoueVelo) {
        j->mode = MODE_VELO;
        return STATION_VELO_REPRIS;
    }
    /* 3.2.2 : s'il a assez d'argent, il paie et un velo apparait sous lui ; sinon, l'argent manquant */
    if (inventairePayer(inv, prix)) {
        j->aLoueVelo = 1;
        j->mode = MODE_VELO;
        return STATION_VELO_LOUE;
    }
    argent = inv->argent > 0 ? inv->argent : 0;
    if (manque != NULL) {
        *manque = prix - argent;
    }
    return STATION_ARGENT_INSUFFISANT;
}

int transportsPeutPasserPorte(const Joueur *j) {
    /* 3.2.2 : velo interdit en interieur */
    return j != NULL && j->mode == MODE_PIED;
}
