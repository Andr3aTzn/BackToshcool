#include "pnj.h"

#include <stddef.h>

#include "utilitaires.h"

/*
 * Etat des PNJ pendant la partie (3.5.2) : delai "neutre", tuiles bloquees, ce qu'ils peuvent encore
 * mettre en jeu (bourse, objet), defi impose des rivaux.
 * La lecture des donnees est dans pnj_fichiers.c.
 */

#define PNJ_DEMI_TUILE 0.5   /* la tuile (tx, ty) couvre [tx, tx + 1[ : son centre est (tx + 0.5, ty + 0.5) */

int pnjIndice(const Pnj *pnjs, int nbPnj, const char *identifiant) {
    int i;

    if (pnjs == NULL || identifiant == NULL) {
        return -1;
    }
    for (i = 0; i < nbPnj; i++) {
        if (textesEgaux(pnjs[i].identifiant, identifiant)) {
            return i;
        }
    }
    return -1;
}

void pnjMettreAJour(Pnj *pnjs, int nbPnj, double dt) {
    int i;

    /* ecrit en negation pour qu'un dt qui n'est pas un nombre (NaN) ne fasse rien non plus */
    if (pnjs == NULL || !(dt > 0.0)) {
        return;
    }
    for (i = 0; i < nbPnj; i++) {
        pnjs[i].tempsNeutre -= dt;
        /* plancher 0, ecrit en negation pour qu'un delai NaN retombe aussi a 0 */
        if (!(pnjs[i].tempsNeutre > 0.0)) {
            pnjs[i].tempsNeutre = 0.0;
        }
    }
}

int pnjEstNeutre(const Pnj *p) {
    return p != NULL && p->tempsNeutre > 0.0;
}

int pnjBloque(const Pnj *p) {
    if (p == NULL) {
        return 0;
    }
    /* 3.5.5 : un rival a enjeu "passage" vaincu libere la zone */
    return !(p->type == PNJ_RIVAL && p->passageLibere);
}

int pnjObstacles(const Pnj *pnjs, int nbPnj, int section, PositionTuile *obstacles, int tailleMax) {
    int nb = 0;
    int i;

    if (pnjs == NULL || obstacles == NULL) {
        return 0;
    }
    for (i = 0; i < nbPnj && nb < tailleMax; i++) {
        if (pnjs[i].section == section && pnjBloque(&pnjs[i])) {
            obstacles[nb].section = section;
            obstacles[nb].x = pnjs[i].x;
            obstacles[nb].y = pnjs[i].y;
            nb++;
        }
    }
    return nb;
}

/* ENJEU_ARGENT perdu par le PNJ : sa bourse diminue de la mise, plancher 0 (reponse de Constantin n. 12). */
static void pnjRetirerMise(Pnj *p) {
    int mise = p->enjeu.valeur;

    /* le fichier refuse une mise negative ; ecartee ici pour que la soustraction ne puisse pas deborder */
    if (mise < 0) {
        return;
    }
    p->bourse = p->bourse > mise ? p->bourse - mise : 0;
}

void pnjMarquerVaincu(Pnj *p) {
    if (p == NULL) {
        return;
    }
    /* 3.5.2 : delai de recuperation, pour empecher de farmer de l'argent */
    p->tempsNeutre = DUREE_NEUTRE_PNJ_S;
    p->aEteVaincu = 1;
    if (p->enjeu.type == ENJEU_PASSAGE) {
        p->passageLibere = 1;
    } else if (p->enjeu.type == ENJEU_ARGENT) {
        pnjRetirerMise(p);
    } else if (p->enjeu.type == ENJEU_OBJET) {
        /* l'objet mis en jeu ne se gagne qu'une fois (reponse de Constantin n. 12) */
        p->objetGagne = 1;
    }
}

int pnjPeutMiser(const Pnj *p) {
    if (p == NULL || !p->peutDueller) {
        return 0;
    }
    switch (p->enjeu.type) {
    case ENJEU_ARGENT:
        return p->bourse >= p->enjeu.valeur;
    case ENJEU_OBJET:
        return !p->objetGagne;
    case ENJEU_PASSAGE:
        return !p->passageLibere;
    case ENJEU_TEMPS:
        return 1;
    default:
        return 0;   /* type d'enjeu hors limites : rien de connu a mettre en jeu */
    }
}

/* 1 si le joueur, dans la section sectionJoueur, est a moins de RAYON_VISION_RIVAL du centre de la tuile du PNJ. */
static int pnjJoueurDansRayon(const Pnj *p, int sectionJoueur, double xJoueur, double yJoueur) {
    double distance;

    if (p->section != sectionJoueur) {
        return 0;
    }
    distance = distancePoints(xJoueur, yJoueur, p->x + PNJ_DEMI_TUILE, p->y + PNJ_DEMI_TUILE);
    /* une position qui n'est pas un nombre donne une distance NaN : la comparaison est fausse */
    return distance < RAYON_VISION_RIVAL;
}

int pnjRivalQuiDefie(Pnj *pnjs, int nbPnj, int sectionJoueur, double xJoueur, double yJoueur) {
    int premier = -1;
    int dansRayon;
    int i;

    if (pnjs == NULL) {
        return -1;
    }
    for (i = 0; i < nbPnj; i++) {
        if (pnjs[i].type != PNJ_RIVAL) {
            continue;
        }
        dansRayon = pnjJoueurDansRayon(&pnjs[i], sectionJoueur, xJoueur, yJoueur);
        /* P23 : il ne defie qu'a l'ENTREE dans son rayon, pas tant que le joueur y reste ; un rival au
         * passage libere ou a la bourse vide n'a plus rien a mettre en jeu (pnjPeutMiser) */
        if (premier < 0 && dansRayon && !pnjs[i].joueurDansRayon && !pnjEstNeutre(&pnjs[i])
            && pnjPeutMiser(&pnjs[i])) {
            premier = i;
        }
        /* mis a jour pour tous les rivaux, meme neutres : rester dans le rayon ne redeclenche rien */
        pnjs[i].joueurDansRayon = dansRayon;
    }
    return premier;
}
