#include "son.h"

#include <math.h>
#include <stddef.h>
#include <stdio.h>

#include <allegro5/allegro_acodec.h>

#include "constantes.h"
#include "menus.h"

/*
 * Module son (3.1.5, 3.6.6). Seules les fonctions audio de la liste retenue pour Allegro 5.0.10 sont
 * utilisees : c'est la version de l'equipe (reponse de Constantin n. 5).
 */

/* Choix techniques du signal fabrique en memoire (aucune regle de jeu ici). */
#define SON_ECHANTILLONNAGE 44100       /* echantillons par seconde */
#define SON_AMPLITUDE 0.5               /* fraction de la valeur maximale d'un echantillon 16 bits */
#define SON_VALEUR_MAX 32767.0
/* une instance par son : un tour peut demander tous les sons, et chacun peut encore jouer au tour suivant */
#define SON_NB_INSTANCES NB_SONS
#define SON_FICHIER_MUSIQUE "musique"
#define SON_EXTENSION ".wav"
#define TAILLE_CHEMIN_SON (TAILLE_DOSSIER + 64)   /* <dossier>/sons/<nom>.wav : 64 couvre "/sons/" et le nom */

/* Les noms de sons/sons.txt, dans l'ordre de l'enumeration Son. Le signal d'alerte n'a pas de fichier. */
static const char *const NOMS_FICHIERS[NB_SONS] = {
    "",             /* SON_ALERTE : fabrique en memoire */
    "curseur",
    "valider",
    "annuler",
    "piece",
    "objet",
    "achat",
    "refus",
    "fouille",
    "velo",
    "porte",
    "dialogue",
    "duel_debut",
    "duel_gagne",
    "duel_perdu",
    "duel_egalite",
    "victoire",
    "defaite"
};

const char *sonNomFichier(Son son) {
    /* la comparaison en int ecarte aussi une valeur negative, quel que soit le type choisi pour l'enum */
    if ((int)son < 0 || (int)son >= NB_SONS) {
        return "";
    }
    return NOMS_FICHIERS[son];
}

/* ---------------------------------------------------------------- chargement */

/* Nombre d'echantillons du signal : SON_DUREE_ALERTE secondes, au moins 2 pour que le volume decroisse. */
static unsigned int sonNbEchantillons(void) {
    unsigned int n = (unsigned int)(SON_DUREE_ALERTE * SON_ECHANTILLONNAGE);

    return n < 2 ? 2 : n;
}

/*
 * Sinusoide de SON_FREQUENCE_ALERTE dont l'enveloppe descend lineairement de 1 a 0 : le dernier echantillon
 * vaut 0, le son s'eteint sans claquement (3.1.5). Le tampon est alloue par al_malloc : al_create_sample le
 * libere lui-meme (free_buf vrai) ; s'il echoue, c'est a nous de le liberer.
 */
static ALLEGRO_SAMPLE *sonFabriquerAlerte(void) {
    unsigned int n = sonNbEchantillons();
    short *tampon = al_malloc(n * sizeof *tampon);
    ALLEGRO_SAMPLE *echantillon;
    unsigned int i;

    if (tampon == NULL) {
        return NULL;
    }
    for (i = 0; i < n; i++) {
        double enveloppe = (double)(n - 1 - i) / (double)(n - 1);
        double phase = 2.0 * PI * SON_FREQUENCE_ALERTE * (double)i / SON_ECHANTILLONNAGE;

        tampon[i] = (short)(SON_VALEUR_MAX * SON_AMPLITUDE * enveloppe * sin(phase));
    }
    echantillon = al_create_sample(tampon, n, SON_ECHANTILLONNAGE, ALLEGRO_AUDIO_DEPTH_INT16,
                                   ALLEGRO_CHANNEL_CONF_1, true);
    if (echantillon == NULL) {
        al_free(tampon);
    }
    return echantillon;
}

/* Lit <dossier>/DOSSIER_SONS/<nom>.wav. Chemin trop long ou fichier absent : NULL, ce son reste muet. */
static ALLEGRO_SAMPLE *sonLireFichier(const char *dossier, const char *nom) {
    char chemin[TAILLE_CHEMIN_SON];
    int ecrits = snprintf(chemin, sizeof chemin, "%s/%s/%s%s", dossier, DOSSIER_SONS, nom, SON_EXTENSION);

    /* un chemin tronque designerait un autre fichier : on ne le lit pas */
    if (ecrits < 0 || (size_t)ecrits >= sizeof chemin) {
        return NULL;
    }
    return al_load_sample(chemin);
}

/* La voix de la musique : une instance en boucle, branchee sur le melangeur que cree al_reserve_samples. */
static ALLEGRO_SAMPLE_INSTANCE *sonPreparerVoix(ALLEGRO_SAMPLE *musique) {
    ALLEGRO_SAMPLE_INSTANCE *voix;
    ALLEGRO_MIXER *melangeur = al_get_default_mixer();

    if (musique == NULL || melangeur == NULL) {
        return NULL;
    }
    voix = al_create_sample_instance(musique);
    if (voix == NULL) {
        return NULL;
    }
    if (!al_set_sample_instance_playmode(voix, ALLEGRO_PLAYMODE_LOOP)
        || !al_attach_sample_instance_to_mixer(voix, melangeur)) {
        al_destroy_sample_instance(voix);
        return NULL;
    }
    return voix;
}

/* Les fichiers du dossier des donnees : un par son (sauf l'alerte), puis la musique et sa voix. */
static void sonLireDossier(Sons *s, const char *dossier) {
    int k;

    for (k = 0; k < NB_SONS; k++) {
        if (k != SON_ALERTE) {
            s->effets[k] = sonLireFichier(dossier, sonNomFichier((Son)k));
        }
    }
    s->musique = sonLireFichier(dossier, SON_FICHIER_MUSIQUE);
    s->voix = sonPreparerVoix(s->musique);
}

/* Tout a NULL, module indisponible : l'etat que sonLiberer et sonJouerTour savent toujours traiter. */
static void sonViderStructure(Sons *s) {
    int k;

    s->disponible = 0;
    for (k = 0; k < NB_SONS; k++) {
        s->effets[k] = NULL;
    }
    s->musique = NULL;
    s->voix = NULL;
    s->positionMusique = 0;
}

int sonCharger(Sons *s, const char *dossier) {
    int decodeurs;

    if (s == NULL) {
        return 0;
    }
    sonViderStructure(s);
    if (!al_install_audio()) {
        return 0;
    }
    decodeurs = al_init_acodec_addon();
    /* sans instances reservees, ni effet ni melangeur pour la musique : l'audio est inutilisable */
    if (!al_reserve_samples(SON_NB_INSTANCES)) {
        al_uninstall_audio();
        return 0;
    }
    s->disponible = 1;
    s->effets[SON_ALERTE] = sonFabriquerAlerte();
    /* sans les decodeurs, aucun fichier ne se lit : seul le signal d'alerte existe alors */
    if (dossier != NULL && decodeurs) {
        sonLireDossier(s, dossier);
    }
    return 1;
}

/* ---------------------------------------------------------------- un tour */

/* Gain d'un volume du menu des options (3.6.6) : volume / VOLUME_MAX, borne a [0, 1]. */
static float sonGain(int volume) {
    if (volume <= 0) {
        return 0.0f;
    }
    if (volume >= VOLUME_MAX) {
        return 1.0f;
    }
    return (float)volume / (float)VOLUME_MAX;
}

/*
 * Les cinq etats ou la partie se joue. C'est la liste de jeuPartieEnCours (jeu_interne.h) : cet en-tete est
 * prive au module jeu, et le module son se compile sans lui (tests/modules.txt).
 */
static int sonPartieEnCours(EtatJeu etat) {
    return etat == JEU_EXPLORATION || etat == JEU_INVENTAIRE || etat == JEU_DIALOGUE || etat == JEU_DUEL
           || etat == JEU_PORTE;
}

/* Joue une fois chaque son demande ce tour. */
static void sonJouerEffets(const Sons *s, const Jeu *jeu) {
    float gain = sonGain(jeu->menu.volumeEffets);
    int k;

    if (gain <= 0.0f) {
        return;
    }
    for (k = 0; k < NB_SONS; k++) {
        if (jeu->sons[k] && s->effets[k] != NULL) {
            al_play_sample(s->effets[k], gain, 0.0f, 1.0f, ALLEGRO_PLAYMODE_ONCE, NULL);
        }
    }
}

/*
 * Suspendre (pause, volume 0) : Allegro remet au debut une voix qu'on arrete, d'ou la position relue avant.
 * Elle n'est relue qu'au premier tour de la suspension, quand la voix joue encore : aux tours suivants la
 * voix arretee est au debut, et la relire effacerait la position gardee.
 */
static void sonSuspendreMusique(Sons *s) {
    if (al_get_sample_instance_playing(s->voix)) {
        s->positionMusique = al_get_sample_instance_position(s->voix);
        al_set_sample_instance_playing(s->voix, false);
    }
}

/* Hors partie : la voix est arretee et la partie suivante reprendra le morceau du debut. */
static void sonArreterMusique(Sons *s) {
    al_stop_sample_instance(s->voix);
    s->positionMusique = 0;
}

/* Pendant la partie : volume regle a chaque tour (3.6.6), et reprise a la position gardee. */
static void sonFaireJouerMusique(Sons *s, float gain) {
    al_set_sample_instance_gain(s->voix, gain);
    if (!al_get_sample_instance_playing(s->voix)) {
        al_set_sample_instance_position(s->voix, s->positionMusique);
        al_play_sample_instance(s->voix);
    }
}

/* La musique de fond selon l'etat du jeu (son.h) : elle joue, est suspendue ou est arretee. */
static void sonJouerMusique(Sons *s, const Jeu *jeu) {
    float gain = sonGain(jeu->menu.volumeMusique);

    if (jeu->etat == JEU_PAUSE || (sonPartieEnCours(jeu->etat) && gain <= 0.0f)) {
        sonSuspendreMusique(s);
    } else if (sonPartieEnCours(jeu->etat)) {
        sonFaireJouerMusique(s, gain);
    } else {
        sonArreterMusique(s);
    }
}

void sonJouerTour(Sons *s, const Jeu *jeu) {
    if (s == NULL || jeu == NULL || !s->disponible) {
        return;
    }
    sonJouerEffets(s, jeu);
    if (s->voix != NULL) {
        sonJouerMusique(s, jeu);
    }
}

void sonLiberer(Sons *s) {
    int k;

    if (s == NULL) {
        return;
    }
    /* un son encore en cours de lecture est arrete avant que son echantillon soit detruit */
    if (s->disponible) {
        al_stop_samples();
    }
    /* al_destroy_sample_instance detache la voix du mixeur, ce qui l'arrete : pas d'arret a part */
    if (s->voix != NULL) {
        al_destroy_sample_instance(s->voix);
    }
    for (k = 0; k < NB_SONS; k++) {
        if (s->effets[k] != NULL) {
            al_destroy_sample(s->effets[k]);
        }
    }
    if (s->musique != NULL) {
        al_destroy_sample(s->musique);
    }
    if (s->disponible) {
        al_uninstall_audio();
    }
    sonViderStructure(s);
}
