#include "entrees.h"

#include <limits.h>
#include <math.h>
#include <stddef.h>
#include <string.h>

#include "reglages.h"

/*
 * Une touche ou un bouton commande au plus deux actions : Echap tient ACT_ANNULER et ACT_PAUSE (P8) ;
 * 1, 2, 3 tiennent une selection rapide et un coup de duel (3.5.8) ; Y et B de la manette tiennent leur
 * action habituelle et un coup de duel (reponse de Constantin n. 10).
 */
#define MAX_ACTIONS_PAR_TOUCHE 2

/* Nombre de coups de duel commandes par les touches 1 a 3, dans l'ordre Pierre, Feuille, Ciseaux. */
#define NB_ACTIONS_DUEL ((int)ACT_DUEL_CISEAUX - (int)ACT_DUEL_PIERRE + 1)

/* Noms affiches dans les aides (3.6.1, 3.6.6), dans l'ordre de l'enumeration Action. */
static const char *const NOMS_CLAVIER[NB_ACTIONS] = {
    "Z", "S", "Q", "D",
    "E", "Échap", "TAB",
    "M", "Échap",
    "Molette haut", "Molette bas",
    "1", "2", "3", "4", "5",
    "1", "2", "3"
};

/* Manette : les directions passent par le stick gauche (3.6.2) ; aucun bouton pour les touches 1 a 5. */
static const char *const NOMS_MANETTE[NB_ACTIONS] = {
    "Stick gauche", "Stick gauche", "Stick gauche", "Stick gauche",
    "A", "B", "Y",
    "Back", "Start",
    "LB", "RB",
    "", "", "", "", "",
    "X", "Y", "B"
};

static int entreesActionValide(Action action) {
    return (int)action >= 0 && (int)action < NB_ACTIONS;
}

/*
 * Chiffre de rang 0 a NB_RAPIDES - 1 (touche 1 a 5) : la selection rapide de ce rang et, pour 1 a 3,
 * le coup de duel du meme rang (3.5.8). Le jeu lit l'une ou l'autre selon qu'un duel est en cours.
 */
static int entreesActionsDeChiffre(int rang, Action actions[MAX_ACTIONS_PAR_TOUCHE]) {
    actions[0] = (Action)(ACT_RAPIDE_1 + rang);
    if (rang < NB_ACTIONS_DUEL) {
        actions[1] = (Action)(ACT_DUEL_PIERRE + rang);
        return 2;
    }
    return 1;
}

/*
 * Actions commandees par une touche du clavier (tableau 3.6.2, 3.5.8). Remplit actions[] et retourne
 * leur nombre (0 si la touche ne commande rien).
 */
static int entreesActionsDeTouche(int touche, Action actions[MAX_ACTIONS_PAR_TOUCHE]) {
    if (touche >= ALLEGRO_KEY_1 && touche < ALLEGRO_KEY_1 + NB_RAPIDES) {
        return entreesActionsDeChiffre(touche - ALLEGRO_KEY_1, actions);
    }
    if (touche >= ALLEGRO_KEY_PAD_1 && touche < ALLEGRO_KEY_PAD_1 + NB_RAPIDES) {
        return entreesActionsDeChiffre(touche - ALLEGRO_KEY_PAD_1, actions);
    }
    switch (touche) {
    case ALLEGRO_KEY_Z:
    case ALLEGRO_KEY_UP:
        actions[0] = ACT_HAUT;
        return 1;
    case ALLEGRO_KEY_S:
    case ALLEGRO_KEY_DOWN:
        actions[0] = ACT_BAS;
        return 1;
    case ALLEGRO_KEY_Q:
    case ALLEGRO_KEY_LEFT:
        actions[0] = ACT_GAUCHE;
        return 1;
    case ALLEGRO_KEY_D:
    case ALLEGRO_KEY_RIGHT:
        actions[0] = ACT_DROITE;
        return 1;
    case ALLEGRO_KEY_E:
    case ALLEGRO_KEY_ENTER:
    case ALLEGRO_KEY_PAD_ENTER:
        actions[0] = ACT_INTERAGIR;
        return 1;
    case ALLEGRO_KEY_ESCAPE:
        /* P8 : le module signale les deux, le menu ou le duel choisit par priorite */
        actions[0] = ACT_ANNULER;
        actions[1] = ACT_PAUSE;
        return 2;
    case ALLEGRO_KEY_BACKSPACE:
        actions[0] = ACT_ANNULER;
        return 1;
    case ALLEGRO_KEY_TAB:
        actions[0] = ACT_INVENTAIRE;
        return 1;
    case ALLEGRO_KEY_M:
        actions[0] = ACT_MINICARTE;
        return 1;
    default:
        return 0;
    }
}

/*
 * Actions commandees par un bouton de manette (3.6.2 ; choix direct en duel : reponse de Constantin
 * n. 10). Remplit actions[] et retourne leur nombre (0 si le bouton ne commande rien).
 */
static int entreesActionsDeBouton(int bouton, Action actions[MAX_ACTIONS_PAR_TOUCHE]) {
    switch (bouton) {
    case MANETTE_BOUTON_A:
        actions[0] = ACT_INTERAGIR;
        return 1;
    case MANETTE_BOUTON_B:
        actions[0] = ACT_ANNULER;
        actions[1] = ACT_DUEL_CISEAUX;
        return 2;
    case MANETTE_BOUTON_X:
        actions[0] = ACT_DUEL_PIERRE;
        return 1;
    case MANETTE_BOUTON_Y:
        actions[0] = ACT_INVENTAIRE;
        actions[1] = ACT_DUEL_FEUILLE;
        return 2;
    case MANETTE_BOUTON_LB:
        actions[0] = ACT_RAPIDE_PRECEDENT;
        return 1;
    case MANETTE_BOUTON_RB:
        actions[0] = ACT_RAPIDE_SUIVANT;
        return 1;
    case MANETTE_BOUTON_BACK:
        actions[0] = ACT_MINICARTE;
        return 1;
    case MANETTE_BOUTON_START:
        actions[0] = ACT_PAUSE;
        return 1;
    default:
        return 0;
    }
}

/*
 * Navigation dans les menus a la croix ou au stick gauche (3.6.2, 3.5.8) : une direction est tenue
 * par la manette si l'un des deux depasse le seuil des menus.
 */
static int entreesDirectionManette(const EtatEntrees *e, Action action) {
    switch (action) {
    case ACT_HAUT:
        return e->croixY < -SEUIL_STICK_MENU || e->stickY < -SEUIL_STICK_MENU;
    case ACT_BAS:
        return e->croixY > SEUIL_STICK_MENU || e->stickY > SEUIL_STICK_MENU;
    case ACT_GAUCHE:
        return e->croixX < -SEUIL_STICK_MENU || e->stickX < -SEUIL_STICK_MENU;
    case ACT_DROITE:
        return e->croixX > SEUIL_STICK_MENU || e->stickX > SEUIL_STICK_MENU;
    default:
        return 0;
    }
}

/*
 * Recalcule maintenue[] depuis le clavier et la manette. appuyee[a] passe a 1 au front montant de
 * maintenue[a] et n'est jamais remis a 0 ici (seul entreesFinTour le fait).
 */
static void entreesActualiserActions(EtatEntrees *e) {
    int a;
    int tenue;

    for (a = 0; a < NB_ACTIONS; a++) {
        tenue = e->touches[a] > 0 || e->boutons[a] != 0 || entreesDirectionManette(e, (Action)a);
        if (tenue && !e->maintenue[a]) {
            e->appuyee[a] = 1;
        }
        e->maintenue[a] = tenue ? 1 : 0;
    }
}

/*
 * Detection du dernier peripherique utilise (3.6.1), appliquee par toutes les fonctions ci-dessous :
 * une touche enfoncee, un mouvement de souris, un cran de molette ou un clic designent le clavier ;
 * un bouton enfonce ou un axe incline au-dela de la zone morte designent la manette. Un relachement
 * ne change rien : ce n'est pas une utilisation nouvelle.
 */

/* Touche enfoncee (enfoncee = 1) ou relachee (enfoncee = 0). */
static void entreesTraiterTouche(EtatEntrees *e, int touche, int enfoncee) {
    Action actions[MAX_ACTIONS_PAR_TOUCHE];
    int nombre;
    int i;

    if (enfoncee) {
        e->dernierPeripherique = PERIPH_CLAVIER;
    }
    /*
     * Le compteur ne descend jamais sous 0. Un relachement dont l'enfoncement n'a pas ete vu (touche tenue
     * avant entreesRelacherTout) est ignore s'il ne reste aucune touche ; sinon il libere une touche de la
     * meme action, car la structure ne garde qu'un nombre de touches par action, pas leur identite.
     */
    nombre = entreesActionsDeTouche(touche, actions);
    for (i = 0; i < nombre; i++) {
        if (enfoncee && e->touches[actions[i]] < INT_MAX) {
            e->touches[actions[i]]++;
        } else if (!enfoncee && e->touches[actions[i]] > 0) {
            e->touches[actions[i]]--;
        }
    }
    entreesActualiserActions(e);
}

/* Nouvelle position de la souris : sourisBougee seulement si elle change. */
static void entreesPlacerSouris(EtatEntrees *e, int x, int y) {
    if (x != e->sourisX || y != e->sourisY) {
        e->sourisBougee = 1;
        e->dernierPeripherique = PERIPH_CLAVIER;
    }
    e->sourisX = x;
    e->sourisY = y;
}

/* Molette : chaque cran declenche une selection rapide (3.6.2), sans rien laisser maintenu. */
static void entreesTraiterSouris(EtatEntrees *e, const ALLEGRO_MOUSE_EVENT *souris) {
    entreesPlacerSouris(e, souris->x, souris->y);
    if (souris->dz > 0) {
        e->appuyee[ACT_RAPIDE_PRECEDENT] = 1;
        e->dernierPeripherique = PERIPH_CLAVIER;
    } else if (souris->dz < 0) {
        e->appuyee[ACT_RAPIDE_SUIVANT] = 1;
        e->dernierPeripherique = PERIPH_CLAVIER;
    }
}

static void entreesTraiterClic(EtatEntrees *e, const ALLEGRO_MOUSE_EVENT *souris) {
    entreesPlacerSouris(e, souris->x, souris->y);
    e->dernierPeripherique = PERIPH_CLAVIER;
    if (souris->button == 1) {
        e->sourisClic = 1;
    }
}

/* Toutes les manettes sont confondues : un bouton relache libere l'action, quelle que soit la manette. */
static void entreesTraiterBouton(EtatEntrees *e, int bouton, int enfoncee) {
    Action actions[MAX_ACTIONS_PAR_TOUCHE];
    int nombre;
    int i;

    if (enfoncee) {
        e->dernierPeripherique = PERIPH_MANETTE;
    }
    /* chaque action n'a qu'un bouton : un drapeau suffit, sans compteur comme au clavier */
    nombre = entreesActionsDeBouton(bouton, actions);
    for (i = 0; i < nombre; i++) {
        e->boutons[actions[i]] = enfoncee ? 1 : 0;
    }
    entreesActualiserActions(e);
}

/* Position d'un axe ramenee dans [-1, 1] ; une valeur non numerique compte comme le repos. */
static double entreesBornerAxe(float position) {
    double valeur = (double)position;

    if (isnan(valeur)) {
        return 0.0;
    }
    if (valeur < -1.0) {
        return -1.0;
    }
    if (valeur > 1.0) {
        return 1.0;
    }
    return valeur;
}

/* Seuls les axes 0 (X) et 1 (Y) de la croix et du stick gauche comptent ; le reste est ignore. */
static void entreesTraiterAxe(EtatEntrees *e, const ALLEGRO_JOYSTICK_EVENT *manette) {
    double *cible = NULL;
    double valeur = entreesBornerAxe(manette->pos);

    if (manette->stick == MANETTE_STICK_GAUCHE) {
        cible = manette->axis == 0 ? &e->stickX : (manette->axis == 1 ? &e->stickY : NULL);
    } else if (manette->stick == MANETTE_STICK_CROIX) {
        cible = manette->axis == 0 ? &e->croixX : (manette->axis == 1 ? &e->croixY : NULL);
    }
    if (cible == NULL) {
        return;
    }
    *cible = valeur;
    if (fabs(valeur) > ZONE_MORTE_STICK) {
        e->dernierPeripherique = PERIPH_MANETTE;
    }
    entreesActualiserActions(e);
}

/* Oublie l'etat brut de la manette : boutons, stick et croix au repos. */
static void entreesOublierManette(EtatEntrees *e) {
    memset(e->boutons, 0, sizeof(e->boutons));
    e->stickX = 0.0;
    e->stickY = 0.0;
    e->croixX = 0.0;
    e->croixY = 0.0;
}

/* Branchement a chaud : l'etat de l'ancienne configuration ne vaut plus rien. */
static void entreesReconfigurerManettes(EtatEntrees *e) {
    if (al_is_joystick_installed()) {
        al_reconfigure_joysticks();
    }
    entreesOublierManette(e);
    entreesActualiserActions(e);
}

void entreesInitialiser(EtatEntrees *e) {
    if (e == NULL) {
        return;
    }
    memset(e, 0, sizeof(*e));
    e->dernierPeripherique = PERIPH_CLAVIER;
}

void entreesTraiterEvenement(EtatEntrees *e, const ALLEGRO_EVENT *evenement) {
    if (e == NULL || evenement == NULL) {
        return;
    }
    switch (evenement->type) {
    case ALLEGRO_EVENT_KEY_DOWN:
        entreesTraiterTouche(e, evenement->keyboard.keycode, 1);
        break;
    case ALLEGRO_EVENT_KEY_UP:
        entreesTraiterTouche(e, evenement->keyboard.keycode, 0);
        break;
    case ALLEGRO_EVENT_MOUSE_AXES:
        entreesTraiterSouris(e, &evenement->mouse);
        break;
    case ALLEGRO_EVENT_MOUSE_BUTTON_DOWN:
        entreesTraiterClic(e, &evenement->mouse);
        break;
    case ALLEGRO_EVENT_JOYSTICK_BUTTON_DOWN:
        entreesTraiterBouton(e, evenement->joystick.button, 1);
        break;
    case ALLEGRO_EVENT_JOYSTICK_BUTTON_UP:
        entreesTraiterBouton(e, evenement->joystick.button, 0);
        break;
    case ALLEGRO_EVENT_JOYSTICK_AXIS:
        entreesTraiterAxe(e, &evenement->joystick);
        break;
    case ALLEGRO_EVENT_JOYSTICK_CONFIGURATION:
        entreesReconfigurerManettes(e);
        break;
    default:
        break;
    }
}

/* 3.6.3 : composante d'un axe au clavier, -1, 0 ou +1 ; deux touches opposees s'annulent. */
static int entreesAxeClavier(const EtatEntrees *e, Action negatif, Action positif) {
    return (e->touches[positif] > 0 ? 1 : 0) - (e->touches[negatif] > 0 ? 1 : 0);
}

void entreesPreparerTour(EtatEntrees *e) {
    double norme;

    if (e == NULL) {
        return;
    }
    if (e->touches[ACT_HAUT] > 0 || e->touches[ACT_BAS] > 0 || e->touches[ACT_GAUCHE] > 0
        || e->touches[ACT_DROITE] > 0) {
        e->axeX = (double)entreesAxeClavier(e, ACT_GAUCHE, ACT_DROITE);
        e->axeY = (double)entreesAxeClavier(e, ACT_HAUT, ACT_BAS);
        /* 3.6.3 : huit directions, la diagonale ramenee a la vitesse de l'axe droit */
        if (e->axeX != 0.0 && e->axeY != 0.0) {
            e->axeX /= sqrt(2.0);
            e->axeY /= sqrt(2.0);
        }
        return;
    }
    /* 3.6.3 et P22 : sous la zone morte immobile, au-dela vitesse = inclinaison, plafonnee a 1 */
    norme = sqrt(e->stickX * e->stickX + e->stickY * e->stickY);
    if (norme < ZONE_MORTE_STICK) {
        e->axeX = 0.0;
        e->axeY = 0.0;
    } else if (norme > 1.0) {
        e->axeX = e->stickX / norme;
        e->axeY = e->stickY / norme;
    } else {
        e->axeX = e->stickX;
        e->axeY = e->stickY;
    }
}

void entreesFinTour(EtatEntrees *e) {
    if (e == NULL) {
        return;
    }
    memset(e->appuyee, 0, sizeof(e->appuyee));
    e->sourisClic = 0;
    e->sourisBougee = 0;
}

void entreesRelacherTout(EtatEntrees *e) {
    if (e == NULL) {
        return;
    }
    memset(e->maintenue, 0, sizeof(e->maintenue));
    memset(e->appuyee, 0, sizeof(e->appuyee));
    memset(e->touches, 0, sizeof(e->touches));
    entreesOublierManette(e);
    e->axeX = 0.0;
    e->axeY = 0.0;
}

const char *entreesNomAide(const EtatEntrees *e, Action action) {
    if (e == NULL || !entreesActionValide(action)) {
        return "";
    }
    if (e->dernierPeripherique == PERIPH_MANETTE) {
        return NOMS_MANETTE[action];
    }
    return NOMS_CLAVIER[action];
}
