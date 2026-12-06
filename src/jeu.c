#include "jeu.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "jeu_interne.h"
#include "utilitaires.h"

/*
 * Le coeur de la partie : chargement des donnees, temps qui tourne (3.1.5), defaite (3.1.4, 3.5.6),
 * aiguillage vers l'etat courant, et sons deduits du tour. Les etats eux-memes sont dans jeu_exploration.c
 * et jeu_etats.c.
 */

#define FICHIER_PNJ "pnj.txt"
#define TAILLE_CHEMIN_PNJ (TAILLE_DOSSIER + sizeof "/" FICHIER_PNJ)

/* ---------------------------------------------------------------- outils partages */

int jeuPartieEnCours(EtatJeu etat) {
    return etat == JEU_EXPLORATION || etat == JEU_INVENTAIRE || etat == JEU_DIALOGUE || etat == JEU_DUEL
           || etat == JEU_PORTE;
}

void jeuOuvrirPause(Jeu *jeu) {
    jeu->etatAvantPause = jeu->etat;
    tempsMettreEnPause(&jeu->chrono, 1);
    menuOuvrir(&jeu->menu, ECRAN_PAUSE);
    jeu->etat = JEU_PAUSE;
}

const char *jeuAccordPieces(int nombre) {
    return nombre == 1 ? "pièce" : "pièces";
}

/* ---------------------------------------------------------------- chargement */

/*
 * Lit le monde (<dossier>) et les PNJ (<dossier>/pnj.txt). Retourne 1 si les deux sont lus ; sinon 0, la
 * cause dans erreur, et rien n'est garde (*monde et *pnjs a NULL).
 */
static int jeuChargerDonnees(const char *dossier, Monde **monde, Pnj **pnjs, int *nbPnj,
                             char *erreur, size_t tailleErreur) {
    char chemin[TAILLE_CHEMIN_PNJ];
    int ecrits;

    *monde = NULL;
    *pnjs = NULL;
    *nbPnj = 0;
    ecrits = snprintf(chemin, sizeof chemin, "%s/%s", dossier, FICHIER_PNJ);
    if (ecrits < 0 || (size_t)ecrits >= sizeof chemin) {
        copierTexte(erreur, tailleErreur, "Chemin du fichier des PNJ trop long.");
        return 0;
    }
    *monde = mondeCharger(dossier, erreur, tailleErreur);
    if (*monde == NULL) {
        return 0;
    }
    *pnjs = pnjCharger(chemin, *monde, nbPnj, erreur, tailleErreur);
    if (*pnjs == NULL) {
        mondeLiberer(*monde);
        *monde = NULL;
        *nbPnj = 0;
        return 0;
    }
    return 1;
}

/* Tout ce qu'une partie neuve remet a zero ; le monde et les PNJ doivent deja etre en place. */
static void jeuRemettreAZeroPartie(Jeu *jeu) {
    joueurInitialiser(&jeu->joueur, jeu->monde);
    inventaireInitialiser(&jeu->inventaire);
    jeu->rapideActif = 0;
    tempsInitialiser(&jeu->chrono, DUREE_PARTIE_S);
    journalInitialiser(&jeu->journal);
    dialogueInitialiser(&jeu->dialogue);
    memset(&jeu->duel, 0, sizeof jeu->duel);
    jeu->pnjDuel = -1;
    fouilleInitialiser(&jeu->fouille);
    memset(&jeu->cible, 0, sizeof jeu->cible);
    jeu->cible.type = CIBLE_AUCUNE;
    jeu->cible.verbe = VERBE_AUCUN;
    jeu->cible.indice = -1;
    jeu->miniCarteVisible = 0;
    jeu->longueurChemin = 0;
    jeu->tuileChemin.section = -1;   /* aucune route calculee */
    jeu->tuileChemin.x = -1;
    jeu->tuileChemin.y = -1;
    jeu->delaiRoute = 0.0;
    jeu->fonduRestant = 0.0;
    jeu->porteSection = -1;
    jeu->porteX = 0.0;
    jeu->porteY = 0.0;
    jeu->porteFranchie = 0;
    jeuAfficherMessage(jeu, NULL);
    jeu->curseurInventaire = 0;
    jeu->confirmationJeter = 0;
    jeu->dansZoneEcole = 0;
    memset(jeu->sons, 0, sizeof jeu->sons);
}

/* Reserve la route du plan (MAX_CHEMIN tuiles) si elle ne l'est pas deja. Retourne 1 si elle est en place. */
static int jeuAllouerChemin(Jeu *jeu) {
    if (jeu->chemin == NULL) {
        jeu->chemin = malloc(MAX_CHEMIN * sizeof *jeu->chemin);
    }
    return jeu->chemin != NULL;
}

/* ---------------------------------------------------------------- fonctions publiques */

int jeuInitialiser(Jeu *jeu, const char *dossier, char *erreur, size_t tailleErreur) {
    Monde *monde;
    Pnj *pnjs;
    int nbPnj;

    copierTexte(erreur, tailleErreur, "");
    if (jeu == NULL) {
        copierTexte(erreur, tailleErreur, "Paramètre absent.");
        return 0;
    }
    /* remise a zero avant tout autre refus : jeuLiberer doit toujours trouver des pointeurs valides */
    memset(jeu, 0, sizeof *jeu);
    jeu->monde = NULL;
    jeu->pnjs = NULL;
    jeu->chemin = NULL;
    jeuRemettreAZeroPartie(jeu);
    menuInitialiser(&jeu->menu);
    jeu->etat = JEU_MENU;
    jeu->etatAvantPause = JEU_MENU;
    if (dossier == NULL) {
        copierTexte(erreur, tailleErreur, "Paramètre absent.");
        return 0;
    }
    /* un dossier tronque designerait un autre dossier : on refuse plutot que de couper */
    if (strlen(dossier) >= sizeof jeu->dossier) {
        copierTexte(erreur, tailleErreur, "Nom du dossier des données trop long.");
        return 0;
    }
    copierTexte(jeu->dossier, sizeof jeu->dossier, dossier);
    /* une erreur de donnees doit se voir au lancement, pas au clic sur "Jouer" */
    if (!jeuChargerDonnees(jeu->dossier, &monde, &pnjs, &nbPnj, erreur, tailleErreur)) {
        return 0;
    }
    mondeLiberer(monde);
    pnjLiberer(pnjs);
    if (!jeuAllouerChemin(jeu)) {
        copierTexte(erreur, tailleErreur, "Mémoire insuffisante.");
        return 0;
    }
    return 1;
}

void jeuLiberer(Jeu *jeu) {
    if (jeu == NULL) {
        return;
    }
    mondeLiberer(jeu->monde);
    jeu->monde = NULL;
    pnjLiberer(jeu->pnjs);
    jeu->pnjs = NULL;
    jeu->nbPnj = 0;
    free(jeu->chemin);
    jeu->chemin = NULL;
    jeu->longueurChemin = 0;
}

int jeuNouvellePartie(Jeu *jeu) {
    Monde *monde = NULL;
    Pnj *pnjs = NULL;
    int nbPnj = 0;
    char erreur[MAX_TEXTE];

    if (jeu == NULL) {
        return 0;
    }
    copierTexte(erreur, sizeof erreur, "Mémoire insuffisante.");
    if (!jeuAllouerChemin(jeu)
        || !jeuChargerDonnees(jeu->dossier, &monde, &pnjs, &nbPnj, erreur, sizeof erreur)) {
        /* la cause s'affiche dans le menu, qui reste ouvert */
        jeu->etat = JEU_MENU;
        jeuAfficherMessage(jeu, erreur);
        return 0;
    }
    /* les fouilles et les PNJ repartent de zero : on remplace tout le monde par une copie neuve */
    mondeLiberer(jeu->monde);
    pnjLiberer(jeu->pnjs);
    jeu->monde = monde;
    jeu->pnjs = pnjs;
    jeu->nbPnj = nbPnj;
    jeuRemettreAZeroPartie(jeu);
    jeu->etat = JEU_PRESENTATION;
    return 1;
}

void jeuAfficherMessage(Jeu *jeu, const char *texte) {
    if (jeu == NULL) {
        return;
    }
    if (texte == NULL) {
        jeu->message[0] = '\0';
        jeu->dureeMessage = 0.0;
        return;
    }
    /* recopier le message sur lui-meme serait une copie qui se chevauche */
    if (texte != jeu->message) {
        copierTexte(jeu->message, sizeof jeu->message, texte);
    }
    jeu->dureeMessage = DUREE_MESSAGE_S;
}

int jeuDoitQuitter(const Jeu *jeu) {
    return jeu != NULL && jeu->etat == JEU_QUITTER;
}

/* ---------------------------------------------------------------- un tour de boucle */

/*
 * 3.1.5 : le compte a rebours continue pendant les dialogues, l'inventaire et les duels. Avec lui
 * vieillissent le delai neutre des PNJ (3.5.2), la boisson (3.4.3) et le message a l'ecran.
 */
static void jeuFaireVieillir(Jeu *jeu, double dt) {
    tempsMettreAJour(&jeu->chrono, dt);
    pnjMettreAJour(jeu->pnjs, jeu->nbPnj, dt);
    joueurMettreAJourBonus(&jeu->joueur, dt);
    if (jeu->message[0] != '\0') {
        jeu->dureeMessage -= dt;
        if (!(jeu->dureeMessage > JEU_TOLERANCE_DUREE_S)) {
            jeuAfficherMessage(jeu, NULL);
        }
    }
    jeu->sons[SON_ALERTE] = tempsSignalSonore(&jeu->chrono);
}

/*
 * 3.1.4 : le temps a 0 donne la defaite. 3.5.6 : en plein duel, la manche en cours (choix puis revelation)
 * se termine d'abord. Retourne 1 si la defaite vient d'etre prononcee.
 */
static int jeuVerifierDefaite(Jeu *jeu) {
    int mancheEnCours = jeu->etat == JEU_DUEL
                        && (jeu->duel.etat == D_CHOIX || jeu->duel.etat == D_REVELATION);

    if (!jeuPartieEnCours(jeu->etat) || !tempsEstEcoule(&jeu->chrono) || mancheEnCours) {
        return 0;
    }
    jeu->etat = JEU_DEFAITE;
    jeu->pnjDuel = -1;
    return 1;
}

static void jeuAiguiller(Jeu *jeu, const EtatEntrees *e) {
    switch (jeu->etat) {
    case JEU_MENU:
        jeuMajMenu(jeu, e);
        break;
    case JEU_PRESENTATION:
        jeuMajPresentation(jeu, e);
        break;
    case JEU_EXPLORATION:
        jeuMajExploration(jeu, e);
        break;
    case JEU_INVENTAIRE:
        jeuMajInventaire(jeu, e);
        break;
    case JEU_DIALOGUE:
        jeuMajDialogue(jeu, e);
        break;
    case JEU_DUEL:
        jeuMajDuel(jeu, e);
        break;
    case JEU_PORTE:
        jeuMajPorte(jeu);
        break;
    case JEU_PAUSE:
        jeuMajPause(jeu, e);
        break;
    case JEU_VICTOIRE:
    case JEU_DEFAITE:
        jeuMajFinDePartie(jeu, e);
        break;
    default:
        break;   /* JEU_QUITTER, ou valeur inconnue : rien a faire */
    }
}

/* Le tour lui-meme, sans les sons deduits : temps, defaite, etat courant. */
static void jeuJouerTour(Jeu *jeu, const EtatEntrees *e) {
    /* 3.1.5, 3.6.5 : ni en presentation (decompte pas commence) ni en pause (tout est fige) */
    if (jeuPartieEnCours(jeu->etat)) {
        jeuFaireVieillir(jeu, PAS_DE_TEMPS);
        if (jeuVerifierDefaite(jeu)) {
            return;
        }
    }
    jeuAiguiller(jeu, e);
    /* une variation (fuite, malus) ou la fin d'une manche peut prononcer la defaite pendant ce tour */
    jeuVerifierDefaite(jeu);
}

/* ---------------------------------------------------------------- les sons deduits du tour (jeu.h) */

/* Photographie du debut du tour : ce qu'il faut comparer a la fin pour savoir ce qui a change. */
typedef struct {
    EtatJeu etat;
    int argent;
    long long nbObjets;          /* long long : la somme de NB_CASES_CURSEUR piles ne peut pas deborder */
    int aCarte;
    ModeDeplacement mode;
    EtatDuel etatDuel;
    EcranMenu ecranMenu;
    int volumeMusique;
    int volumeEffets;
    EtatDialogue etatDialogue;
    int selectionMenu;
    int curseurInventaire;
    int selectionDialogue;
    int selectionListe;
    int selectionDuel;
} PhotoTour;

/* Nombre total d'objets des cases de l'inventaire, grille et barre rapide (une pile abimee compte 0). */
static long long jeuCompterObjets(const Inventaire *inv) {
    long long total = 0;
    int i;

    for (i = 0; i < NB_CASES; i++) {
        if (inv->cases[i].type != OBJET_AUCUN && inv->cases[i].quantite > 0) {
            total += inv->cases[i].quantite;
        }
    }
    for (i = 0; i < NB_RAPIDES; i++) {
        if (inv->rapide[i].type != OBJET_AUCUN && inv->rapide[i].quantite > 0) {
            total += inv->rapide[i].quantite;
        }
    }
    return total;
}

static PhotoTour jeuPhotographier(const Jeu *jeu) {
    PhotoTour photo;

    photo.etat = jeu->etat;
    photo.argent = jeu->inventaire.argent;
    photo.nbObjets = jeuCompterObjets(&jeu->inventaire);
    photo.aCarte = jeu->inventaire.aCarteEtudiante;
    photo.mode = jeu->joueur.mode;
    photo.etatDuel = jeu->duel.etat;
    photo.ecranMenu = jeu->menu.ecran;
    photo.volumeMusique = jeu->menu.volumeMusique;
    photo.volumeEffets = jeu->menu.volumeEffets;
    photo.etatDialogue = jeu->dialogue.etat;
    photo.selectionMenu = jeu->menu.selection;
    photo.curseurInventaire = jeu->curseurInventaire;
    photo.selectionDialogue = jeu->dialogue.selection;
    photo.selectionListe = jeu->dialogue.selectionListe;
    photo.selectionDuel = jeu->duel.selection;
    return photo;
}

/* 1 si l'etat n'etait pas `etat` au debut du tour et l'est a la fin. */
static int jeuEtatVientDeDevenir(const Jeu *jeu, const PhotoTour *avant, EtatJeu etat) {
    return avant->etat != etat && jeu->etat == etat;
}

/* Dialogue : la selection des choix ou la ligne de la liste a change, l'etat du dialogue restant le meme. */
static int jeuSelectionDialogueAChange(const Dialogue *d, const PhotoTour *avant) {
    if (d->etat != avant->etatDialogue) {
        return 0;
    }
    if (d->etat == DLG_CHOIX) {
        return d->selection != avant->selectionDialogue;
    }
    if (d->etat == DLG_ACHAT || d->etat == DLG_VENTE) {
        return d->selectionListe != avant->selectionListe;
    }
    return 0;
}

/* La selection propre a l'etat a change, l'etat du jeu restant le meme (SON_CURSEUR). */
static int jeuSelectionAChange(const Jeu *jeu, const PhotoTour *avant) {
    if (jeu->etat != avant->etat) {
        return 0;
    }
    switch (jeu->etat) {
    case JEU_MENU:
    case JEU_PAUSE:
        return jeu->menu.ecran == avant->ecranMenu && jeu->menu.selection != avant->selectionMenu;
    case JEU_INVENTAIRE:
        return jeu->curseurInventaire != avant->curseurInventaire;
    case JEU_DIALOGUE:
        return jeuSelectionDialogueAChange(&jeu->dialogue, avant);
    case JEU_DUEL:
        /* seulement pendant D_CHOIX : du debut a la fin du tour, le duel y est reste */
        return avant->etatDuel == D_CHOIX && jeu->duel.etat == D_CHOIX
               && jeu->duel.selection != avant->selectionDuel;
    default:
        return 0;
    }
}

/*
 * Un clic de souris a valide une entree du menu : un clic qui n'a rien change (hors des entrees, ou un
 * volume deja a sa borne) n'a rien valide.
 */
static int jeuClicAValide(const Jeu *jeu, const PhotoTour *avant, const EtatEntrees *e) {
    if (!e->sourisClic || (avant->etat != JEU_MENU && avant->etat != JEU_PAUSE)) {
        return 0;
    }
    return jeu->etat != avant->etat || jeu->menu.ecran != avant->ecranMenu
           || jeu->menu.volumeMusique != avant->volumeMusique || jeu->menu.volumeEffets != avant->volumeEffets;
}

/*
 * Les sons du menu : SON_VALIDER et SON_ANNULER (la touche compte selon l'etat du debut), puis SON_CURSEUR,
 * jamais avec eux : une seule action, un seul son.
 */
static void jeuSonsTouches(Jeu *jeu, const PhotoTour *avant, const EtatEntrees *e) {
    EtatJeu debut = avant->etat;
    int valider = (e->appuyee[ACT_INTERAGIR]
                   && (debut == JEU_MENU || debut == JEU_PAUSE || debut == JEU_PRESENTATION
                       || debut == JEU_INVENTAIRE || debut == JEU_DIALOGUE || debut == JEU_VICTOIRE
                       || debut == JEU_DEFAITE))
                  || jeuClicAValide(jeu, avant, e);
    int annuler = e->appuyee[ACT_ANNULER]
                  && (debut == JEU_MENU || debut == JEU_PAUSE || debut == JEU_INVENTAIRE || debut == JEU_DIALOGUE);

    jeu->sons[SON_VALIDER] = valider;
    jeu->sons[SON_ANNULER] = annuler;
    jeu->sons[SON_CURSEUR] = !valider && !annuler && jeuSelectionAChange(jeu, avant);
}

/*
 * SON_REFUS dans un dialogue : une action (ACT_INTERAGIR hors DLG_MESSAGE, dont la touche ne fait que
 * fermer le message) a obtenu un refus du PNJ, le dialogue etant ouvert au debut et a la fin du tour.
 */
static void jeuSonRefusDialogue(Jeu *jeu, const PhotoTour *avant, const EtatEntrees *e) {
    if (avant->etat == JEU_DIALOGUE && jeu->etat == JEU_DIALOGUE && e->appuyee[ACT_INTERAGIR]
        && avant->etatDialogue != DLG_MESSAGE && dialogueMessageEstRefus(&jeu->dialogue)) {
        jeu->sons[SON_REFUS] = 1;
    }
}

/* Resultat de la manche qui vient d'etre resolue (une fois par manche : au passage en D_RESOLUTION). */
static void jeuSonsManche(Jeu *jeu, const PhotoTour *avant) {
    if (avant->etat != JEU_DUEL || avant->etatDuel == D_RESOLUTION || jeu->duel.etat != D_RESOLUTION) {
        return;
    }
    jeu->sons[SON_DUEL_GAGNE] = jeu->duel.resultatManche == RESULTAT_VICTOIRE_JOUEUR;
    jeu->sons[SON_DUEL_PERDU] = jeu->duel.resultatManche == RESULTAT_VICTOIRE_PNJ;
    jeu->sons[SON_DUEL_EGALITE] = jeu->duel.resultatManche == RESULTAT_EGALITE;
}

/*
 * Velo, argent, objets, carte. Seulement si la partie etait en cours au debut du tour : depuis le menu,
 * "Jouer" remplace la partie precedente par une neuve, et comparer les deux donnerait de faux sons (un
 * joueur reste a velo qui "descendrait", un argent remis a 0 qui serait un "achat").
 */
static void jeuSonsPartie(Jeu *jeu, const PhotoTour *avant) {
    if (!jeuPartieEnCours(avant->etat)) {
        return;
    }
    jeu->sons[SON_VELO] = jeu->joueur.mode != avant->mode;
    jeu->sons[SON_PIECE] = jeu->inventaire.argent > avant->argent;
    /* une mise perdue en duel se signale par SON_DUEL_PERDU, pas par un achat */
    jeu->sons[SON_ACHAT] = jeu->inventaire.argent < avant->argent && avant->etat != JEU_DUEL;
    jeu->sons[SON_OBJET] = jeuCompterObjets(&jeu->inventaire) > avant->nbObjets
                           || (!avant->aCarte && jeu->inventaire.aCarteEtudiante);
}

/*
 * Remplit `sons` en comparant la fin du tour a son debut (contrat "LES SONS" de jeu.h). SON_ALERTE,
 * SON_FOUILLE et les refus affiches par l'exploration ont deja ete demandes pendant le tour, la ou la chose
 * est arrivee ; le refus d'un PNJ se deduit ici, car le contrat le definit par l'etat du debut et de la fin.
 */
static void jeuDeduireSons(Jeu *jeu, const PhotoTour *avant, const EtatEntrees *e) {
    if (avant->etat == JEU_PAUSE) {
        /* en pause, seuls les sons du menu : reprendre un dialogue ou un duel ne le "commence" pas */
        jeuSonsTouches(jeu, avant, e);
        return;
    }
    jeuSonRefusDialogue(jeu, avant, e);
    jeu->sons[SON_VICTOIRE] = jeuEtatVientDeDevenir(jeu, avant, JEU_VICTOIRE);
    jeu->sons[SON_DEFAITE] = jeuEtatVientDeDevenir(jeu, avant, JEU_DEFAITE);
    jeu->sons[SON_PORTE] = jeuEtatVientDeDevenir(jeu, avant, JEU_PORTE);
    jeu->sons[SON_DIALOGUE] = jeuEtatVientDeDevenir(jeu, avant, JEU_DIALOGUE);
    jeu->sons[SON_DUEL_DEBUT] = jeuEtatVientDeDevenir(jeu, avant, JEU_DUEL);
    jeuSonsManche(jeu, avant);
    jeuSonsPartie(jeu, avant);
    jeuSonsTouches(jeu, avant, e);
}

void jeuMettreAJour(Jeu *jeu, const EtatEntrees *e) {
    PhotoTour avant;

    if (jeu == NULL) {
        return;
    }
    memset(jeu->sons, 0, sizeof jeu->sons);
    if (e == NULL) {
        return;
    }
    avant = jeuPhotographier(jeu);
    jeuJouerTour(jeu, e);
    jeuDeduireSons(jeu, &avant, e);
}
