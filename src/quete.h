#ifndef QUETE_H
#define QUETE_H

#include <stddef.h>

#include "constantes.h"

/*
 * Module quete : le journal de quete (3.2, 3.4.2). "Tous les objectifs sont suivis dans un petit journal
 * de quete accessible depuis l'inventaire" : objectifs en cours, indices obtenus, missions.
 */

#define MAX_INDICES 8
#define MAX_MISSIONS 8
#define NB_OBJECTIFS 3

typedef struct {
    char texte[MAX_TEXTE];
    int pnj;           /* indice du PNJ qui a donne la mission */
    int terminee;
} MissionJournal;

typedef struct {
    char indices[MAX_INDICES][MAX_TEXTE];    /* indices obtenus, dans l'ordre */
    int nbIndices;
    MissionJournal missions[MAX_MISSIONS];
    int nbMissions;
    int sectionCarteRevelee;   /* -1, ou l'indice de la section revelee par l'objet "Indice sur la carte" */
    int planActif;             /* 1 quand le "Raccourci (plan)" a ete utilise : route affichee */
} Journal;

/* Journal vide : aucun indice, aucune mission, sectionCarteRevelee = -1, planActif = 0. */
void journalInitialiser(Journal *j);

/*
 * Ajoute un indice. Retourne 1 s'il est ajoute, 0 si le texte est NULL ou vide, s'il est deja present
 * (pas de doublon) ou si le journal est plein.
 */
int journalAjouterIndice(Journal *j, const char *texte);

/*
 * Ajoute une mission en cours donnee par le PNJ d'indice `pnj`. Retourne 1 si ajoutee, 0 si ce PNJ a deja
 * une mission au journal, si le texte est NULL ou vide, ou si le journal est plein.
 */
int journalAjouterMission(Journal *j, int pnj, const char *texte);

/* Marque terminee la mission donnee par ce PNJ. Retourne 1 si elle existait et etait en cours, 0 sinon. */
int journalTerminerMission(Journal *j, int pnj);

/*
 * Ecrit dans tampon le texte de l'objectif numero `numero` et retourne 1 s'il est atteint, 0 sinon
 * (3.1.6, 3.2) :
 *   0 : "Retrouver la carte étudiante"   atteint si aCarte
 *   1 : "Louer un Vélo'v"                atteint si aVelo
 *   2 : "Rejoindre l'ECE"                jamais atteint pendant la partie (c'est la victoire)
 * Numero hors limites : tampon vide, retourne 0.
 */
int journalObjectif(int numero, int aCarte, int aVelo, char *tampon, size_t taille);

#endif
