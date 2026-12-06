#include "duel.h"

#include <stdlib.h>
#include <string.h>

#include "constantes.h"

/* Nombre de coups possibles : Pierre, Feuille, Ciseaux (codes 0, 1, 2 de l'annexe 5.2). */
#define NB_COUPS 3
/* Les probabilites de reglages.h sont en pourcentage. */
#define CENT_POUR_CENT 100

static const char *const NOMS_COUPS[NB_COUPS] = { "Pierre", "Feuille", "Ciseaux" };

static int duelCoupValide(int coup) {
    return coup >= 0 && coup < NB_COUPS;
}

static Coup duelCoupAuHasard(void) {
    return (Coup)(rand() % NB_COUPS);
}

/* Vrai avec une probabilite de pourcentage / 100. */
static int duelTirerPourcentage(int pourcentage) {
    return rand() % CENT_POUR_CENT < pourcentage;
}

int resoudre(Coup joueur, Coup pnj) {
    /* Un code hors limites ne donne la manche a personne : la manche est rejouee. */
    if (!duelCoupValide((int)joueur) || !duelCoupValide((int)pnj)) {
        return RESULTAT_EGALITE;
    }
    /* P27 : c'est le tableau du 3.5.3 qui fait foi, d'ou pnj - joueur et non joueur - pnj. */
    return ((int)pnj - (int)joueur + NB_COUPS) % NB_COUPS;
}

/* 3.5.4 : coup favori PROBA_COUP_FAVORI % du temps, sinon l'un des deux autres a egalite (P7). */
static Coup duelCoupBiaise(Coup coupFavori) {
    if (!duelCoupValide((int)coupFavori)) {
        return duelCoupAuHasard();
    }
    if (duelTirerPourcentage(PROBA_COUP_FAVORI)) {
        return coupFavori;
    }
    return (Coup)(((int)coupFavori + 1 + rand() % (NB_COUPS - 1)) % NB_COUPS);
}

/* 3.5.4 et 3.5.9 : (c + 1) % 3 est le coup qui bat c ; "au hasard sinon" = tirage uniforme (annexe 5.2). */
static Coup duelCoupReactif(const Duel *d) {
    if (!d->aDernierCoupJoueur || !duelCoupValide((int)d->dernierCoupJoueur)) {
        return duelCoupAuHasard();
    }
    if (duelTirerPourcentage(PROBA_REACTIF)) {
        return (Coup)(((int)d->dernierCoupJoueur + 1) % NB_COUPS);
    }
    return duelCoupAuHasard();
}

Coup choisirCoupPnj(Duel *d) {
    if (d == NULL) {
        return PIERRE;
    }
    switch (d->profil) {
    case BIAISE:
        return duelCoupBiaise(d->coupFavori);
    case REACTIF:
        return duelCoupReactif(d);
    case ALEATOIRE:
    default:
        return duelCoupAuHasard();
    }
}

void duelDemarrer(Duel *d, PnjProfil profil, Coup coupFavori, Enjeu enjeu) {
    if (d == NULL) {
        return;
    }
    /* memset : scores, timers, egalites et aDernierCoupJoueur a 0 ; les valeurs enumerees sont ensuite
       posees une a une pour ne pas dependre de leur code. */
    memset(d, 0, sizeof(*d));
    d->etat = D_MISE;
    d->coupJoueur = PIERRE;
    d->coupPnj = PIERRE;
    d->dernierCoupJoueur = PIERRE;
    d->selection = PIERRE;
    d->resultatManche = RESULTAT_EGALITE;
    d->profil = profil;
    d->coupFavori = coupFavori;
    d->enjeu = enjeu;
    d->issue = DUEL_EN_COURS;
}

static int duelAppuyee(const EtatEntrees *e, Action action) {
    return e != NULL && e->appuyee[action] != 0;
}

/* 3.5.3 etape 3 : le coup du PNJ est tire des le debut de la manche, avant le choix du joueur. */
static void duelCommencerManche(Duel *d) {
    d->coupPnj = choisirCoupPnj(d);
    d->timerChoix = DUREE_CHOIX_DUEL_S * FPS;
    d->etat = D_CHOIX;
}

/* 3.5.3 etape 1 et 3.5.7 : accepter ou fuir, la fuite n'etant possible qu'ici. */
static void duelEtapeMise(Duel *d, const EtatEntrees *e) {
    if (duelAppuyee(e, ACT_ANNULER)) {
        d->issue = DUEL_FUITE;
        d->etat = D_FIN;
    } else if (duelAppuyee(e, ACT_INTERAGIR)) {
        duelCommencerManche(d);
    }
}

/* Deplace la surbrillance d'un cran, en boucle sur les trois coups (3.5.8). */
static void duelNaviguer(Duel *d, const EtatEntrees *e) {
    if (!duelCoupValide(d->selection)) {
        d->selection = PIERRE;
    }
    if (duelAppuyee(e, ACT_GAUCHE)) {
        d->selection = (d->selection + NB_COUPS - 1) % NB_COUPS;
    }
    if (duelAppuyee(e, ACT_DROITE)) {
        d->selection = (d->selection + 1) % NB_COUPS;
    }
}

/*
 * Coup joue par le joueur ce tour-ci (3.5.8 ; manette : reponse de Constantin n. 10), ou -1 s'il n'en a
 * joue aucun. Le choix direct passe avant la validation de la surbrillance.
 */
static int duelLireCoupJoueur(const Duel *d, const EtatEntrees *e) {
    if (duelAppuyee(e, ACT_DUEL_PIERRE)) {
        return PIERRE;
    }
    if (duelAppuyee(e, ACT_DUEL_FEUILLE)) {
        return FEUILLE;
    }
    if (duelAppuyee(e, ACT_DUEL_CISEAUX)) {
        return CISEAUX;
    }
    if (duelAppuyee(e, ACT_INTERAGIR)) {
        return duelCoupValide(d->selection) ? d->selection : PIERRE;
    }
    return -1;
}

/*
 * Decompte d'un timer en frames : retourne 1 au tour ou il arrive a 0.
 * Comparer a 1 avant de decrementer evite tout debordement si le timer valait deja 0 ou moins.
 */
static int duelDecompter(int *timer) {
    if (*timer > 1) {
        (*timer)--;
        return 0;
    }
    *timer = 0;
    return 1;
}

/*
 * 3.5.7, reponse de Constantin n. 15 : apres EGALITES_AVANT_COUP_IMPOSE egalites de suite, le PNJ joue
 * l'un des deux coups differents de celui du joueur, a chances egales. Applique a l'instant ou le joueur
 * joue (y compris le coup tire a sa place), car le coup impose depend du sien.
 */
static void duelImposerCoupPnj(Duel *d) {
    if (d->egalitesConsecutives >= EGALITES_AVANT_COUP_IMPOSE) {
        d->coupPnj = (Coup)(((int)d->coupJoueur + 1 + rand() % (NB_COUPS - 1)) % NB_COUPS);
    }
}

/* 3.5.3 etape 2 : 5 secondes pour choisir, puis coup tire au hasard. ACT_ANNULER n'est pas lue (3.5.7). */
static void duelEtapeChoix(Duel *d, const EtatEntrees *e) {
    int coup = duelLireCoupJoueur(d, e);

    if (coup < 0) {
        duelNaviguer(d, e);
        if (!duelDecompter(&d->timerChoix)) {
            return;
        }
        coup = (int)duelCoupAuHasard();
    }
    d->coupJoueur = (Coup)coup;
    duelImposerCoupPnj(d);
    d->selection = coup;
    d->timerAnim = DUREE_REVELATION_S * FPS;
    d->etat = D_REVELATION;
}

/* 3.5.3 etapes 4 et 5 : apres 1 seconde de revelation, la manche est attribuee ; une egalite est rejouee. */
static void duelEtapeRevelation(Duel *d) {
    if (!duelDecompter(&d->timerAnim)) {
        return;
    }
    d->resultatManche = resoudre(d->coupJoueur, d->coupPnj);
    if (d->resultatManche == RESULTAT_VICTOIRE_JOUEUR) {
        d->scoreJoueur++;
        d->egalitesConsecutives = 0;
    } else if (d->resultatManche == RESULTAT_VICTOIRE_PNJ) {
        d->scorePnj++;
        d->egalitesConsecutives = 0;
    } else {
        /* la manche est rejouee ; au-dela du seuil, duelImposerCoupPnj empeche une nouvelle egalite */
        d->egalitesConsecutives++;
    }
    d->dernierCoupJoueur = d->coupJoueur;
    d->aDernierCoupJoueur = 1;
    d->timerResultat = DUREE_RESULTAT_S * FPS;
    d->etat = D_RESOLUTION;
}

/* 3.5.3 etape 6 : le premier a MANCHES_POUR_GAGNER victoires l'emporte, sinon manche suivante. */
static void duelEtapeResolution(Duel *d) {
    if (!duelDecompter(&d->timerResultat)) {
        return;
    }
    /* >= plutot que == : meme egal dans le deroulement normal, et un score corrompu ne bloque pas le duel. */
    if (d->scoreJoueur >= MANCHES_POUR_GAGNER) {
        d->issue = DUEL_VICTOIRE;
        d->etat = D_FIN;
    } else if (d->scorePnj >= MANCHES_POUR_GAGNER) {
        d->issue = DUEL_DEFAITE;
        d->etat = D_FIN;
    } else {
        duelCommencerManche(d);
    }
}

/* Un seul changement d'etat par tour : une touche ne sert jamais a deux etapes a la fois (figure 2). */
void duelMettreAJour(Duel *d, const EtatEntrees *e) {
    if (d == NULL) {
        return;
    }
    switch (d->etat) {
    case D_MISE:
        duelEtapeMise(d, e);
        break;
    case D_CHOIX:
        duelEtapeChoix(d, e);
        break;
    case D_REVELATION:
        duelEtapeRevelation(d);
        break;
    case D_RESOLUTION:
        duelEtapeResolution(d);
        break;
    case D_FIN:
    default:
        break;
    }
}

int duelMisePossible(Enjeu enjeu, int argentJoueur) {
    if (enjeu.type != ENJEU_ARGENT) {
        return 1;
    }
    return argentJoueur >= enjeu.valeur;
}

const char *duelNomCoup(Coup coup) {
    if (!duelCoupValide((int)coup)) {
        return "";
    }
    return NOMS_COUPS[coup];
}
