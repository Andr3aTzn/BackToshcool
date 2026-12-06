#ifndef CARTE_INTERNE_H
#define CARTE_INTERNE_H

#include <stddef.h>

#include "carte.h"

/*
 * En-tete PRIVE du module carte : declarations dont plusieurs fichiers du module ont besoin (carte.c,
 * carte_fichiers.c, carte_chemin.c). Il n'est inclus par aucun autre module.
 * Le format provisoire des fichiers (P19) n'est defini que dans carte_fichiers.c : carte.c construit et
 * interroge le monde sans connaitre un seul caractere de ce format.
 */

/* Nombre de valeurs de Direction (taille de Section.voisins). */
#define NB_DIRECTIONS 4

/* ---------------------------------------------------------------- definies dans carte.c */

/* Ecrit un message formate (comme printf) dans erreur, sans deborder. Ne fait rien si erreur est NULL. */
void carteEcrireErreur(char *erreur, size_t taille, const char *format, ...);

/* Tuile qui contient le point de coordonnee donnee (partie entiere par defaut) ; -1 si negative ou trop grande. */
int carteTuileDuPoint(double coordonnee);

/* Ajoute a la section un element de ce type en (x, y) : tout a zero, actif, aucun objet. NULL si l'allocation echoue. */
Element *carteNouvelElement(Section *section, TypeElement type, int x, int y);

/* ---------------------------------------------------------------- definies dans carte_fichiers.c (format, P19) */

/*
 * Mesure une grille (lignes separees par '\n', "\r\n" accepte, derniere ligne sans '\n' acceptee) : elle
 * doit etre non vide et rectangulaire. Retourne 1 et remplit largeur et hauteur, ou 0 en ecrivant la cause
 * dans erreur ; quoi nomme la grille dans le message ("de sol", "de decor").
 */
int carteMesurerGrille(const char *texte, const char *quoi, int *largeur, int *hauteur,
                       char *erreur, size_t tailleErreur);

/*
 * Traduit une grille deja mesuree, aux dimensions de la section, dans section->sol (estSol = 1) ou
 * section->decor (estSol = 0). Retourne 1, ou 0 en ecrivant le caractere inconnu et sa place dans erreur.
 */
int carteLireGrille(Section *section, const char *texte, int estSol, char *erreur, size_t tailleErreur);

/* Lit les metadonnees d'une section (syntaxe decrite par mondeLireMeta dans carte.h). 1 si tout est valide. */
int carteLireMetaSection(Section *section, const char *texteMeta, char *erreur, size_t tailleErreur);

#endif
