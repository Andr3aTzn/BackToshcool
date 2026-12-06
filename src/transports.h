#ifndef TRANSPORTS_H
#define TRANSPORTS_H

#include "carte.h"
#include "inventaire.h"
#include "joueur.h"

/*
 * Module transports (3.2.2) : la location de velo aux stations Velo'v.
 * Reponse de Constantin n. 14 : le velo se prend ET se repose a une station ; une fois paye, on le reprend
 * gratuitement a n'importe quelle station. On ne descend donc plus de velo ailleurs qu'a une station.
 * Le tram et le metro ne sont PAS construits (P4, reponse n. 4).
 */

typedef enum {
    STATION_VELO_LOUE,           /* le joueur vient de payer : il est a velo */
    STATION_VELO_REPRIS,         /* velo deja loue : il remonte sans payer */
    STATION_VELO_RENDU,          /* il etait a velo : il le repose et repart a pied */
    STATION_ARGENT_INSUFFISANT,  /* rien ne change ; *manque recoit le nombre de pieces manquantes */
    STATION_RETOUR_IMPOSSIBLE    /* il est a velo sur une tuile interdite aux pietons (la route) : rien ne
                                    change, il doit d'abord se garer sur le trottoir */
} ResultatStation;

/*
 * Le joueur interagit avec une station dont la location coute `prix` pieces.
 *  - A velo : il repose le velo (mode = MODE_PIED) -> STATION_VELO_RENDU. Mais si la tuile sous son centre
 *    n'est pas franchissable a pied (il est sur la route, ouverte seulement aux velos), le velo n'est pas
 *    rendu -> STATION_RETOUR_IMPOSSIBLE : sinon le joueur se retrouverait a pied la ou un pieton ne peut pas
 *    etre.
 *  - A pied, velo deja loue (aLoueVelo) : il remonte gratuitement -> STATION_VELO_REPRIS.
 *  - A pied, jamais loue : s'il a assez d'argent, il paie (inventairePayer), aLoueVelo = 1,
 *    mode = MODE_VELO -> STATION_VELO_LOUE ; sinon -> STATION_ARGENT_INSUFFISANT et *manque = prix - argent
 *    (un argent negatif compte pour 0).
 *  Dans tous les cas autres que STATION_ARGENT_INSUFFISANT, *manque recoit 0 (manque peut etre NULL).
 * Un prix negatif est traite comme 0. Joueur, monde ou inventaire NULL : STATION_ARGENT_INSUFFISANT, rien ne
 * change, *manque = 0.
 */
ResultatStation transportsUtiliserStation(Joueur *j, const Monde *monde, Inventaire *inv, int prix,
                                          int *manque);

/* Le velo est interdit en interieur : 1 si le joueur peut franchir une porte (il est a pied), 0 sinon. */
int transportsPeutPasserPorte(const Joueur *j);

#endif
