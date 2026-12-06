#include <stdio.h>

#include "jeu.h"
#include "jeu_interne.h"
#include "utilitaires.h"

/*
 * Les etats de la partie autres que l'exploration : menus, presentation, inventaire complet, dialogue,
 * duel et ses consequences (3.5.5 a 3.5.7), porte, pause (3.6.5), victoire et defaite.
 */

/* ---------------------------------------------------------------- menus et ecrans simples */

void jeuMajMenu(Jeu *jeu, const EtatEntrees *e) {
    switch (menuMettreAJour(&jeu->menu, e)) {
    case MENU_JOUER:
        /* en cas d'echec, jeuNouvellePartie affiche la cause et laisse le menu ouvert */
        jeuNouvellePartie(jeu);
        break;
    case MENU_QUITTER_JEU:
        jeu->etat = JEU_QUITTER;
        break;
    default:
        break;
    }
}

/* P32 : la touche d'interaction ferme l'ecran de presentation, et le decompte demarre (3.1.5). */
void jeuMajPresentation(Jeu *jeu, const EtatEntrees *e) {
    if (e->appuyee[ACT_INTERAGIR]) {
        tempsDemarrer(&jeu->chrono);
        jeu->etat = JEU_EXPLORATION;
    }
}

/* Quitter la partie ou fermer l'ecran de fin : retour au menu principal. */
static void jeuRetourMenuPrincipal(Jeu *jeu) {
    menuOuvrir(&jeu->menu, ECRAN_PRINCIPAL);
    jeu->etat = JEU_MENU;
}

void jeuMajPause(Jeu *jeu, const EtatEntrees *e) {
    switch (menuMettreAJour(&jeu->menu, e)) {
    case MENU_REPRENDRE:
        tempsMettreEnPause(&jeu->chrono, 0);
        /* un etat memorise abime ne doit pas laisser le jeu coince hors de la partie */
        jeu->etat = jeuPartieEnCours(jeu->etatAvantPause) ? jeu->etatAvantPause : JEU_EXPLORATION;
        break;
    case MENU_QUITTER_PARTIE:
        jeuRetourMenuPrincipal(jeu);
        break;
    default:
        break;
    }
}

void jeuMajFinDePartie(Jeu *jeu, const EtatEntrees *e) {
    if (e->appuyee[ACT_INTERAGIR]) {
        jeuRetourMenuPrincipal(jeu);
    }
}

/* 3.4.1 : fondu de 0,3 s ; le joueur change de section a la moitie du fondu. Aucune touche n'agit. */
void jeuMajPorte(Jeu *jeu) {
    jeu->fonduRestant -= PAS_DE_TEMPS;
    /* ecrit en negation pour qu'une duree abimee (NaN) termine aussi le passage */
    if (!jeu->porteFranchie && !(jeu->fonduRestant > DUREE_FONDU_PORTE_S / 2.0 + JEU_TOLERANCE_DUREE_S)) {
        joueurPlacer(&jeu->joueur, jeu->porteSection, jeu->porteX, jeu->porteY);
        jeu->porteFranchie = 1;
    }
    if (!(jeu->fonduRestant > JEU_TOLERANCE_DUREE_S)) {
        jeu->fonduRestant = 0.0;
        jeu->etat = JEU_EXPLORATION;
    }
}

/* ---------------------------------------------------------------- inventaire complet (3.4.2 b) */

/* Zone et indice de la case sous le curseur : 0 a 11 = grille, 12 a 16 = barre rapide. */
static void jeuZoneDuCurseur(int curseur, ZoneInventaire *zone, int *indice) {
    *zone = curseur < NB_CASES ? ZONE_CASES : ZONE_RAPIDE;
    *indice = curseur < NB_CASES ? curseur : curseur - NB_CASES;
}

/*
 * Deplace le curseur sans boucle : dans la grille de NB_COLONNES_INVENTAIRE colonnes, puis de sa derniere
 * ligne vers la barre rapide (meme colonne) et retour. Une fleche contre un bord ne fait rien.
 */
static int jeuDeplacerCurseur(int curseur, const EtatEntrees *e) {
    int nbLignes = NB_CASES / NB_COLONNES_INVENTAIRE;
    int colonne = curseur % NB_COLONNES_INVENTAIRE;
    int rapide = curseur - NB_CASES;

    if (curseur < NB_CASES) {
        if (e->appuyee[ACT_GAUCHE] && colonne > 0) {
            return curseur - 1;
        }
        if (e->appuyee[ACT_DROITE] && colonne < NB_COLONNES_INVENTAIRE - 1 && curseur + 1 < NB_CASES) {
            return curseur + 1;
        }
        if (e->appuyee[ACT_HAUT] && curseur >= NB_COLONNES_INVENTAIRE) {
            return curseur - NB_COLONNES_INVENTAIRE;
        }
        if (e->appuyee[ACT_BAS] && curseur / NB_COLONNES_INVENTAIRE < nbLignes - 1) {
            return curseur + NB_COLONNES_INVENTAIRE;
        }
        if (e->appuyee[ACT_BAS]) {
            return NB_CASES + bornerEntier(colonne, 0, NB_RAPIDES - 1);   /* derniere ligne -> barre rapide */
        }
        return curseur;
    }
    if (e->appuyee[ACT_GAUCHE] && rapide > 0) {
        return curseur - 1;
    }
    if (e->appuyee[ACT_DROITE] && rapide < NB_RAPIDES - 1) {
        return curseur + 1;
    }
    if (e->appuyee[ACT_HAUT]) {
        return (nbLignes - 1) * NB_COLONNES_INVENTAIRE + bornerEntier(rapide, 0, NB_COLONNES_INVENTAIRE - 1);
    }
    return curseur;
}

void jeuMajInventaire(Jeu *jeu, const EtatEntrees *e) {
    const Case *sousCurseur;
    ZoneInventaire zone;
    int indice;

    /* P8 : Echap ferme d'abord l'inventaire ; seul Start (pause sans annuler) ouvre la pause */
    if (e->appuyee[ACT_PAUSE] && !e->appuyee[ACT_ANNULER]) {
        jeuOuvrirPause(jeu);
        return;
    }
    jeu->curseurInventaire = bornerEntier(jeu->curseurInventaire, 0, NB_CASES_CURSEUR - 1);
    if (jeu->confirmationJeter) {
        /* curseur fige pendant la question : la case jetee est bien celle de "Jeter ... ?" */
        jeuZoneDuCurseur(jeu->curseurInventaire, &zone, &indice);
        if (e->appuyee[ACT_INTERAGIR]) {
            inventaireJeter(&jeu->inventaire, zone, indice);
            jeu->confirmationJeter = 0;
        } else if (e->appuyee[ACT_ANNULER]) {
            jeu->confirmationJeter = 0;
        } else if (e->appuyee[ACT_INVENTAIRE]) {
            jeu->confirmationJeter = 0;
            jeu->etat = JEU_EXPLORATION;
        }
        return;
    }
    jeu->curseurInventaire = jeuDeplacerCurseur(jeu->curseurInventaire, e);
    jeuZoneDuCurseur(jeu->curseurInventaire, &zone, &indice);
    sousCurseur = inventaireCase(&jeu->inventaire, zone, indice);
    /* P28 : on jette avec la touche d'interaction, apres confirmation ; la carte n'est dans aucune case */
    if (e->appuyee[ACT_INTERAGIR] && sousCurseur != NULL && sousCurseur->type != OBJET_AUCUN
        && !sousCurseur->verrouille) {
        jeu->confirmationJeter = 1;
    } else if (e->appuyee[ACT_ANNULER] || e->appuyee[ACT_INVENTAIRE]) {
        jeu->etat = JEU_EXPLORATION;
    }
}

/* ---------------------------------------------------------------- dialogue (3.4.3) */

void jeuMajDialogue(Jeu *jeu, const EtatEntrees *e) {
    /* P8 : Echap est d'abord traite par le dialogue (il le ferme ou revient en arriere) */
    if (e->appuyee[ACT_PAUSE] && !e->appuyee[ACT_ANNULER]) {
        jeuOuvrirPause(jeu);
        return;
    }
    switch (dialogueMettreAJour(&jeu->dialogue, jeu->pnjs, jeu->nbPnj, &jeu->inventaire, &jeu->journal, e)) {
    case DLG_TERMINE:
        jeu->etat = JEU_EXPLORATION;
        break;
    case DLG_DUEL:
        jeu->etat = JEU_EXPLORATION;   /* remplace par JEU_DUEL si le PNJ existe */
        jeuLancerDuel(jeu, jeu->dialogue.pnj);
        break;
    default:
        /* un dialogue deja ferme ne rend plus d'evenement : on ne reste pas coince dans cet etat */
        if (jeu->dialogue.etat == DLG_FERME) {
            jeu->etat = JEU_EXPLORATION;
        }
        break;
    }
}

/* ---------------------------------------------------------------- duel (3.5) */

void jeuLancerDuel(Jeu *jeu, int indicePnj) {
    const Pnj *p;

    if (jeu->pnjs == NULL || indicePnj < 0 || indicePnj >= jeu->nbPnj) {
        return;
    }
    p = &jeu->pnjs[indicePnj];
    jeu->pnjDuel = indicePnj;
    duelDemarrer(&jeu->duel, p->profil, p->coupFavori, p->enjeu);
    jeu->etat = JEU_DUEL;
}

/* 3.5.5, colonne "victoire du joueur" ; P30 : un objet gagne qui ne tient pas n'est pas recu. */
static void jeuDuelGagne(Jeu *jeu, Pnj *adversaire) {
    Enjeu enjeu = jeu->duel.enjeu;
    int mise = enjeu.valeur > 0 ? enjeu.valeur : 0;
    char texte[MAX_TEXTE];

    if (adversaire != NULL) {
        pnjMarquerVaincu(adversaire);   /* neutre 60 s ; rival a enjeu passage : passage libere */
    }
    copierTexte(texte, sizeof texte, "Gagné !");
    if (enjeu.type == ENJEU_ARGENT) {
        inventaireAjouterArgent(&jeu->inventaire, mise);
        snprintf(texte, sizeof texte, "Gagné ! +%d %s.", mise, jeuAccordPieces(mise));
    } else if (enjeu.type == ENJEU_OBJET) {
        switch (inventaireAjouter(&jeu->inventaire, enjeu.objet, 1)) {
        case AJOUT_OK:
            snprintf(texte, sizeof texte, "Gagné ! Vous recevez : %s.", objetNom(enjeu.objet));
            break;
        case AJOUT_INVENTAIRE_PLEIN:
            /* tournure sans participe : elle reste juste quel que soit le genre du nom de l'objet */
            snprintf(texte, sizeof texte, "Gagné ! Inventaire plein : impossible de recevoir %s.",
                     objetNom(enjeu.objet));
            break;
        default:
            break;   /* enjeu sans objet valable : rien a recevoir */
        }
    } else if (enjeu.type == ENJEU_PASSAGE) {
        copierTexte(texte, sizeof texte, "Gagné ! Le passage est libre.");
    }
    jeuAfficherMessage(jeu, texte);
}

/* 3.5.5, colonne "en cas de defaite" ; la carte etudiante n'est jamais perdue (3.2.1). */
static void jeuDuelPerdu(Jeu *jeu) {
    Enjeu enjeu = jeu->duel.enjeu;
    int mise = enjeu.valeur > 0 ? enjeu.valeur : 0;
    int avant = jeu->inventaire.argent;
    int perte;
    TypeObjet perdu;
    char texte[MAX_TEXTE];

    copierTexte(texte, sizeof texte, "Perdu !");
    if (enjeu.type == ENJEU_ARGENT) {
        inventaireAjouterArgent(&jeu->inventaire, -mise);   /* jamais sous 0 */
        perte = avant > jeu->inventaire.argent ? avant - jeu->inventaire.argent : 0;
        snprintf(texte, sizeof texte, "Perdu ! -%d %s.", perte, jeuAccordPieces(perte));
    } else if (enjeu.type == ENJEU_OBJET) {
        perdu = inventairePerdreObjetNonEssentiel(&jeu->inventaire);
        if (perdu != OBJET_AUCUN) {
            snprintf(texte, sizeof texte, "Perdu ! Vous perdez : %s.", objetNom(perdu));
        }
    } else if (enjeu.type == ENJEU_TEMPS) {
        tempsAppliquerVariation(&jeu->chrono, -MALUS_DEFAITE_S);
        snprintf(texte, sizeof texte, "Perdu ! -%.0f s.", MALUS_DEFAITE_S);
    } else if (enjeu.type == ENJEU_PASSAGE) {
        /* le rival bloque toujours : le joueur doit faire un detour */
        copierTexte(texte, sizeof texte, "Perdu ! Le passage reste bloqué.");
    }
    jeuAfficherMessage(jeu, texte);
}

/* D_FIN : applique l'issue (3.5.5, 3.5.7) puis retour a la carte. */
static void jeuTerminerDuel(Jeu *jeu) {
    Pnj *adversaire = NULL;

    if (jeu->pnjs != NULL && jeu->pnjDuel >= 0 && jeu->pnjDuel < jeu->nbPnj) {
        adversaire = &jeu->pnjs[jeu->pnjDuel];
    }
    switch (jeu->duel.issue) {
    case DUEL_VICTOIRE:
        jeuDuelGagne(jeu, adversaire);
        break;
    case DUEL_DEFAITE:
        jeuDuelPerdu(jeu);
        break;
    case DUEL_FUITE:
        /* 3.5.7 : 5 s perdues ; le rival reste hostile (il ne redefie qu'en revenant dans son rayon, P23) */
        tempsAppliquerVariation(&jeu->chrono, -MALUS_FUITE_S);
        break;
    default:
        break;
    }
    jeu->pnjDuel = -1;
    jeu->etat = JEU_EXPLORATION;
}

void jeuMajDuel(Jeu *jeu, const EtatEntrees *e) {
    /*
     * P8, 3.5.7 : a la mise, ACT_ANNULER fait fuir (Echap comme Retour) ; apres la mise elle n'a rien a
     * annuler, et Echap ouvre la pause par ACT_PAUSE. ACT_ANNULER seule n'ouvre jamais la pause.
     */
    int fuite = e->appuyee[ACT_ANNULER] && jeu->duel.etat == D_MISE;

    if (e->appuyee[ACT_PAUSE] && !fuite) {
        jeuOuvrirPause(jeu);
        return;
    }
    duelMettreAJour(&jeu->duel, e);
    if (jeu->duel.etat == D_FIN) {
        jeuTerminerDuel(jeu);
    }
}
