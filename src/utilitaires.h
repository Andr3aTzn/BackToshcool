#ifndef UTILITAIRES_H
#define UTILITAIRES_H

#include <stddef.h>

/*
 * Petites fonctions communes a tous les modules. Aucune ne garde d'etat.
 */

/* Ramene valeur dans [minimum, maximum]. Une valeur qui n'est pas un nombre (NaN) donne minimum. */
double borner(double valeur, double minimum, double maximum);
int bornerEntier(int valeur, int minimum, int maximum);

/* Distance entre deux points (en tuiles ou en pixels, peu importe). */
double distancePoints(double x1, double y1, double x2, double y2);

/*
 * Copie source dans destination sans jamais deborder : au plus taille - 1 octets,
 * et destination finit toujours par '\0'. Ne fait rien si taille vaut 0.
 * Les textes sont en UTF-8 : un caractere accentue (plusieurs octets) n'est jamais coupe en deux ;
 * s'il ne tient pas en entier, la copie s'arrete juste avant lui.
 * source NULL est traitee comme une chaine vide.
 */
void copierTexte(char *destination, size_t taille, const char *source);

/* Retourne 1 si les deux chaines sont identiques, 0 sinon (NULL n'est egal a rien). */
int textesEgaux(const char *a, const char *b);

#endif
