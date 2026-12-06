#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "jeu.h"
#include "jeu_interne.h"
#include "utilitaires.h"

/*
 * L'etat JEU_EXPLORATION : le joueur se deplace dans la ville et utilise la touche d'interaction unique
 * (3.4.1). Les etapes suivent l'ordre du contrat de jeuMettreAJour (jeu.h).
 */

/*
 * Un refus du contrat "LES SONS" (jeu.h) : le message s'affiche et SON_REFUS est demande au meme endroit,
 * pour que le son ne puisse pas oublier un refus ni accompagner un autre message.
 */
static void jeuAfficherRefus(Jeu *jeu, const char *texte) {
    jeuAfficherMessage(jeu, texte);
    jeu->sons[SON_REFUS] = 1;
}

/* ---------------------------------------------------------------- etapes 1 a 4 */

/* Fin d'une fouille ou ramassage (3.4.1) : le contenu de l'element passe dans l'inventaire et on l'annonce. */
static void jeuRecolter(Jeu *jeu, Element *element) {
    Recolte recolte;
    char texte[MAX_TEXTE];

    recolte = interactionsRecolter(element, &jeu->inventaire);
    interactionsTexteRecolte(&recolte, texte, sizeof texte);
    jeuAfficherMessage(jeu, texte);
}

/* Etape 1 (P24) : la fouille dure 2 s, le joueur attend ; a la fin il recoit le contenu de l'element. */
static void jeuExplorerFouille(Jeu *jeu) {
    Section *section;

    if (!fouilleMettreAJour(&jeu->fouille, PAS_DE_TEMPS)) {
        return;
    }
    section = mondeSection(jeu->monde, jeu->fouille.section);
    if (section == NULL || jeu->fouille.element < 0 || jeu->fouille.element >= section->nbElements) {
        return;
    }
    jeuRecolter(jeu, &section->elements[jeu->fouille.element]);
}

/* Etape 2 (3.4.2 a) : touches 1 a 5, puis precedent / suivant en boucle. */
static void jeuExplorerBarreRapide(Jeu *jeu, const EtatEntrees *e) {
    int i;

    jeu->rapideActif = bornerEntier(jeu->rapideActif, 0, NB_RAPIDES - 1);
    for (i = 0; i < NB_RAPIDES && ACT_RAPIDE_1 + i <= ACT_RAPIDE_5; i++) {
        if (e->appuyee[ACT_RAPIDE_1 + i]) {
            jeu->rapideActif = i;
        }
    }
    if (e->appuyee[ACT_RAPIDE_PRECEDENT]) {
        jeu->rapideActif = (jeu->rapideActif + NB_RAPIDES - 1) % NB_RAPIDES;
    }
    if (e->appuyee[ACT_RAPIDE_SUIVANT]) {
        jeu->rapideActif = (jeu->rapideActif + 1) % NB_RAPIDES;
    }
}

/* Etape 3 (P31, 3.4.2 b). Retourne 1 si l'inventaire s'ouvre : le tour s'arrete. */
static int jeuExplorerTouches(Jeu *jeu, const EtatEntrees *e) {
    if (e->appuyee[ACT_MINICARTE]) {
        jeu->miniCarteVisible = !jeu->miniCarteVisible;
    }
    if (!e->appuyee[ACT_INVENTAIRE]) {
        return 0;
    }
    jeu->curseurInventaire = 0;
    jeu->confirmationJeter = 0;
    jeu->etat = JEU_INVENTAIRE;
    return 1;
}

/* Etape 4 : les PNJ de la section bloquent leur tuile. */
static void jeuExplorerDeplacer(Jeu *jeu, const EtatEntrees *e) {
    PositionTuile *obstacles = NULL;
    int nbObstacles = 0;

    if (jeu->pnjs != NULL && jeu->nbPnj > 0) {
        obstacles = malloc((size_t)jeu->nbPnj * sizeof *obstacles);
        if (obstacles == NULL) {
            return;   /* sans la liste des PNJ, le joueur les traverserait : il attend le tour suivant */
        }
        nbObstacles = pnjObstacles(jeu->pnjs, jeu->nbPnj, jeu->joueur.section, obstacles, jeu->nbPnj);
    }
    joueurDeplacer(&jeu->joueur, jeu->monde, e->axeX, e->axeY, PAS_DE_TEMPS, obstacles, nbObstacles);
    free(obstacles);
}

/* ---------------------------------------------------------------- etapes 5 et 6 */

/*
 * Etape 5 (3.1.4, 3.2.1) : l'entree de l'ECE teste la carte etudiante, une fois par entree dans la zone.
 * Le temps restant est > 0 : jeuMettreAJour a deja prononce la defaite sinon. Retourne 1 si victoire.
 */
static int jeuExplorerEcole(Jeu *jeu) {
    PositionTuile tuile = joueurTuile(&jeu->joueur);
    int dansZone = sectionDecor(mondeSection(jeu->monde, tuile.section), tuile.x, tuile.y)
                   == DECOR_ENTREE_ECOLE;
    int vientDEntrer = dansZone && !jeu->dansZoneEcole;

    jeu->dansZoneEcole = dansZone;
    if (!vientDEntrer) {
        return 0;
    }
    if (jeu->inventaire.aCarteEtudiante) {
        jeu->etat = JEU_VICTOIRE;
        return 1;
    }
    jeuAfficherRefus(jeu, "Accès refusé, il vous faut votre carte");
    return 0;
}

/*
 * Etape 6 (3.5.2, 3.5.5) : defi impose d'un rival. pnjRivalQuiDefie ecarte deja le rival qui n'a plus rien
 * a miser (reponse de Constantin n. 12) ; reste a verifier que le joueur peut suivre la mise.
 * Retourne 1 si le duel commence.
 */
static int jeuExplorerDefi(Jeu *jeu) {
    int rival = pnjRivalQuiDefie(jeu->pnjs, jeu->nbPnj, jeu->joueur.section, jeu->joueur.x, jeu->joueur.y);

    if (rival < 0 || rival >= jeu->nbPnj
        || !duelMisePossible(jeu->pnjs[rival].enjeu, jeu->inventaire.argent)) {
        return 0;
    }
    jeuLancerDuel(jeu, rival);
    return 1;
}

/* ---------------------------------------------------------------- etape 8 : la touche d'interaction */

/*
 * 3.2.2, reponse de Constantin n. 14 : location, reprise ou retour du velo a une station. Le velo ne se
 * rend que depuis une tuile ou un pieton peut se tenir : pas depuis la route.
 */
static void jeuLouer(Jeu *jeu, int prix) {
    char texte[MAX_TEXTE];
    int manque = 0;

    switch (transportsUtiliserStation(&jeu->joueur, jeu->monde, &jeu->inventaire, prix, &manque)) {
    case STATION_VELO_LOUE:
        jeuAfficherMessage(jeu, "Vélo loué.");
        break;
    case STATION_VELO_REPRIS:
        jeuAfficherMessage(jeu, "Vous reprenez votre vélo.");
        break;
    case STATION_VELO_RENDU:
        jeuAfficherMessage(jeu, "Vélo rendu.");
        break;
    case STATION_RETOUR_IMPOSSIBLE:
        jeuAfficherRefus(jeu, "Garez-vous sur le trottoir pour rendre le vélo.");
        break;
    case STATION_ARGENT_INSUFFISANT:
        snprintf(texte, sizeof texte, "Il vous manque %d %s.", manque, jeuAccordPieces(manque));
        jeuAfficherRefus(jeu, texte);
        break;
    }
}

/* 3.4.1 : la porte lance un fondu de 0,3 s ; 3.2.2 : pas de velo en interieur. */
static void jeuEntrerPorte(Jeu *jeu, const Element *porte) {
    int destination;

    if (!transportsPeutPasserPorte(&jeu->joueur)) {
        jeuAfficherRefus(jeu, "Descendez du vélo pour entrer.");
        return;
    }
    destination = mondeIndiceSection(jeu->monde, porte->sectionDestination);
    if (destination < 0) {
        return;   /* mondeVerifier l'interdit deja : simple garde */
    }
    jeu->etat = JEU_PORTE;
    jeu->fonduRestant = DUREE_FONDU_PORTE_S;
    jeu->porteSection = destination;
    jeu->porteX = porte->xArrivee;
    jeu->porteY = porte->yArrivee;
    jeu->porteFranchie = 0;
}

/* Section ou se trouve la carte etudiante : element qui la contient, sinon PNJ qui la detient ; -1 sinon. */
static int jeuSectionDeLaCarte(const Jeu *jeu) {
    const Section *section;
    int i;
    int k;

    for (i = 0; jeu->monde != NULL && i < jeu->monde->nbSections; i++) {
        section = &jeu->monde->sections[i];
        for (k = 0; k < section->nbElements; k++) {
            if (section->elements[k].actif && section->elements[k].objet == CARTE) {
                return i;
            }
        }
    }
    for (i = 0; jeu->pnjs != NULL && i < jeu->nbPnj; i++) {
        if (jeu->pnjs[i].detientCarte) {
            return jeu->pnjs[i].section;
        }
    }
    return -1;
}

/* 3.4.3 : l'indice revele la section de la carte. Carte introuvable : il n'a pas d'usage, rien ne change. */
static void jeuUtiliserIndice(Jeu *jeu) {
    const Section *section;
    char texte[MAX_TEXTE];
    char titre[MAX_TEXTE - sizeof "La carte est dans : ."];   /* la phrase entiere tient dans texte */
    int indiceSection;

    if (jeu->inventaire.aCarteEtudiante) {
        jeuAfficherMessage(jeu, "Vous avez déjà votre carte.");
        return;
    }
    indiceSection = jeuSectionDeLaCarte(jeu);
    section = mondeSection(jeu->monde, indiceSection);
    if (section == NULL || !inventaireRetirer(&jeu->inventaire, INDICE, 1)) {
        return;
    }
    jeu->journal.sectionCarteRevelee = indiceSection;
    /*
     * Le titre est le nom que le joueur lit sur la mini-carte ("Rue Bonnefoi"), pas le nom de dossier. Un
     * titre trop long est coupe par copierTexte, qui ne tranche jamais un caractere accentue.
     */
    copierTexte(titre, sizeof titre, section->titre);
    snprintf(texte, sizeof texte, "La carte est dans : %s.", titre);
    jeuAfficherMessage(jeu, texte);
}

/*
 * Aucune cible (P29, P33) : l'objet actif s'il est pertinent, sinon rien. Reponse de Constantin n. 14 : le
 * velo se repose a une station, la touche ne fait donc plus descendre du velo ailleurs.
 */
static void jeuUtiliserObjetActif(Jeu *jeu) {
    const Case *active = inventaireCase(&jeu->inventaire, ZONE_RAPIDE, jeu->rapideActif);
    TypeObjet type = active != NULL ? active->type : OBJET_AUCUN;
    char texte[MAX_TEXTE];

    if (type == BOISSON && inventaireRetirer(&jeu->inventaire, BOISSON, 1)) {
        joueurActiverBoisson(&jeu->joueur);
        /* le pourcentage vient du reglage : "+10 %" tant que BONUS_BOISSON vaut 0.10 */
        snprintf(texte, sizeof texte, "Boisson énergisante : +%.0f %% de vitesse.", BONUS_BOISSON * 100.0);
        jeuAfficherMessage(jeu, texte);
        return;
    }
    if (type == PLAN && inventaireRetirer(&jeu->inventaire, PLAN, 1)) {
        jeu->journal.planActif = 1;
        jeu->tuileChemin.section = -1;   /* aucune route valable : calcul immediat a l'etape 9 */
        jeuAfficherMessage(jeu, "La route la plus courte est sur la mini-carte.");
        return;
    }
    if (type == INDICE) {
        jeuUtiliserIndice(jeu);
    }
}

static void jeuExplorerInteragir(Jeu *jeu) {
    Section *section = mondeSection(jeu->monde, jeu->joueur.section);
    Element *element = NULL;

    if (jeu->cible.type == CIBLE_ELEMENT && section != NULL && jeu->cible.indice >= 0
        && jeu->cible.indice < section->nbElements) {
        element = &section->elements[jeu->cible.indice];
    }
    if (jeu->cible.verbe == VERBE_PARLER) {
        dialogueOuvrir(&jeu->dialogue, jeu->cible.indice, jeu->pnjs, jeu->nbPnj, &jeu->inventaire);
        if (jeu->dialogue.etat != DLG_FERME) {
            jeu->etat = JEU_DIALOGUE;
        }
    } else if (jeu->cible.verbe == VERBE_AUCUN) {
        jeuUtiliserObjetActif(jeu);
    } else if (element == NULL) {
        return;   /* cible incoherente : on ne lit rien hors du tableau */
    } else if (jeu->cible.verbe == VERBE_FOUILLER) {
        fouilleCommencer(&jeu->fouille, jeu->joueur.section, jeu->cible.indice);
        jeu->sons[SON_FOUILLE] = 1;
    } else if (jeu->cible.verbe == VERBE_RAMASSER) {
        jeuRecolter(jeu, element);
    } else if (jeu->cible.verbe == VERBE_LOUER) {
        jeuLouer(jeu, element->prix);
    } else if (jeu->cible.verbe == VERBE_ENTRER) {
        jeuEntrerPorte(jeu, element);
    }
}

/* ---------------------------------------------------------------- etape 9 et tour complet */

static int jeuMemeTuile(PositionTuile a, PositionTuile b) {
    return a.section == b.section && a.x == b.x && a.y == b.y;
}

/* P34 : route de `tuile` a l'entree de l'ECE, dans le mode du joueur ; le delai de recalcul repart. */
static void jeuCalculerRoute(Jeu *jeu, PositionTuile tuile) {
    PositionTuile ecole;
    int longueur = 0;

    jeu->tuileChemin = tuile;
    jeu->delaiRoute = DELAI_RECALCUL_ROUTE_S;
    if (mondeTrouverEcole(jeu->monde, &ecole)) {
        longueur = mondeChercherChemin(jeu->monde, tuile, ecole, jeu->joueur.mode, jeu->chemin, MAX_CHEMIN);
    }
    /* une route plus longue que le tableau n'en garde que le debut */
    jeu->longueurChemin = bornerEntier(longueur, 0, MAX_CHEMIN);
}

/*
 * Le joueur vient d'avancer sur la tuile suivante de la route : la route qui part de cette tuile est la
 * meme, privee de sa premiere tuile. Retourne 1 si la route a ete raccourcie ainsi, sans aucun calcul.
 */
static int jeuRaccourcirRoute(Jeu *jeu, PositionTuile tuile) {
    if (jeu->longueurChemin < 2 || jeu->longueurChemin > MAX_CHEMIN || !jeuMemeTuile(jeu->chemin[1], tuile)) {
        return 0;
    }
    memmove(jeu->chemin, jeu->chemin + 1, (size_t)(jeu->longueurChemin - 1) * sizeof *jeu->chemin);
    jeu->longueurChemin--;
    jeu->tuileChemin = tuile;
    return 1;
}

/*
 * Etape 9 (3.4.3, P34). Un parcours en largeur a chaque tuile couterait trop sur un grand plan : la route
 * est raccourcie quand le joueur la suit, et recalculee au plus une fois par DELAI_RECALCUL_ROUTE_S quand il
 * la quitte. Tout de suite en revanche quand le plan vient d'etre utilise (tuileChemin.section < 0) ou quand
 * le joueur monte a velo ou en descend pendant ce tour (modeAvant : son mode au debut du tour), car la route
 * n'est pas la meme a pied et a velo. Le mode ne change qu'a l'etape 8 : le comparer sur le tour suffit.
 */
static void jeuExplorerRoute(Jeu *jeu, ModeDeplacement modeAvant) {
    PositionTuile tuile = joueurTuile(&jeu->joueur);

    if (!jeu->journal.planActif || jeu->chemin == NULL) {
        return;
    }
    if (jeu->tuileChemin.section < 0 || jeu->joueur.mode != modeAvant) {
        jeuCalculerRoute(jeu, tuile);
        return;
    }
    if (jeuMemeTuile(tuile, jeu->tuileChemin) || jeuRaccourcirRoute(jeu, tuile)) {
        return;
    }
    /* hors de la route : tant que le delai court, l'ancienne route reste affichee */
    if (jeu->delaiRoute > JEU_TOLERANCE_DUREE_S) {
        return;
    }
    jeuCalculerRoute(jeu, tuile);
}

/* Le delai de recalcul de la route se decompte a chaque tour d'exploration (plancher 0, NaN compris). */
static void jeuDecompterDelaiRoute(Jeu *jeu) {
    jeu->delaiRoute -= PAS_DE_TEMPS;
    if (!(jeu->delaiRoute > 0.0)) {
        jeu->delaiRoute = 0.0;
    }
}

void jeuMajExploration(Jeu *jeu, const EtatEntrees *e) {
    ModeDeplacement modeAvant = jeu->joueur.mode;

    jeuDecompterDelaiRoute(jeu);

    /* 3.6.5 : la pause est la seule touche qui agit meme pendant une fouille */
    if (e->appuyee[ACT_PAUSE]) {
        jeuOuvrirPause(jeu);
        return;
    }
    if (mondeSection(jeu->monde, jeu->joueur.section) == NULL) {
        return;   /* aucune partie chargee */
    }
    if (jeu->fouille.enCours) {
        jeuExplorerFouille(jeu);
        return;
    }
    jeuExplorerBarreRapide(jeu, e);
    if (jeuExplorerTouches(jeu, e)) {
        return;
    }
    jeuExplorerDeplacer(jeu, e);
    if (jeuExplorerEcole(jeu) || jeuExplorerDefi(jeu)) {
        return;
    }
    jeu->cible = interactionsChercherCible(&jeu->joueur, mondeSection(jeu->monde, jeu->joueur.section),
                                           jeu->pnjs, jeu->nbPnj);
    if (e->appuyee[ACT_INTERAGIR]) {
        jeuExplorerInteragir(jeu);
    }
    jeuExplorerRoute(jeu, modeAvant);
}
