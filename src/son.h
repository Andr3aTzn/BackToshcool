#ifndef SON_H
#define SON_H

#include <allegro5/allegro.h>
#include <allegro5/allegro_audio.h>

#include "jeu.h"

/*
 * Module son (3.1.5, 3.6.6) : les effets sonores et la musique de fond.
 * Le jeu dit ce qu'il faut jouer (tableau jeu->sons, rempli par jeuMettreAJour) ; ce module le joue, au
 * volume choisi dans le menu des options. Il ne decide de rien.
 * Fichiers : <dossier des donnees>/sons/<nom>.wav, fabriques par un script non livre (la liste est
 * dans sons/sons.txt). Le signal d'alerte du 3.1.5 fait exception : il est fabrique en memoire.
 * Le jeu doit rester jouable sans carte son et sans fichier : toutes les fonctions acceptent un module non
 * disponible, et un fichier absent rend seulement ce son-la muet.
 */

#define DOSSIER_SONS "sons"             /* sous-dossier du dossier des donnees */
#define SON_FREQUENCE_ALERTE 880.0f     /* hauteur du signal d'alerte, en hertz */
#define SON_DUREE_ALERTE 0.12f          /* duree du signal d'alerte, en secondes */

typedef struct {
    int disponible;                     /* 0 si l'audio n'a pas pu etre installe */
    ALLEGRO_SAMPLE *effets[NB_SONS];    /* un son par valeur de l'enumeration Son ; NULL si absent ;
                                           effets[SON_ALERTE] est le signal fabrique en memoire */
    ALLEGRO_SAMPLE *musique;            /* la boucle de fond ; NULL si absente */
    ALLEGRO_SAMPLE_INSTANCE *voix;      /* la voix qui joue la musique en boucle ; NULL si absente */
    unsigned int positionMusique;       /* ou reprendre la musique apres une pause, en echantillons */
} Sons;

/*
 * Nom du fichier d'un son, sans dossier ni extension : SON_CURSEUR -> "curseur", SON_DUEL_GAGNE ->
 * "duel_gagne"... (les noms de sons/sons.txt). SON_ALERTE et toute valeur hors de l'enumeration -> "".
 */
const char *sonNomFichier(Son son);

/*
 * Installe l'audio d'Allegro (al_install_audio, al_init_acodec_addon, al_reserve_samples), fabrique en
 * memoire le signal d'alerte (une sinusoide de SON_FREQUENCE_ALERTE pendant SON_DUREE_ALERTE, dont le
 * volume decroit jusqu'a 0 : pas de claquement), puis lit dans <dossier>/DOSSIER_SONS/ un fichier par son
 * (sonNomFichier) et musique.wav, qu'il prepare pour une lecture en boucle.
 * Retourne 1 si l'audio est installe, meme s'il manque des fichiers ; 0 sinon (disponible = 0, tout a NULL).
 * `dossier` NULL : seul le signal d'alerte existe.
 */
int sonCharger(Sons *s, const char *dossier);

/*
 * A appeler une fois par tour, apres jeuMettreAJour.
 * Effets : joue une fois chaque son demande (jeu->sons[k] != 0) au volume jeu->menu.volumeEffets /
 * VOLUME_MAX (3.6.6). Volume 0, son absent ou module indisponible : ne joue rien.
 * Musique : elle joue en boucle pendant la partie (JEU_EXPLORATION, JEU_INVENTAIRE, JEU_DIALOGUE, JEU_DUEL,
 * JEU_PORTE), au volume jeu->menu.volumeMusique / VOLUME_MAX, regle a chaque tour (un volume change dans
 * les options de la pause s'entend des la reprise). Elle est SUSPENDUE en JEU_PAUSE, et quand le volume de
 * la musique vaut 0 pendant la partie : au premier tour de la suspension, sa position est memorisee dans
 * positionMusique (al_get_sample_instance_position) avant de l'arreter, car Allegro remet une voix arretee
 * au debut ; a la reprise, elle repart de positionMusique (al_set_sample_instance_position). Dans tous les
 * autres etats (menu, presentation, victoire, defaite) elle est ARRETEE, positionMusique = 0 : la partie
 * suivante la reprend du debut.
 */
void sonJouerTour(Sons *s, const Jeu *jeu);

/* Libere les sons, la musique, et desinstalle l'audio. Peut etre appelee meme si sonCharger a echoue. */
void sonLiberer(Sons *s);

#endif
