#include "objets.h"

#include <stddef.h>
#include <string.h>

/* Fiche de chaque type d'objet, dans l'ordre de l'enumeration TypeObjet. */
static const InfoObjet CATALOGUE[NB_TYPES_OBJET] = {
    /* identifiant    nom affiche              revente  mission  utilisable */
    { "AUCUN",        "",                      0,       0,       0 },
    { "PIECE_OBJET",  "Pièces",                0,       0,       0 },
    { "TICKET",       "Ticket",                0,       0,       1 },
    { "INDICE",       "Indice sur la carte",   0,       0,       1 },
    { "CARTE",        "Carte étudiante",       0,       0,       0 },
    { "PLAN",         "Plan",                  0,       0,       1 },
    { "BOISSON",      "Boisson énergisante",   0,       0,       1 },
    { "COLIS",        "Colis",                 0,       1,       1 },
    { "OBJET_PERDU",  "Objet perdu",           0,       1,       1 },
    { "BABIOLE",      "Babiole",               2,       0,       0 }
};

const InfoObjet *objetInfo(TypeObjet type) {
    if ((int)type < 0 || (int)type >= NB_TYPES_OBJET) {
        return &CATALOGUE[OBJET_AUCUN];
    }
    return &CATALOGUE[type];
}

const char *objetNom(TypeObjet type) {
    return objetInfo(type)->nom;
}

TypeObjet objetDepuisIdentifiant(const char *identifiant) {
    int i;

    if (identifiant == NULL) {
        return OBJET_AUCUN;
    }
    for (i = 1; i < NB_TYPES_OBJET; i++) {
        if (strcmp(CATALOGUE[i].identifiant, identifiant) == 0) {
            return (TypeObjet)i;
        }
    }
    return OBJET_AUCUN;
}
