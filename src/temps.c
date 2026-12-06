#include "temps.h"

#include <limits.h>
#include <math.h>
#include <stdio.h>

#include "reglages.h"

#define SECONDES_PAR_MINUTE 60
#define DEMI_SECONDE 0.5            /* clignotement : visible sur la moitie haute de chaque seconde */
#define AUCUNE_SECONDE_SONNEE (-1)  /* aucun signal demande depuis l'initialisation ou la sortie du seuil */
#define RESIDU_TEMPS_S 1e-9         /* reste d'arrondi : un temps restant d'au plus 1e-9 s compte pour 0 */

void tempsInitialiser(CompteARebours *c, double duree) {
    if (c == NULL) {
        return;
    }
    /* !(duree > 0) ecarte aussi NaN : restant n'est jamais negatif */
    c->restant = (duree > 0.0) ? duree : 0.0;
    c->demarre = 0;
    c->enPause = 0;
    c->variation = 0.0;
    c->dureeVariation = 0.0;
    c->derniereSecondeSonnee = AUCUNE_SECONDE_SONNEE;
}

void tempsDemarrer(CompteARebours *c) {
    if (c == NULL) {
        return;
    }
    c->demarre = 1;
}

void tempsMettreEnPause(CompteARebours *c, int enPause) {
    if (c == NULL) {
        return;
    }
    c->enPause = enPause ? 1 : 0;
}

/* Fait vieillir l'affichage de la variation ; a 0, il n'y a plus rien a afficher. */
static void tempsVieillirVariation(CompteARebours *c, double dt) {
    if (c->dureeVariation <= 0.0) {
        return;
    }
    c->dureeVariation -= dt;
    if (c->dureeVariation <= 0.0) {
        c->dureeVariation = 0.0;
        c->variation = 0.0;
    }
}

void tempsMettreAJour(CompteARebours *c, double dt) {
    /* !(dt >= 0) ignore un dt negatif, et aussi NaN */
    if (c == NULL || !(dt >= 0.0)) {
        return;
    }
    /* 3.1.5 : le decompte ne s'arrete que dans le menu pause */
    if (!c->demarre || c->enPause) {
        return;
    }
    c->restant -= dt;
    /*
     * !(restant > RESIDU) attrape aussi NaN (restant infini moins dt infini) : sinon la defaite ne viendrait
     * jamais. Le residu : 480 s moins 28 800 fois 1/60 laisse environ 1e-10 en virgule flottante (1,08e-10
     * mesure), et sans ce seuil la defaite tomberait un tour trop tard.
     */
    if (!(c->restant > RESIDU_TEMPS_S)) {
        c->restant = 0.0;
    }
    tempsVieillirVariation(c, dt);
}

void tempsAppliquerVariation(CompteARebours *c, double secondes) {
    /*
     * secondes == 0 ne fait rien ; NaN ni l'infini non plus : ce ne sont pas des durees, et l'infini
     * afficherait "-inf s" puis donnerait NaN au prochain ajout de signe oppose
     */
    if (c == NULL || !isfinite(secondes) || !(secondes > 0.0 || secondes < 0.0)) {
        return;
    }
    c->restant += secondes;
    /* !(restant > 0) attrape aussi NaN : restant n'est jamais negatif ni indefini */
    if (!(c->restant > 0.0)) {
        c->restant = 0.0;
    }
    /* 3.1.5 et contrat du champ : un ajout qui fait ressortir du seuil rearme le signal ; en y revenant,
     * la premiere seconde affichee sous 10 s sonne de nouveau, meme sans appel au signal entre-temps */
    if (!(c->restant < SEUIL_ALERTE_SONORE_S)) {
        c->derniereSecondeSonnee = AUCUNE_SECONDE_SONNEE;
    }
    /* 3.1.5 : la variation est affichee a cote de l'horloge */
    c->variation = secondes;
    c->dureeVariation = DUREE_AFFICHAGE_VARIATION_S;
}

int tempsEstEcoule(const CompteARebours *c) {
    if (c == NULL) {
        return 0;
    }
    return c->demarre && c->restant <= 0.0;
}

int tempsSecondesAffichees(const CompteARebours *c) {
    double secondes;

    if (c == NULL) {
        return 0;
    }
    secondes = ceil(c->restant);
    /* convertir en int un double hors de [INT_MIN, INT_MAX] serait un comportement indefini */
    if (!(secondes > 0.0)) {
        return 0;
    }
    if (secondes >= (double)INT_MAX) {
        return INT_MAX;
    }
    return (int)secondes;
}

void tempsFormater(const CompteARebours *c, char *tampon, size_t taille) {
    int secondes;

    if (tampon == NULL || taille == 0) {
        return;
    }
    if (c == NULL) {
        tampon[0] = '\0';
        return;
    }
    secondes = tempsSecondesAffichees(c);
    /* 3.1.5 : format MM:SS ; snprintf tronque et termine toujours la chaine */
    snprintf(tampon, taille, "%02d:%02d", secondes / SECONDES_PAR_MINUTE, secondes % SECONDES_PAR_MINUTE);
}

int tempsEnAlerte(const CompteARebours *c) {
    if (c == NULL) {
        return 0;
    }
    return c->restant < SEUIL_ALERTE_VISUELLE_S;
}

int tempsHorlogeVisible(const CompteARebours *c) {
    double partieDecimale;

    if (!tempsEnAlerte(c)) {
        return 1;
    }
    /* 3.1.5 : sous 60 s l'horloge clignote, visible pendant la moitie haute de chaque seconde */
    partieDecimale = c->restant - floor(c->restant);
    return partieDecimale >= DEMI_SECONDE;
}

int tempsSignalSonore(CompteARebours *c) {
    int secondes;

    if (c == NULL) {
        return 0;
    }
    /* 3.1.5 : sous 10 s, un signal chaque seconde ; plus rien une fois le temps ecoule. Le rearmement
     * au-dessus du seuil est fait la ou le temps remonte : tempsAppliquerVariation (et tempsInitialiser) */
    if (!(c->restant < SEUIL_ALERTE_SONORE_S) || !c->demarre || c->enPause || !(c->restant > 0.0)) {
        return 0;
    }
    secondes = tempsSecondesAffichees(c);
    if (secondes == c->derniereSecondeSonnee) {
        return 0;
    }
    c->derniereSecondeSonnee = secondes;
    return 1;
}

int tempsFormaterVariation(const CompteARebours *c, char *tampon, size_t taille) {
    if (tampon == NULL || taille == 0) {
        return 0;
    }
    tampon[0] = '\0';
    if (c == NULL || c->dureeVariation <= 0.0 || !(c->variation > 0.0 || c->variation < 0.0)) {
        return 0;
    }
    /* %+ ecrit toujours le signe : '+' ou le '-' ASCII ; .0f arrondit a la seconde */
    snprintf(tampon, taille, "%+.0f s", c->variation);
    return 1;
}
