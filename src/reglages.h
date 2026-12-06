#ifndef REGLAGES_H
#define REGLAGES_H

/*
 * Tous les reglages de jeu, a un seul endroit.
 * Chaque valeur cite la section du document de conception d'ou elle vient.
 * "P.." renvoie a specification/points-en-attente.md : valeur provisoire, non validee.
 */

/* --- Temps (3.1.5) --- */
#define DUREE_PARTIE_S 480.0            /* 8 minutes */
#define SEUIL_ALERTE_VISUELLE_S 60      /* sous 60 s : horloge rouge qui clignote */
#define SEUIL_ALERTE_SONORE_S 10        /* sous 10 s : un signal sonore chaque seconde */
#define DUREE_AFFICHAGE_VARIATION_S 2.0 /* affichage de "-15 s" a cote de l'horloge (duree non precisee) */

/* --- Deplacement (3.2.2, 3.6.3) --- */
/* 3.2.2 donne 3 et 6 tuiles par seconde ; l'equipe a demande un personnage plus rapide (P59) : les deux
 * vitesses sont doublees, et le velo reste deux fois plus rapide qu'a pied. */
#define VITESSE_PIED 6.0                /* tuiles par seconde */
#define VITESSE_VELO 12.0               /* tuiles par seconde */
#define ZONE_MORTE_STICK 0.15           /* 15 % (P22) */
#define SEUIL_STICK_MENU 0.5            /* inclinaison a partir de laquelle le stick navigue dans un menu */

/* --- Velo (3.2.2) --- */
#define PRIX_VELO_DEFAUT 15             /* "ex. 15 pieces" ; le prix reel est lu dans les donnees */

/* --- Interactions (3.4.1) --- */
#define PORTEE_INTERACTION 1.0          /* "a moins de 1 tuile" */
#define COSINUS_REGARD 0.5              /* cone de 60 degres autour du regard (P25) */
#define DUREE_FOUILLE_S 2.0
#define DUREE_FONDU_PORTE_S 0.3

/* --- Inventaire (3.4.2, annexe 5.1) --- */
#define NB_CASES 12                     /* grille 4 x 3 */
#define NB_COLONNES_INVENTAIRE 4
#define NB_RAPIDES 5                    /* barre d'acces rapide */
#define LIMITE_PILE 9                   /* "ex. 9" */

/* --- Objets (3.4.3) --- */
#define BONUS_BOISSON 0.10              /* +10 % de vitesse */
#define DUREE_BOISSON_S 30.0

/* --- PNJ et dialogue (3.4.3, 3.5.2) --- */
#define MAX_PHRASES_SANS_CHOIX 3        /* jamais plus de 3 phrases d'affilee sans choix */
#define PORTEE_DEFI 1.5                 /* defi volontaire : a moins de 1,5 tuile */
#define RAYON_VISION_RIVAL 4.0          /* defi impose : rayon de vision de 4 tuiles */
#define DUREE_NEUTRE_PNJ_S 60.0         /* un PNJ vaincu est neutre 60 secondes de jeu */

/* --- Duel (3.5) --- */
#define MANCHES_POUR_GAGNER 2           /* meilleur des 3 manches */
#define DUREE_CHOIX_DUEL_S 5            /* 5 secondes pour choisir */
#define DUREE_REVELATION_S 1            /* animation de 1 seconde */
#define DUREE_RESULTAT_S 1              /* affichage de "Gagne !" (P18) */
#define PROBA_COUP_FAVORI 50            /* profil BIAISE : coup favori 50 % du temps (P7) */
#define PROBA_REACTIF 60                /* profil REACTIF : 60 % du temps */
#define EGALITES_AVANT_COUP_IMPOSE 3    /* 3.5.7 : apres 3 egalites de suite, le coup du PNJ est impose */
#define DELAI_RECALCUL_ROUTE_S 1.0      /* route du plan : au plus un nouveau calcul par seconde hors route */
#define MALUS_DEFAITE_S 15.0            /* enjeu "malus de temps" (P14) */
#define MALUS_FUITE_S 5.0               /* fuite : 5 secondes perdues */

/* --- Affichage (P20) --- */
#define TAILLE_TUILE 16                 /* pixels : une section de 80 tuiles fait la largeur de l'ecran (P55) */

#endif
