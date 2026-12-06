#ifndef AFFICHAGE_INTERNE_H
#define AFFICHAGE_INTERNE_H

#include <stddef.h>

#include <allegro5/allegro.h>

#include "affichage.h"

/*
 * En-tete PRIVE du module affichage : il n'est inclus que par affichage.c, affichage_monde.c,
 * affichage_hud.c et affichage_ecrans.c (et par le fichier de tests du module).
 * La ville, les icones et les portraits viennent des planches (affichage.h, P3) ; les couleurs unies ne
 * servent plus qu'a l'habillage et a la mini-carte.
 */

/* ---------------------------------------------------------------- planches (affichage.c, planches.txt) */

#define NB_DIRECTIONS (DIR_DROITE + 1)       /* colonnes du joueur : 2 x direction + pose */
#define NB_POSES 2                           /* pose 0 debout, pose 1 en marche */
#define NB_COUPS (CISEAUX + 1)               /* duel.png : une colonne par Coup */
#define LIGNE_JOUEUR_PIED 0                  /* personnages.png */
#define LIGNE_JOUEUR_VELO 1
#define LIGNE_PNJ 2                          /* lignes 2 et 3 : rang pair, rang impair dans jeu->pnjs */
#define NB_LIGNES_PNJ 2
#define LIGNE_DECORS_FOUILLES 1              /* decors.png : poubelle, banc et buisson "vides" (3.4.1), en gris */
#define NB_LIGNES_DECORS 2
#define FACTEUR_PORTRAIT_DIALOGUE 2          /* affichage.h : portrait du dialogue agrandi deux fois */
#define FACTEUR_PORTRAIT_DUEL 3              /* portraits du duel agrandis trois fois */
#define FACTEUR_ICONE_DUEL 2                 /* pierre, feuille, ciseaux agrandis deux fois */
#define TEINTE_NORMALE al_map_rgb(255, 255, 255)                 /* dessin tel quel */
/*
 * Couleur a alpha premultiplie (le melange par defaut d'Allegro) : meme calcul que al_premul_rgba, qui
 * n'existe qu'a partir d'Allegro 5.1 (l'equipe compile avec la 5.0.10).
 */
#define PREMUL_RGBA(r, g, b, a) al_map_rgba_f((float)((r) / 255.0 * (a) / 255.0), \
                                              (float)((g) / 255.0 * (a) / 255.0), \
                                              (float)((b) / 255.0 * (a) / 255.0), (float)((a) / 255.0))
#define TEINTE_GRISEE PREMUL_RGBA(110, 110, 110, 150)            /* carte etudiante pas encore trouvee */

/*
 * Dessine la case (colonne, ligne) d'une planche de cases carrees de `taille` pixels, coin haut-gauche en
 * (x, y), agrandie `facteur` fois (un entier : al_draw_bitmap_region a 1, al_draw_scaled_bitmap au-dela) et
 * teintee (TEINTE_NORMALE : telle quelle). Rien si la planche est NULL, si la case sort de la planche ou si
 * le facteur est inferieur a 1.
 */
void affichageDessinerCase(ALLEGRO_BITMAP *planche, int taille, int colonne, int ligne, float x, float y,
                           int facteur, ALLEGRO_COLOR teinte);

/* Icone d'un objet (objets.png, TAILLE_SPRITE pixels), coin haut-gauche en (x, y). Objet inconnu : rien. */
void affichageDessinerIcone(const Ressources *r, TypeObjet objet, float x, float y, ALLEGRO_COLOR teinte);

/*
 * Case de personnages.png du PNJ de rang `indice` dans jeu->pnjs (colonne TypePnj, ligne LIGNE_PNJ ou
 * LIGNE_PNJ + 1 selon la parite du rang), coin haut-gauche en (x, y), agrandie `facteur` fois. Indice hors
 * limites : rien.
 */
void affichageDessinerPnj(const Ressources *r, const Jeu *jeu, int indice, float x, float y, int facteur);

/* ---------------------------------------------------------------- palette commune */

#define RGB_FOND 22, 26, 34         /* composantes du fond, reprises par la table des sols (SOL_VIDE) */
#define COULEUR_FOND al_map_rgb(RGB_FOND)
#define COULEUR_TEXTE al_map_rgb(240, 240, 240)
#define COULEUR_TEXTE_GRIS al_map_rgb(135, 140, 150)
#define COULEUR_ALERTE al_map_rgb(235, 45, 45)          /* horloge sous 60 s, pertes */
#define COULEUR_GAIN al_map_rgb(90, 215, 100)           /* gains, objectifs atteints */
#define COULEUR_SURBRILLANCE al_map_rgb(250, 200, 40)   /* selection, emplacement actif */
#define COULEUR_CURSEUR al_map_rgb(60, 200, 250)        /* curseur de l'inventaire complet */
#define COULEUR_PANNEAU al_map_rgb(34, 40, 54)
#define COULEUR_BORD al_map_rgb(95, 105, 125)
#define COULEUR_NOM al_map_rgb(250, 200, 40)            /* nom du PNJ dans la boite de dialogue */
#define COULEUR_JOUEUR al_map_rgb(40, 120, 235)
#define COULEUR_ECOLE al_map_rgb(235, 192, 60)          /* entree de l'ECE, dans la ville et la mini-carte */
/*
 * Stations Velo'v sur la mini-carte (3.2.2) : le rouge du panneau de la station dans decors.png. Aucune autre
 * couleur de la mini-carte n'est rouge (sols, decors, joueur bleu, ECE et route jaunes ou dorees).
 */
#define COULEUR_STATION al_map_rgb(226, 38, 38)
#define COULEUR_TEXTE_FONCE al_map_rgb(20, 20, 26)      /* texte sur fond clair : bulle, selection */
#define COULEUR_NOIR al_map_rgb(15, 15, 18)             /* fond des jauges */
#define POINTS_DE_COUPURE "..."   /* fin d'un texte coupe (la police n'a pas le caractere des points) */

#define OPACITE_VOILE 0.6f        /* ville "assombrie" sous l'inventaire, le duel, la pause, les fins */
#define EPAISSEUR_BORD 2.0f
#define EPAISSEUR_SELECTION 4.0f  /* "l'emplacement actif est entoure" (3.4.2 a) */
#define MARGE 16                  /* marge interieure des panneaux, en pixels */

/*
 * Bandes de l'ecran partagees par les fichiers (pixels). L'habillage est dessine apres l'ecran de l'etat :
 * il n'est jamais recouvert, et les ecrans ne mettent rien d'utile sous lui.
 */
#define BORD_ECRAN 16.0f          /* marge minimale au bord de l'ecran */
#define HAUT_PANNEAUX 128         /* haut des panneaux (inventaire, mini-carte) */
#define BAS_PANNEAUX 616          /* bas des panneaux et de la boite de dialogue, au-dessus de la barre */
#define Y_AIDE_EXPLORATION 596.0f /* ligne d'aide de l'exploration, juste au-dessus de la barre rapide */
#define MARGE_AIDE 6              /* fond d'une ligne d'aide autour de son texte */

/*
 * Rectangle de la mini-carte (P31), a droite sous la bande de l'horloge, de HAUT_PANNEAUX a MINI_Y2. En
 * JEU_EXPLORATION, quand le joueur est dans la moitie droite de l'ecran, elle passe a la place symetrique a
 * gauche (affichageRectangleMiniCarte, affichage_zones.h).
 */
#define MINI_X1 920.0f
#define MINI_X2 1264.0f
#define MINI_Y2 392.0f

/* ---------------------------------------------------------------- outils de texte (affichage.c) */

typedef struct {
    float x, y;           /* coin haut-gauche de la zone */
    float largeur;        /* les lignes sont coupees aux espaces pour tenir dans cette largeur */
    float hauteur;        /* les lignes qui ne tiennent pas en hauteur ne sont pas dessinees */
    int echelle;          /* jamais moins que ECHELLE_TEXTE_MIN */
    int alignement;       /* ALLEGRO_ALIGN_LEFT, ALLEGRO_ALIGN_CENTRE ou ALLEGRO_ALIGN_RIGHT */
} ZoneTexte;

typedef struct {
    Action action;        /* touche lue par entreesNomAide (3.6.1) */
    const char *libelle;  /* ce qu'elle fait ici, ex. "Interagir" */
} AideTouche;

/* Echelle effectivement utilisee : jamais inferieure a ECHELLE_TEXTE_MIN (3.6.6). */
int affichageEchelle(int echelle);

/* Texte sur une ligne. (x, y) = point d'ancrage haut selon l'alignement. Sans police ou texte NULL : rien. */
void affichageTexte(const Ressources *r, float x, float y, int echelle, ALLEGRO_COLOR couleur,
                    int alignement, const char *texte);

/* Largeur en pixels du texte a cette echelle ; 0 sans police ou pour NULL. */
int affichageLargeurTexte(const Ressources *r, int echelle, const char *texte);

/* Hauteur d'une ligne a cette echelle (police de 8 pixels agrandie). */
int affichageHauteurLigne(int echelle);

/* Pas d'une ligne a la suivante dans un texte sur plusieurs lignes : hauteur de ligne et interligne. */
int affichagePasLigne(int echelle);

/*
 * Texte sur plusieurs lignes dans la zone (coupure aux espaces ; un mot trop long est coupe entre deux
 * caracteres UTF-8). Si le texte ne tient pas en hauteur, la derniere ligne dessinee se termine par "..."
 * (la coupure est signalee). Retourne la hauteur occupee en pixels. Sans police : rien, retourne 0.
 */
float affichageTexteZone(const Ressources *r, const ZoneTexte *zone, ALLEGRO_COLOR couleur, const char *texte);

/* Nombre de lignes qu'occuperait le texte dans cette largeur, a cette echelle. */
int affichageNbLignes(const Ressources *r, float largeur, int echelle, const char *texte);

/* Ligne d'aide "E : Accepter   Retour : Fuir", centree en x ; une action sans touche est omise (3.6.1). */
void affichageLigneAide(const Ressources *r, const EtatEntrees *e, const AideTouche *aides, int nbAides,
                        float x, float y);

/* Le champ de texte s'il est termine par '\0' dans ses `taille` octets, "" sinon (jamais NULL). */
const char *affichageChampTexte(const char *champ, size_t taille);

/* ---------------------------------------------------------------- formes communes (affichage.c) */

/* Voile noir sur tout l'ecran, opacite de 0 (rien) a 1 (noir), bornee. */
void affichageVoile(float opacite);

/* Rectangle plein avec un bord (epaisseur 0 : sans bord). */
void affichageCadre(float x1, float y1, float x2, float y2, ALLEGRO_COLOR fond, ALLEGRO_COLOR bord,
                    float epaisseur);

/*
 * Bords gauche et droit de la place laissee aux ecrans de l'habillage (duel, message, titre de la pause) :
 * a cote de la mini-carte quand elle est visible (de son cote a elle, gauche ou droite), sinon de BORD_ECRAN
 * a l'autre bord de l'ecran.
 */
void affichagePlaceLibre(const Jeu *jeu, float *gauche, float *droite);

/* ---------------------------------------------------------------- la ville (affichage_monde.c) */

/* Couleur unie d'un sol sur la mini-carte. Hors limites : celle de SOL_VIDE. */
ALLEGRO_COLOR affichageCouleurSol(TypeSol sol);

/* La section du joueur vue par la camera, dessinee avec les planches dans l'ordre de affichage.h. */
void affichageDessinerVille(const Ressources *r, const Jeu *jeu, const EtatEntrees *e);

/*
 * JEU_EXPLORATION : la bulle d'invite au-dessus de la cible (3.4.1) et la jauge de la fouille. Dessinees en
 * dernier, entre HAUT_VUE_LIBRE et BAS_VUE_LIBRE (affichage_zones.h) et a cote de la mini-carte : rien ne
 * les cache.
 */
void affichageDessinerInvite(const Ressources *r, const Jeu *jeu, const EtatEntrees *e);

/* ---------------------------------------------------------------- l'habillage (affichage_hud.c) */

/* Horloge, variation, pieces, barre rapide, message ; en JEU_EXPLORATION, la ligne d'aide. */
void affichageDessinerHabillage(const Ressources *r, const Jeu *jeu, const EtatEntrees *e);

/* La mini-carte (P31) : plan des sections et section courante en reduction. */
void affichageDessinerMiniCarte(const Ressources *r, const Jeu *jeu);

/* Emplacement `indice` de la barre rapide en bas de l'ecran ; hors limites : rectangle nul. */
RectanglePixels affichageCaseRapide(int indice);

/*
 * Nom et quantite d'un objet dans un rectangle (barre rapide, grille de l'inventaire). Retourne 1 si le nom
 * entier est dessine (ou s'il n'y a rien a dessiner), 0 s'il a fallu le couper.
 */
int affichageDessinerObjet(const Ressources *r, const Case *c, RectanglePixels zone);

/* Case `indice` de la grille de l'inventaire complet (0 a NB_CASES - 1) ; hors limites : rectangle nul. */
RectanglePixels affichageCaseGrille(int indice);

/* ---------------------------------------------------------------- les ecrans (affichage_ecrans.c) */

void affichageDessinerInventaire(const Ressources *r, const Jeu *jeu, const EtatEntrees *e);
void affichageDessinerCurseurRapide(const Jeu *jeu);
void affichageDessinerDialogue(const Ressources *r, const Jeu *jeu, const EtatEntrees *e);
void affichageDessinerDuel(const Ressources *r, const Jeu *jeu, const EtatEntrees *e);
void affichageDessinerMenu(const Ressources *r, const Jeu *jeu, const EtatEntrees *e);
void affichageDessinerPresentation(const Ressources *r, const Jeu *jeu, const EtatEntrees *e);
void affichageDessinerFin(const Ressources *r, const Jeu *jeu, const EtatEntrees *e);
void affichageDessinerFondu(const Jeu *jeu);

#endif
