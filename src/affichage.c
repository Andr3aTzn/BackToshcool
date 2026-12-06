#include "affichage.h"

#include <stdio.h>
#include <string.h>

#include <allegro5/allegro_primitives.h>

#include "affichage_zones.h"
#include "utilitaires.h"

#define HAUTEUR_POLICE 8          /* police integree d'Allegro : 8 x 8 pixels */
#define INTERLIGNE 4              /* pixels entre deux lignes d'un texte sur plusieurs lignes */
#define TAILLE_AIDE 256           /* ligne d'aide complete */
#define COULEUR_AIDE al_map_rgb(215, 220, 230)
#define FOND_AIDE PREMUL_RGBA(10, 12, 18, 190)
#define TAILLE_CHEMIN 512         /* <dossier>/images/<planche> */
#define TAILLE_RAISON 64          /* "image trop petite (... x ... pixels attendus)", entiers compris */
#define NB_PLANCHES 5

/* Une planche : son fichier et la taille minimale que planches.txt lui donne. */
typedef struct {
    const char *fichier;
    int largeur, hauteur;
} DescriptionPlanche;

/* Dans l'ordre des champs de Ressources (tuiles, decors, personnages, objets, duel). */
static const DescriptionPlanche PLANCHES[NB_PLANCHES] = {
    { "tuiles.png", (COLONNE_TOIT + 1) * TAILLE_TUILE, (LIGNE_BORDS_TOIT + 1) * TAILLE_TUILE },
    { "decors.png", NB_TYPES_DECOR * TAILLE_CASE_DECOR, NB_LIGNES_DECORS * TAILLE_CASE_DECOR },
    { "personnages.png", NB_DIRECTIONS * NB_POSES * TAILLE_SPRITE, (LIGNE_PNJ + NB_LIGNES_PNJ) * TAILLE_SPRITE },
    { "objets.png", NB_TYPES_OBJET * TAILLE_SPRITE, TAILLE_SPRITE },
    { "duel.png", NB_COUPS * TAILLE_ICONE_DUEL, TAILLE_ICONE_DUEL }
};

/* Les six sortes de PNJ tiennent dans les colonnes du joueur (planches.txt). */
_Static_assert(PNJ_RIVAL < NB_DIRECTIONS * NB_POSES, "une colonne de personnages.png par TypePnj");

/* ---------------------------------------------------------------- police et planches */

/* Les champs de `r` qui recoivent les planches, dans l'ordre de PLANCHES. */
static void affichageChampsPlanches(Ressources *r, ALLEGRO_BITMAP **champs[NB_PLANCHES]) {
    champs[0] = &r->tuiles;
    champs[1] = &r->decors;
    champs[2] = &r->personnages;
    champs[3] = &r->objets;
    champs[4] = &r->duel;
}

/* Copie le message d'erreur s'il y a ou l'ecrire ; retourne toujours 0 (echec). */
static int affichageEchec(char *erreur, size_t tailleErreur, const char *message) {
    if (erreur != NULL) {
        copierTexte(erreur, tailleErreur, message);
    }
    return 0;
}

/* Message "images/<planche> : <raison>" (affichage.h). */
static void affichageErreurPlanche(char *erreur, size_t tailleErreur, const char *planche, const char *raison) {
    char message[MAX_TEXTE];

    snprintf(message, sizeof message, "%s/%s : %s", DOSSIER_IMAGES, planche, raison);
    affichageEchec(erreur, tailleErreur, message);
}

/*
 * Lit une planche et verifie sa taille (affichage.h : une planche plus petite que ce que planches.txt
 * annonce est refusee). Retourne la planche, ou NULL avec le message d'erreur.
 */
static ALLEGRO_BITMAP *affichageLirePlanche(const char *dossier, const DescriptionPlanche *d, char *erreur,
                                            size_t tailleErreur) {
    char chemin[TAILLE_CHEMIN];
    char raison[TAILLE_RAISON];
    ALLEGRO_BITMAP *planche;
    int n = snprintf(chemin, sizeof chemin, "%s/%s/%s", dossier, DOSSIER_IMAGES, d->fichier);

    if (n < 0 || (size_t)n >= sizeof chemin) {
        affichageErreurPlanche(erreur, tailleErreur, d->fichier, "chemin trop long");
        return NULL;
    }
    planche = al_load_bitmap(chemin);
    if (planche == NULL) {
        affichageErreurPlanche(erreur, tailleErreur, d->fichier, "fichier illisible");
        return NULL;
    }
    if (al_get_bitmap_width(planche) < d->largeur || al_get_bitmap_height(planche) < d->hauteur) {
        snprintf(raison, sizeof raison, "image trop petite (%d x %d pixels attendus)", d->largeur, d->hauteur);
        affichageErreurPlanche(erreur, tailleErreur, d->fichier, raison);
        al_destroy_bitmap(planche);
        return NULL;
    }
    return planche;
}

int affichageCharger(Ressources *r, const char *dossier, char *erreur, size_t tailleErreur) {
    ALLEGRO_BITMAP **champs[NB_PLANCHES];
    int i;

    if (r == NULL) {
        return 0;
    }
    memset(r, 0, sizeof *r);
    if (dossier == NULL) {
        return affichageEchec(erreur, tailleErreur, "dossier des données absent");
    }
    affichageChampsPlanches(r, champs);
    r->police = al_create_builtin_font();
    if (r->police == NULL) {
        return affichageEchec(erreur, tailleErreur, "police intégrée d'Allegro : création impossible");
    }
    for (i = 0; i < NB_PLANCHES; i++) {
        *champs[i] = affichageLirePlanche(dossier, &PLANCHES[i], erreur, tailleErreur);
        if (*champs[i] == NULL) {
            affichageLiberer(r);
            return 0;
        }
    }
    return 1;
}

void affichageLiberer(Ressources *r) {
    ALLEGRO_BITMAP **champs[NB_PLANCHES];
    int i;

    if (r == NULL) {
        return;
    }
    affichageChampsPlanches(r, champs);
    for (i = 0; i < NB_PLANCHES; i++) {
        if (*champs[i] != NULL) {
            al_destroy_bitmap(*champs[i]);
        }
        *champs[i] = NULL;
    }
    if (r->police != NULL) {
        al_destroy_font(r->police);
    }
    r->police = NULL;
}

/* ---------------------------------------------------------------- cases des planches */

void affichageDessinerCase(ALLEGRO_BITMAP *planche, int taille, int colonne, int ligne, float x, float y,
                           int facteur, ALLEGRO_COLOR teinte) {
    float cote;

    if (planche == NULL || taille <= 0 || facteur < 1 || colonne < 0 || ligne < 0
        || colonne >= al_get_bitmap_width(planche) / taille || ligne >= al_get_bitmap_height(planche) / taille) {
        return;
    }
    cote = (float)taille;
    if (facteur == 1) {
        al_draw_tinted_bitmap_region(planche, teinte, (float)colonne * cote, (float)ligne * cote, cote, cote, x, y,
                                     0);
    } else {
        al_draw_tinted_scaled_bitmap(planche, teinte, (float)colonne * cote, (float)ligne * cote, cote, cote, x, y,
                                     cote * (float)facteur, cote * (float)facteur, 0);
    }
}

void affichageDessinerIcone(const Ressources *r, TypeObjet objet, float x, float y, ALLEGRO_COLOR teinte) {
    if (r == NULL) {
        return;
    }
    affichageDessinerCase(r->objets, TAILLE_SPRITE, (int)objet, 0, x, y, 1, teinte);
}

void affichageDessinerPnj(const Ressources *r, const Jeu *jeu, int indice, float x, float y, int facteur) {
    const Pnj *p;

    if (r == NULL || jeu == NULL || jeu->pnjs == NULL || indice < 0 || indice >= jeu->nbPnj) {
        return;
    }
    p = &jeu->pnjs[indice];
    affichageDessinerCase(r->personnages, TAILLE_SPRITE, (int)p->type, LIGNE_PNJ + indice % NB_LIGNES_PNJ, x, y,
                          facteur, TEINTE_NORMALE);
}

/* ---------------------------------------------------------------- texte */

int affichageEchelle(int echelle) {
    return echelle < ECHELLE_TEXTE_MIN ? ECHELLE_TEXTE_MIN : echelle;
}

int affichageHauteurLigne(int echelle) {
    return HAUTEUR_POLICE * affichageEchelle(echelle);
}

int affichagePasLigne(int echelle) {
    return affichageHauteurLigne(echelle) + INTERLIGNE;
}

/*
 * Dessine un texte UTF-8 agrandi : la transformation d'agrandissement est composee avec celle de la cible
 * (qui est restauree ensuite), si bien que l'appelant peut lui-meme mettre l'ecran a l'echelle.
 */
static void affichageTexteUstr(const Ressources *r, float x, float y, int echelle, ALLEGRO_COLOR couleur,
                               int alignement, const ALLEGRO_USTR *texte) {
    const ALLEGRO_TRANSFORM *courante = al_get_current_transform();
    ALLEGRO_TRANSFORM precedente;
    ALLEGRO_TRANSFORM agrandi;
    float facteur = (float)affichageEchelle(echelle);

    if (r == NULL || r->police == NULL || texte == NULL || courante == NULL) {
        return;
    }
    al_copy_transform(&precedente, courante);
    al_identity_transform(&agrandi);
    al_scale_transform(&agrandi, facteur, facteur);
    al_translate_transform(&agrandi, x, y);
    al_compose_transform(&agrandi, &precedente);
    al_use_transform(&agrandi);
    al_draw_ustr(r->police, couleur, 0.0f, 0.0f, alignement | ALLEGRO_ALIGN_INTEGER, texte);
    al_use_transform(&precedente);
}

void affichageTexte(const Ressources *r, float x, float y, int echelle, ALLEGRO_COLOR couleur,
                    int alignement, const char *texte) {
    ALLEGRO_USTR_INFO info;

    if (texte == NULL) {
        return;
    }
    affichageTexteUstr(r, x, y, echelle, couleur, alignement, al_ref_cstr(&info, texte));
}

int affichageLargeurTexte(const Ressources *r, int echelle, const char *texte) {
    if (r == NULL || r->police == NULL || texte == NULL) {
        return 0;
    }
    return al_get_text_width(r->police, texte) * affichageEchelle(echelle);
}

/* Largeur des `n` premiers octets du texte. */
static float affichageLargeurPrefixe(const Ressources *r, const char *texte, size_t n, int echelle) {
    ALLEGRO_USTR_INFO info;

    return (float)(al_get_ustr_width(r->police, al_ref_buffer(&info, texte, n)) * affichageEchelle(echelle));
}

/*
 * Plus long debut du texte, coupe entre deux caracteres UTF-8, dont la largeur tient dans `largeur`. Le
 * parcours s'arrete a la fin du texte, et aussi au premier espace si `arretAuxEspaces`. Avec
 * `auMoinsUnCaractere`, le premier caractere est garde meme s'il est trop large (la ligne avance toujours).
 */
static size_t affichagePlusLongPrefixe(const Ressources *r, const char *texte, float largeur, int echelle,
                                       int arretAuxEspaces, int auMoinsUnCaractere) {
    size_t fin = 0;

    while (texte[fin] != '\0' && !(arretAuxEspaces && texte[fin] == ' ')) {
        size_t suivant = fin + 1;

        while (((unsigned char)texte[suivant] & 0xC0) == 0x80) {
            suivant++;
        }
        if ((fin > 0 || !auMoinsUnCaractere) && affichageLargeurPrefixe(r, texte, suivant, echelle) > largeur) {
            break;
        }
        fin = suivant;
    }
    return fin;
}

/* Nombre d'octets de la prochaine ligne : le plus de mots entiers qui tiennent dans la largeur. */
static size_t affichageFinDeLigne(const Ressources *r, const char *texte, float largeur, int echelle) {
    size_t fin = 0;
    size_t position = 0;

    while (texte[position] != '\0') {
        size_t mot = position;

        while (texte[mot] == ' ') {
            mot++;
        }
        while (texte[mot] != '\0' && texte[mot] != ' ') {
            mot++;
        }
        if (affichageLargeurPrefixe(r, texte, mot, echelle) > largeur) {
            break;
        }
        fin = mot;
        position = mot;
    }
    if (fin == 0) {
        /* mot plus large que la zone : coupe entre deux caracteres, au moins un par ligne */
        fin = affichagePlusLongPrefixe(r, texte, largeur, echelle, 1, 1);
    }
    return fin;
}

/*
 * Derniere ligne d'un texte qui ne tient pas dans sa zone : le plus long debut du texte qui tient dans la
 * largeur avec POINTS_DE_COUPURE, suivi de ces points, pour que le joueur voie qu'il manque une suite.
 */
static void affichageLigneCoupee(const Ressources *r, float x, float y, const ZoneTexte *zone,
                                 ALLEGRO_COLOR couleur, const char *texte) {
    int echelle = affichageEchelle(zone->echelle);
    float largeurPoints = (float)affichageLargeurTexte(r, echelle, POINTS_DE_COUPURE);
    size_t fin = affichagePlusLongPrefixe(r, texte, zone->largeur - largeurPoints, echelle, 0, 0);
    ALLEGRO_USTR *ligne;

    while (fin > 0 && texte[fin - 1] == ' ') {
        fin--;
    }
    ligne = al_ustr_new_from_buffer(texte, fin);
    if (ligne == NULL) {
        return;
    }
    al_ustr_append_cstr(ligne, POINTS_DE_COUPURE);
    affichageTexteUstr(r, x, y, echelle, couleur, zone->alignement, ligne);
    al_ustr_free(ligne);
}

/* Debut de la ligne suivante : apres les `n` octets de la ligne et les espaces qui la suivent. */
static const char *affichageLigneSuivante(const char *ligne, size_t n) {
    const char *suite = ligne + n;

    while (*suite == ' ') {
        suite++;
    }
    return suite;
}

/*
 * Parcourt les lignes du texte coupe pour la zone. Si `dessiner`, dessine celles qui tiennent en hauteur,
 * la derniere avec des points de coupure s'il reste du texte. Retourne le nombre de lignes (toutes si l'on
 * ne dessine pas, seulement les dessinees sinon).
 */
static int affichageParcourirLignes(const Ressources *r, const ZoneTexte *zone, ALLEGRO_COLOR couleur,
                                    const char *texte, int dessiner) {
    int echelle = affichageEchelle(zone->echelle);
    float pas = (float)affichagePasLigne(echelle);
    float hauteur = (float)affichageHauteurLigne(echelle);
    float x = zone->x;
    const char *reste = affichageLigneSuivante(texte, 0);
    int nbLignes = 0;

    if (zone->alignement == ALLEGRO_ALIGN_CENTRE) {
        x = zone->x + zone->largeur / 2.0f;
    } else if (zone->alignement == ALLEGRO_ALIGN_RIGHT) {
        x = zone->x + zone->largeur;
    }
    while (*reste != '\0') {
        size_t n = affichageFinDeLigne(r, reste, zone->largeur, echelle);
        const char *suite = affichageLigneSuivante(reste, n);
        float y = zone->y + (float)nbLignes * pas;
        ALLEGRO_USTR_INFO info;

        if (dessiner) {
            if (y - zone->y + hauteur > zone->hauteur) {
                break;
            }
            if (*suite != '\0' && y - zone->y + pas + hauteur > zone->hauteur) {
                affichageLigneCoupee(r, x, y, zone, couleur, reste);
            } else {
                affichageTexteUstr(r, x, y, echelle, couleur, zone->alignement, al_ref_buffer(&info, reste, n));
            }
        }
        nbLignes++;
        reste = suite;
    }
    return nbLignes;
}

float affichageTexteZone(const Ressources *r, const ZoneTexte *zone, ALLEGRO_COLOR couleur, const char *texte) {
    int nbLignes;

    if (r == NULL || r->police == NULL || zone == NULL || texte == NULL) {
        return 0.0f;
    }
    nbLignes = affichageParcourirLignes(r, zone, couleur, texte, 1);
    return (float)(nbLignes * affichagePasLigne(zone->echelle));
}

int affichageNbLignes(const Ressources *r, float largeur, int echelle, const char *texte) {
    ZoneTexte zone;

    if (r == NULL || r->police == NULL || texte == NULL) {
        return 0;
    }
    zone.x = 0.0f;
    zone.y = 0.0f;
    zone.largeur = largeur;
    zone.hauteur = 0.0f;
    zone.echelle = echelle;
    zone.alignement = ALLEGRO_ALIGN_LEFT;
    return affichageParcourirLignes(r, &zone, COULEUR_TEXTE, texte, 0);
}

const char *affichageChampTexte(const char *champ, size_t taille) {
    if (champ == NULL || memchr(champ, '\0', taille) == NULL) {
        return "";
    }
    return champ;
}

/* Ajoute "<touche> : <libelle>" a la ligne, separe du precedent par trois espaces. */
static void affichageAjouterAide(char *ligne, size_t taille, const char *touche, const char *libelle) {
    size_t longueur = strlen(ligne);

    if (touche[0] == '\0' || longueur >= taille) {
        return;
    }
    snprintf(ligne + longueur, taille - longueur, "%s%s : %s", longueur > 0 ? "   " : "", touche,
             libelle != NULL ? libelle : "");
}

void affichageLigneAide(const Ressources *r, const EtatEntrees *e, const AideTouche *aides, int nbAides,
                        float x, float y) {
    char ligne[TAILLE_AIDE] = "";
    float demiLargeur;
    int i;

    if (aides == NULL) {
        return;
    }
    for (i = 0; i < nbAides; i++) {
        affichageAjouterAide(ligne, sizeof ligne, entreesNomAide(e, aides[i].action), aides[i].libelle);
    }
    if (ligne[0] == '\0') {
        return;
    }
    demiLargeur = (float)affichageLargeurTexte(r, ECHELLE_TEXTE_MIN, ligne) / 2.0f;
    al_draw_filled_rectangle(x - demiLargeur - MARGE_AIDE, y - MARGE_AIDE, x + demiLargeur + MARGE_AIDE,
                             y + (float)affichageHauteurLigne(ECHELLE_TEXTE_MIN) + MARGE_AIDE, FOND_AIDE);
    affichageTexte(r, x, y, ECHELLE_TEXTE_MIN, COULEUR_AIDE, ALLEGRO_ALIGN_CENTRE, ligne);
}

/* ---------------------------------------------------------------- formes */

void affichageVoile(float opacite) {
    float a = (float)borner(opacite, 0.0, 1.0);

    if (a <= 0.0f) {
        return;
    }
    /* couleur premultipliee : noir d'opacite a */
    al_draw_filled_rectangle(0.0f, 0.0f, (float)LARGEUR_ECRAN, (float)HAUTEUR_ECRAN,
                             al_map_rgba_f(0.0f, 0.0f, 0.0f, a));
}

void affichageCadre(float x1, float y1, float x2, float y2, ALLEGRO_COLOR fond, ALLEGRO_COLOR bord,
                    float epaisseur) {
    float demi = epaisseur / 2.0f;

    al_draw_filled_rectangle(x1, y1, x2, y2, fond);
    if (epaisseur > 0.0f) {
        /* le bord est trace a l'interieur du rectangle */
        al_draw_rectangle(x1 + demi, y1 + demi, x2 - demi, y2 - demi, bord, epaisseur);
    }
}

void affichagePlaceLibre(const Jeu *jeu, float *gauche, float *droite) {
    RectangleEcran mini;

    *gauche = BORD_ECRAN;
    *droite = LARGEUR_ECRAN - BORD_ECRAN;
    if (jeu == NULL || !jeu->miniCarteVisible) {
        return;
    }
    mini = affichageRectangleMiniCarte(jeu);
    if (mini.x1 > LARGEUR_ECRAN / 2.0f) {
        *droite = mini.x1 - MARGE;
    } else {
        *gauche = mini.x2 + MARGE;
    }
}

/* ---------------------------------------------------------------- l'image complete */

/* "LA VILLE" : tous les etats de partie sauf JEU_PRESENTATION. */
static int affichageVilleVisible(EtatJeu etat) {
    return etat == JEU_EXPLORATION || etat == JEU_INVENTAIRE || etat == JEU_DIALOGUE || etat == JEU_DUEL
           || etat == JEU_PORTE || etat == JEU_PAUSE || etat == JEU_VICTOIRE || etat == JEU_DEFAITE;
}

/* "L'HABILLAGE" : horloge, pieces, barre rapide, message, mini-carte. */
static int affichageHabillageVisible(EtatJeu etat) {
    return etat == JEU_EXPLORATION || etat == JEU_INVENTAIRE || etat == JEU_DIALOGUE || etat == JEU_DUEL
           || etat == JEU_PORTE || etat == JEU_PAUSE;
}

/* L'ecran propre a l'etat (voile du fondu compris), par-dessus la ville mais sous l'habillage. */
static void affichageDessinerEcran(const Ressources *r, const Jeu *jeu, const EtatEntrees *e) {
    switch (jeu->etat) {
    case JEU_INVENTAIRE:
        affichageDessinerInventaire(r, jeu, e);
        break;
    case JEU_DIALOGUE:
        affichageDessinerDialogue(r, jeu, e);
        break;
    case JEU_DUEL:
        affichageDessinerDuel(r, jeu, e);
        break;
    case JEU_PORTE:
        affichageDessinerFondu(jeu);
        break;
    case JEU_MENU:
    case JEU_PAUSE:
        affichageDessinerMenu(r, jeu, e);
        break;
    case JEU_PRESENTATION:
        affichageDessinerPresentation(r, jeu, e);
        break;
    case JEU_VICTOIRE:
    case JEU_DEFAITE:
        affichageDessinerFin(r, jeu, e);
        break;
    default:
        break;
    }
}

void affichageDessiner(const Ressources *r, const Jeu *jeu, const EtatEntrees *e) {
    al_clear_to_color(COULEUR_FOND);
    if (jeu == NULL) {
        return;
    }
    if (affichageVilleVisible(jeu->etat)) {
        affichageDessinerVille(r, jeu, e);
    }
    affichageDessinerEcran(r, jeu, e);
    /* l'habillage, mini-carte comprise, passe devant l'ecran de l'etat et devant le voile du fondu */
    if (affichageHabillageVisible(jeu->etat)) {
        affichageDessinerHabillage(r, jeu, e);
        if (jeu->miniCarteVisible) {
            affichageDessinerMiniCarte(r, jeu);
        }
        if (jeu->etat == JEU_INVENTAIRE) {
            affichageDessinerCurseurRapide(jeu);
        }
    }
    /*
     * La bulle d'invite et la jauge de la fouille en dernier : la mini-carte ne les cache jamais. Elles
     * restent par ailleurs dans la zone libre, hors de la boite du message : elles ne cachent rien non plus.
     */
    if (jeu->etat == JEU_EXPLORATION) {
        affichageDessinerInvite(r, jeu, e);
    }
}
