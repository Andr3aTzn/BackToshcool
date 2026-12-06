#include <stdio.h>
#include <string.h>

#include <allegro5/allegro.h>
#include <allegro5/allegro_font.h>
#include <allegro5/allegro_image.h>
#include <allegro5/allegro_primitives.h>

#include "affichage.h"
#include "constantes.h"
#include "entrees.h"
#include "jeu.h"
#include "son.h"
#include "utilitaires.h"

/*
 * Le programme : il initialise Allegro, ouvre la fenetre de LARGEUR_ECRAN x HAUTEUR_ECRAN, puis fait
 * tourner la boucle de jeu du glossaire ("a chaque image, lit les entrees, met a jour l'etat du jeu et
 * redessine l'ecran"), cadencee par un minuteur Allegro a FPS images par seconde (objectif technique :
 * "affichage stable a frequence fixe"). Toute la logique est dans jeu.c ; ce fichier ne fait que relier
 * les entrees, le jeu, l'affichage et le son.
 */

#define TITRE_FENETRE "BackToSchool"
#define DOSSIER_DONNEES "donnees"
#define FICHIER_TEMOIN "monde.txt"      /* sa presence signale un dossier de donnees */

typedef struct {
    ALLEGRO_DISPLAY *fenetre;
    ALLEGRO_TIMER *minuteur;
    ALLEGRO_EVENT_QUEUE *file;
    Ressources ressources;
    Sons sons;
    EtatEntrees entrees;
    Jeu jeu;
    int fenetreFermee;      /* 1 quand le joueur a ferme la fenetre */
} Programme;

/* Un echec d'initialisation : al_show_native_message_box n'est pas disponible, le message va sur stderr. */
static int mainEchec(const char *quoi, const char *detail) {
    fprintf(stderr, "BackToSchool ne peut pas démarrer : %s%s%s\n", quoi, detail[0] != '\0' ? " : " : "",
            detail);
    return 0;
}

/* Allegro et ses modules : clavier, souris, manette (3.6), polices, formes et images (planches, P3). */
static int mainInitialiserAllegro(void) {
    if (!al_init()) {
        return mainEchec("Allegro n'a pas pu s'initialiser", "");
    }
    if (!al_install_keyboard()) {
        return mainEchec("le clavier n'a pas pu être installé", "");
    }
    if (!al_install_mouse()) {
        return mainEchec("la souris n'a pas pu être installée", "");
    }
    if (!al_install_joystick()) {
        return mainEchec("la gestion des manettes n'a pas pu être installée", "");
    }
    /* en Allegro 5.0 (la version de l'equipe), al_init_font_addon ne rend rien : elle ne peut pas echouer */
    al_init_font_addon();
    if (!al_init_primitives_addon()) {
        return mainEchec("le module de dessin n'a pas pu s'initialiser", "");
    }
    if (!al_init_image_addon()) {
        return mainEchec("le module des images n'a pas pu s'initialiser", "");
    }
    return 1;
}

/*
 * Dossier des donnees (P52) : d'abord "donnees" a cote de l'executable (la ou CMake le copie), sinon
 * "donnees" dans le dossier courant (lancement depuis la racine du projet). Dans le premier cas, le
 * programme se place dans le dossier de l'executable. Les lecteurs (fopen) ne recoivent ainsi que le
 * chemin RELATIF "donnees" : sous Windows, fopen ne comprend pas les chemins UTF-8 que donne Allegro, et
 * un dossier accentue (prenom dans C:/Users/...) rendrait les donnees illisibles. Si aucun dossier ne
 * convient, jeuInitialiser dira quel fichier manque.
 */
static void mainChoisirDossier(char *dossier, size_t taille) {
    ALLEGRO_PATH *executable = al_get_standard_path(ALLEGRO_RESOURCES_PATH);
    ALLEGRO_PATH *temoin = executable != NULL ? al_clone_path(executable) : NULL;

    if (temoin != NULL) {
        al_append_path_component(temoin, DOSSIER_DONNEES);
        al_set_path_filename(temoin, FICHIER_TEMOIN);
        /* al_change_directory convertit lui-meme le chemin UTF-8 ; s'il echoue, le dossier courant reste */
        if (al_filename_exists(al_path_cstr(temoin, ALLEGRO_NATIVE_PATH_SEP))) {
            (void)al_change_directory(al_path_cstr(executable, ALLEGRO_NATIVE_PATH_SEP));
        }
        al_destroy_path(temoin);
    }
    if (executable != NULL) {
        al_destroy_path(executable);
    }
    copierTexte(dossier, taille, DOSSIER_DONNEES);
}

/* Fenetre, minuteur a 1/FPS s (glossaire : "Timer"), file d'evenements, police et images, son. */
static int mainCreerFenetre(Programme *p, const char *dossier) {
    char erreur[MAX_TEXTE];

    p->fenetre = al_create_display(LARGEUR_ECRAN, HAUTEUR_ECRAN);
    if (p->fenetre == NULL) {
        return mainEchec("la fenêtre n'a pas pu être créée", "");
    }
    al_set_window_title(p->fenetre, TITRE_FENETRE);
    p->minuteur = al_create_timer(PAS_DE_TEMPS);
    if (p->minuteur == NULL) {
        return mainEchec("le minuteur n'a pas pu être créé", "");
    }
    p->file = al_create_event_queue();
    if (p->file == NULL) {
        return mainEchec("la file d'événements n'a pas pu être créée", "");
    }
    if (!affichageCharger(&p->ressources, dossier, erreur, sizeof erreur)) {
        return mainEchec("images du jeu illisibles", erreur);
    }
    /* son.h : le jeu reste jouable sans carte son, ce n'est donc pas un echec */
    if (!sonCharger(&p->sons, dossier)) {
        fprintf(stderr, "BackToSchool : son indisponible, le jeu continue sans son.\n");
    }
    al_register_event_source(p->file, al_get_display_event_source(p->fenetre));
    al_register_event_source(p->file, al_get_timer_event_source(p->minuteur));
    al_register_event_source(p->file, al_get_keyboard_event_source());
    al_register_event_source(p->file, al_get_mouse_event_source());
    al_register_event_source(p->file, al_get_joystick_event_source());
    return 1;
}

/* Tout ce qui precede la boucle. Les donnees sont lues avant d'ouvrir la fenetre : une erreur se voit tout de suite. */
static int mainOuvrir(Programme *p) {
    char dossier[TAILLE_DOSSIER];
    char erreur[MAX_TEXTE];

    if (!mainInitialiserAllegro()) {
        return 0;
    }
    mainChoisirDossier(dossier, sizeof dossier);
    if (!jeuInitialiser(&p->jeu, dossier, erreur, sizeof erreur)) {
        return mainEchec("données du jeu illisibles", erreur);
    }
    entreesInitialiser(&p->entrees);
    return mainCreerFenetre(p, dossier);
}

/* Libere tout ce qui a ete cree, dans l'ordre inverse de mainOuvrir ; chaque champ encore nul est ignore. */
static void mainFermer(Programme *p) {
    sonLiberer(&p->sons);
    /* la police est une image liee a la fenetre : elle est detruite avant elle */
    affichageLiberer(&p->ressources);
    if (p->file != NULL) {
        al_destroy_event_queue(p->file);
    }
    if (p->minuteur != NULL) {
        al_destroy_timer(p->minuteur);
    }
    if (p->fenetre != NULL) {
        al_destroy_display(p->fenetre);
    }
    jeuLiberer(&p->jeu);
}

/* ---------------------------------------------------------------- la boucle de jeu (glossaire) */

/* Un tic du minuteur : entrees du tour (3.6.4 : le tableau d'etats), logique, son, fin de tour des entrees. */
static void mainJouerTour(Programme *p) {
    entreesPreparerTour(&p->entrees);
    jeuMettreAJour(&p->jeu, &p->entrees);
    sonJouerTour(&p->sons, &p->jeu);
    entreesFinTour(&p->entrees);
}

/* Tout evenement passe d'abord par le module entrees. Retourne 1 si un tour de jeu a ete joue. */
static int mainTraiterEvenement(Programme *p, const ALLEGRO_EVENT *evenement) {
    entreesTraiterEvenement(&p->entrees, evenement);
    switch (evenement->type) {
    case ALLEGRO_EVENT_DISPLAY_CLOSE:
        p->fenetreFermee = 1;
        return 0;
    case ALLEGRO_EVENT_DISPLAY_SWITCH_OUT:
        /* une touche relachee hors de la fenetre ne serait jamais vue : rien ne doit rester enfonce */
        entreesRelacherTout(&p->entrees);
        return 0;
    case ALLEGRO_EVENT_TIMER:
        mainJouerTour(p);
        return 1;
    default:
        return 0;
    }
}

/*
 * La logique tourne a chaque tic, l'image n'est redessinee que quand la file est vide : si la machine
 * prend du retard, les tours en attente sont rattrapes d'abord, et le jeu garde sa vitesse.
 */
static void mainBoucle(Programme *p) {
    ALLEGRO_EVENT evenement;
    int aRedessiner = 1;

    al_start_timer(p->minuteur);
    while (!p->fenetreFermee && !jeuDoitQuitter(&p->jeu)) {
        al_wait_for_event(p->file, &evenement);
        if (mainTraiterEvenement(p, &evenement)) {
            aRedessiner = 1;
        }
        if (aRedessiner && al_is_event_queue_empty(p->file)) {
            affichageDessiner(&p->ressources, &p->jeu, &p->entrees);
            al_flip_display();
            aRedessiner = 0;
        }
    }
}

int main(void) {
    Programme programme;
    int ok;

    /* tout a zero, pointeurs a NULL : mainFermer peut ainsi etre appelee apres n'importe quel echec */
    memset(&programme, 0, sizeof programme);
    programme.fenetre = NULL;
    programme.minuteur = NULL;
    programme.file = NULL;
    programme.ressources.police = NULL;
    ok = mainOuvrir(&programme);
    if (ok) {
        mainBoucle(&programme);
    }
    mainFermer(&programme);
    /*
     * Allegro est ferme ici, pas seulement par atexit : avec la bibliotheque C msvcrt (MinGW 32 bits,
     * comme les binaires officiels de la 5.0.10), exit() garde un verrou pendant les fonctions atexit ; si
     * la 5.0 lit les PNG par GDI+, le fil de fond de GDI+ qui finit de demarrer attend ce verrou, quand
     * GdiplusShutdown attend ce fil : sans donnees, le programme restait bloque au lieu de se fermer.
     * Appeler al_uninstall_system deux fois est permis : celui d'atexit ne fait alors plus rien.
     */
    al_uninstall_system();
    return ok ? 0 : 1;
}
