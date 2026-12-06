#include "utilitaires.h"

#include <math.h>
#include <string.h>

double borner(double valeur, double minimum, double maximum) {
    /* ecrit en negation pour qu'une valeur qui n'est pas un nombre (NaN) donne aussi minimum */
    if (!(valeur >= minimum)) {
        return minimum;
    }
    if (valeur > maximum) {
        return maximum;
    }
    return valeur;
}

int bornerEntier(int valeur, int minimum, int maximum) {
    if (valeur < minimum) {
        return minimum;
    }
    if (valeur > maximum) {
        return maximum;
    }
    return valeur;
}

double distancePoints(double x1, double y1, double x2, double y2) {
    double dx = x2 - x1;
    double dy = y2 - y1;

    return sqrt(dx * dx + dy * dy);
}

void copierTexte(char *destination, size_t taille, const char *source) {
    size_t longueur;

    if (destination == NULL || taille == 0) {
        return;
    }
    if (source == NULL) {
        destination[0] = '\0';
        return;
    }
    longueur = strlen(source);
    if (longueur >= taille) {
        longueur = taille - 1;
        /* UTF-8 : si la coupe tombe au milieu d'un caractere accentue (octet de suite 10xxxxxx),
           on recule jusqu'a son premier octet pour ne pas laisser une sequence invalide */
        while (longueur > 0 && ((unsigned char)source[longueur] & 0xC0) == 0x80) {
            longueur--;
        }
    }
    memcpy(destination, source, longueur);
    destination[longueur] = '\0';
}

int textesEgaux(const char *a, const char *b) {
    if (a == NULL || b == NULL) {
        return 0;
    }
    return strcmp(a, b) == 0;
}
