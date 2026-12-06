#include "joueur.h"

#include <limits.h>
#include <math.h>

#include "utilitaires.h"

/*
 * Le personnage (3.2.2, 3.6.3). Le vecteur de deplacement arrive deja prepare par le module entrees
 * (diagonale du clavier divisee par racine de 2, zone morte du stick : P22) ; ce module en fait une
 * vitesse et confie le trajet au module collisions.
 */

void joueurInitialiser(Joueur *j, const Monde *monde) {
    if (j == NULL) {
        return;
    }
    j->section = monde != NULL ? monde->sectionDepart : -1;
    j->x = monde != NULL ? monde->xDepart : 0.0;
    j->y = monde != NULL ? monde->yDepart : 0.0;
    j->regard = DIR_BAS;
    j->mode = MODE_PIED;
    j->aLoueVelo = 0;
    j->bonusVitesse = 0.0;
    j->dureeBonus = 0.0;
    j->enMouvement = 0;
}

double joueurVitesse(const Joueur *j) {
    double base;

    if (j == NULL) {
        return 0.0;
    }
    /* 3.2.2, doublees a la demande de l'equipe (P59) : 6 tuiles/s a pied, 12 a velo ; 3.4.3 : boisson +10 % */
    base = j->mode == MODE_VELO ? VITESSE_VELO : VITESSE_PIED;
    return base * (2.0 + j->bonusVitesse);
}

/* Direction du sprite d'apres l'axe dominant ; a egalite, l'axe horizontal l'emporte. */
static Direction joueurDirectionDeLAxe(double axeX, double axeY) {
    if (fabs(axeX) >= fabs(axeY)) {
        return axeX < 0.0 ? DIR_GAUCHE : DIR_DROITE;
    }
    return axeY < 0.0 ? DIR_HAUT : DIR_BAS;
}

/*
 * Ramene l'axe a une norme <= 1 sans changer sa direction. hypot deborde (+inf) quand la vraie norme
 * depasse DBL_MAX, par exemple pour (DBL_MAX, DBL_MAX) : diviser d'abord par la plus grande composante
 * ramene les deux dans [-1, 1], et leur hypot reste alors fini.
 */
static void joueurBornerAxe(double *axeX, double *axeY) {
    double plusGrande = fmax(fabs(*axeX), fabs(*axeY));
    double norme;

    if (plusGrande > 1.0) {
        *axeX /= plusGrande;
        *axeY /= plusGrande;
    }
    norme = hypot(*axeX, *axeY);
    if (norme > 1.0) {
        *axeX /= norme;
        *axeY /= norme;
    }
}

void joueurDeplacer(Joueur *j, const Monde *monde, double axeX, double axeY, double dt, const PositionTuile *obstacles, int nbObstacles) {
    PositionMonde depart;
    PositionMonde arrivee;
    double distance;

    if (j == NULL || !(dt > 0.0)) {
        return;
    }
    /* un axe qui n'est pas un nombre fini est traite comme un stick au repos */
    if (!isfinite(axeX) || !isfinite(axeY)) {
        axeX = 0.0;
        axeY = 0.0;
    }
    /* regard pris sur l'axe brut : fabs et les signes ne debordent jamais */
    if (axeX != 0.0 || axeY != 0.0) {
        j->regard = joueurDirectionDeLAxe(axeX, axeY);
    }
    joueurBornerAxe(&axeX, &axeY);
    /* 3.6.3 : vitesse proportionnelle a l'inclinaison */
    distance = joueurVitesse(j) * dt;
    depart.section = j->section;
    depart.x = j->x;
    depart.y = j->y;
    arrivee = collisionsDeplacer(monde, depart, axeX * distance, axeY * distance, DEMI_COTE_JOUEUR, j->mode,
                                 obstacles, nbObstacles);
    j->enMouvement = arrivee.section != depart.section || arrivee.x != depart.x || arrivee.y != depart.y;
    j->section = arrivee.section;
    j->x = arrivee.x;
    j->y = arrivee.y;
}

void joueurPlacer(Joueur *j, int section, double x, double y) {
    if (j == NULL) {
        return;
    }
    j->section = section;
    j->x = x;
    j->y = y;
}

/* Tuile qui contient la coordonnee, bornee pour que la conversion en int reste definie. */
static int joueurIndiceTuile(double coordonnee) {
    return (int)borner(floor(coordonnee), (double)INT_MIN, (double)INT_MAX);
}

PositionTuile joueurTuile(const Joueur *j) {
    PositionTuile tuile;

    tuile.section = -1;
    tuile.x = -1;
    tuile.y = -1;
    if (j == NULL) {
        return tuile;
    }
    tuile.section = j->section;
    tuile.x = joueurIndiceTuile(j->x);
    tuile.y = joueurIndiceTuile(j->y);
    return tuile;
}

void joueurActiverBoisson(Joueur *j) {
    if (j == NULL) {
        return;
    }
    /* 3.4.3 : +10 % de vitesse pendant 30 s ; une seconde boisson relance la duree, sans cumuler */
    j->bonusVitesse = BONUS_BOISSON;
    j->dureeBonus = DUREE_BOISSON_S;
}

void joueurMettreAJourBonus(Joueur *j, double dt) {
    if (j == NULL || !(dt > 0.0)) {
        return;
    }
    j->dureeBonus -= dt;
    if (!(j->dureeBonus > 0.0)) {
        j->dureeBonus = 0.0;
        j->bonusVitesse = 0.0;
    }
}
