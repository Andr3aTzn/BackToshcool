#ifndef JEU_INTERNE_H
#define JEU_INTERNE_H

#include "jeu.h"

/*
 * En-tete PRIVE du module jeu : les fonctions partagees entre jeu.c, jeu_exploration.c et jeu_etats.c.
 * Aucun autre module ne doit l'inclure : le contrat public reste jeu.h.
 */

/*
 * Une duree comptee en double a coups de 1/60 s n'arrive jamais exactement a 0 (1/60 n'est pas exact en
 * binaire) : une duree restante sous ce seuil est consideree comme ecoulee.
 */
#define JEU_TOLERANCE_DUREE_S 1e-9

/* ---------------------------------------------------------------- jeu.c */

/* 1 pour les etats ou la partie est en cours et ou le temps tourne (3.1.5) : exploration, inventaire,
   dialogue, duel, porte. */
int jeuPartieEnCours(EtatJeu etat);

/* Ouvre le menu pause (3.6.5) : etatAvantPause = etat, compte a rebours fige, menu pause, JEU_PAUSE. */
void jeuOuvrirPause(Jeu *jeu);

/* "pièce" pour 1, "pièces" sinon : les textes affiches s'accordent. */
const char *jeuAccordPieces(int nombre);

/* ---------------------------------------------------------------- jeu_exploration.c */

/* Un tour de JEU_EXPLORATION, etapes 1 a 9 du contrat de jeuMettreAJour. */
void jeuMajExploration(Jeu *jeu, const EtatEntrees *e);

/* ---------------------------------------------------------------- jeu_etats.c */

/* LANCER UN DUEL contre le PNJ d'indice indicePnj (indice hors limites : rien ne change). */
void jeuLancerDuel(Jeu *jeu, int indicePnj);

void jeuMajMenu(Jeu *jeu, const EtatEntrees *e);
void jeuMajPresentation(Jeu *jeu, const EtatEntrees *e);
void jeuMajInventaire(Jeu *jeu, const EtatEntrees *e);
void jeuMajDialogue(Jeu *jeu, const EtatEntrees *e);
void jeuMajDuel(Jeu *jeu, const EtatEntrees *e);
void jeuMajPorte(Jeu *jeu);
void jeuMajPause(Jeu *jeu, const EtatEntrees *e);

/* JEU_VICTOIRE et JEU_DEFAITE : la touche d'interaction ramene au menu principal. */
void jeuMajFinDePartie(Jeu *jeu, const EtatEntrees *e);

#endif
