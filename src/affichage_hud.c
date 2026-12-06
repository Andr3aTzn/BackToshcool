#include <math.h>
#include <stdio.h>

#include <allegro5/allegro_primitives.h>

#include "affichage_zones.h"
#include "utilitaires.h"

/*
 * L'habillage : ce qui reste a l'ecran pendant toute la partie (3.1.5, 3.4.2, 3.6.1) et la mini-carte (P31).
 */

/* Horloge, en haut au centre (3.1.5) */
#define ECHELLE_HORLOGE 4
#define HORLOGE_X (LARGEUR_ECRAN / 2.0f)
#define HORLOGE_Y 16.0f
#define HORLOGE_DEMI_LARGEUR 100.0f
#define ECHELLE_VARIATION 3
#define BANDE_HAUT 8.0f           /* haut des pastilles de la bande superieure */
#define BANDE_BAS ((float)MARGE_HAUT_VUE - BANDE_HAUT)   /* la bande du haut tient dans MARGE_HAUT_VUE */

/* Pieces, en haut a gauche (3.4.2) */
#define PIECES_X 16.0f
#define ECHELLE_PIECES 3

/*
 * Barre d'acces rapide, en bas au centre (3.4.2 a). Un objet y prend son icone en haut a gauche et son nom
 * dessous, sur deux lignes : 240 pixels laissent 224 pixels (14 caracteres) au nom.
 */
#define LARGEUR_CASE_RAPIDE 240
#define HAUTEUR_CASE_RAPIDE 80
#define ECART_CASES_RAPIDES 8
#define BAS_BARRE_RAPIDE 12       /* marge sous la barre */
#define ECART_ICONE 4             /* au-dessus de l'icone d'un objet, et entre elle et son nom */

_Static_assert(NB_RAPIDES * LARGEUR_CASE_RAPIDE + (NB_RAPIDES - 1) * ECART_CASES_RAPIDES <= LARGEUR_ECRAN - 32,
               "la barre rapide tient dans l'ecran, a 16 pixels des bords");

/* Message et ligne d'aide */
#define LARGEUR_MESSAGE 1000.0f   /* largeur maximale du texte du message */
#define HAUT_TEXTE_MESSAGE 12.0f  /* du haut de la boite au texte */
#define BAS_TEXTE_MESSAGE 8.0f    /* sous la derniere ligne (qui compte deja un interligne de 4 pixels) */
#define ECART_MESSAGE 8.0f        /* entre la boite et le bord de la zone libre */

/* La ligne d'aide de l'exploration (Y_AIDE_EXPLORATION, fond compris) commence dans la bande du bas. */
_Static_assert((int)Y_AIDE_EXPLORATION - MARGE_AIDE >= HAUTEUR_ECRAN - MARGE_BAS_VUE,
               "la ligne d'aide doit tenir dans la bande du bas");

/*
 * Mini-carte (rectangle dans affichage_interne.h, P31). Dessus la reduction, le plan prend au moins
 * PLAN_HAUTEUR_MIN pixels et au plus PLAN_HAUTEUR_MAX : un quartier de 12 lignes y a des cases de 10 pixels,
 * et la reduction de la section garde environ 50 pixels sous un titre de deux lignes. Un plan haut et etroit
 * aurait la des cases minuscules au milieu d'une largeur vide : il passe alors a gauche, sur toute la hauteur
 * sous le titre, dans au plus LARGEUR_PLAN_COTE pixels, et la reduction a sa droite. Le quartier (4 colonnes
 * sur 8 lignes, P58) y a des cases de 23 pixels, et sa reduction 2,55 pixels par tuile au lieu de 1,2.
 */
#define PLAN_HAUTEUR_MIN 80.0f
#define PLAN_HAUTEUR_MAX 120.0f
#define LARGEUR_PLAN_COTE 120.0f  /* la reduction garde plus de la moitie de la largeur du panneau */
#define LIGNES_TITRE_MINI 2       /* titre de la section : au-dela de deux lignes, il est coupe par "..." */
#define ECART_TITRE_MINI 6.0f     /* entre le titre de la section et sa reduction */
#define RAYON_MIN_REPERE 4.0f     /* le repere du joueur reste visible sur une grande section */
#define TAILLE_MAX_CASE_PLAN 40.0
#define ECART_PLAN 3.0            /* retrait maximal de chaque cote d'une case du plan */
#define EPAISSEUR_REVELEE 2.0f    /* anneau de la section revelee, trace dans l'ecart entre les cases */
#define COULEUR_SECTION al_map_rgb(78, 86, 104)
#define COULEUR_DECOR_MINI al_map_rgb(96, 74, 66)
/*
 * Stations Velo'v (3.2.2). Sur le plan, un carre dans le coin haut-droit de la case : la moitie de son cote,
 * au moins 3 pixels, mais un pixel de moins que la case, sauf sur une case d'un seul pixel : le repere la
 * remplit alors, sauf celle du joueur, qui n'en recoit pas. Le reste de la case garde la couleur de la
 * section (le bleu et le bord blanc du joueur). Dans la reduction, un carre d'au moins 6 pixels.
 */
#define PART_REPERE_STATION 0.5f
#define COTE_MIN_REPERE_STATION 3.0f
#define COTE_MIN_STATION_REDUITE 6.0f

/* Place du plan des sections dans la mini-carte. */
typedef struct {
    double x, y;      /* coin haut-gauche de la case de colonne 0 et de ligne 0 */
    double taille;    /* cote d'une case, en pixels entiers : toutes les cases sont egales */
    double ecart;     /* retrait de chaque cote d'une case, en pixels entiers : les cases restent separees */
    double largeur;   /* largeur des cases mises bout a bout */
    float hauteur;    /* hauteur prise par le plan, de PLAN_HAUTEUR_MIN a la hauteur permise */
} PlanSections;

/* ---------------------------------------------------------------- bande superieure */

/* Horloge MM:SS ; en alerte, rouge et dessinee seulement quand tempsHorlogeVisible (clignotement, 3.1.5). */
static void affichageDessinerHorloge(const Ressources *r, const CompteARebours *chrono) {
    char texte[16];
    ALLEGRO_COLOR couleur = tempsEnAlerte(chrono) ? COULEUR_ALERTE : COULEUR_TEXTE;

    affichageCadre(HORLOGE_X - HORLOGE_DEMI_LARGEUR, BANDE_HAUT, HORLOGE_X + HORLOGE_DEMI_LARGEUR, BANDE_BAS,
                   COULEUR_PANNEAU, COULEUR_BORD, EPAISSEUR_BORD);
    if (!tempsHorlogeVisible(chrono)) {
        return;
    }
    tempsFormater(chrono, texte, sizeof texte);
    affichageTexte(r, HORLOGE_X, HORLOGE_Y, ECHELLE_HORLOGE, couleur, ALLEGRO_ALIGN_CENTRE, texte);
}

/* Variation de temps ("-15 s") a droite de l'horloge, tant que tempsFormaterVariation en donne une. */
static void affichageDessinerVariation(const Ressources *r, const CompteARebours *chrono) {
    char texte[16];
    float x = HORLOGE_X + HORLOGE_DEMI_LARGEUR + MARGE;
    float largeur;

    if (!tempsFormaterVariation(chrono, texte, sizeof texte)) {
        return;
    }
    largeur = (float)affichageLargeurTexte(r, ECHELLE_VARIATION, texte);
    affichageCadre(x, BANDE_HAUT, x + largeur + 2.0f * MARGE, BANDE_BAS, COULEUR_PANNEAU, COULEUR_BORD,
                   EPAISSEUR_BORD);
    affichageTexte(r, x + MARGE, (BANDE_HAUT + BANDE_BAS - (float)affichageHauteurLigne(ECHELLE_VARIATION)) / 2.0f,
                   ECHELLE_VARIATION, chrono->variation < 0.0 ? COULEUR_ALERTE : COULEUR_GAIN,
                   ALLEGRO_ALIGN_LEFT, texte);
}

/* Compteur de pieces, affiche en permanence (3.4.2) : l'icone de la piece et le nombre. */
static void affichageDessinerPieces(const Ressources *r, int argent) {
    char texte[16];
    float largeur;
    float milieu = (BANDE_HAUT + BANDE_BAS) / 2.0f;

    snprintf(texte, sizeof texte, "%d", argent);
    largeur = (float)affichageLargeurTexte(r, ECHELLE_PIECES, texte);
    affichageCadre(PIECES_X, BANDE_HAUT, PIECES_X + 3.0f * MARGE + TAILLE_SPRITE + largeur, BANDE_BAS,
                   COULEUR_PANNEAU, COULEUR_BORD, EPAISSEUR_BORD);
    affichageDessinerIcone(r, PIECE_OBJET, PIECES_X + MARGE, milieu - TAILLE_SPRITE / 2.0f, TEINTE_NORMALE);
    affichageTexte(r, PIECES_X + 2.0f * MARGE + TAILLE_SPRITE,
                   milieu - (float)affichageHauteurLigne(ECHELLE_PIECES) / 2.0f, ECHELLE_PIECES, COULEUR_TEXTE,
                   ALLEGRO_ALIGN_LEFT, texte);
}

/* ---------------------------------------------------------------- barre rapide */

RectanglePixels affichageCaseRapide(int indice) {
    RectanglePixels zone = { 0, 0, 0, 0 };
    int largeurBarre = NB_RAPIDES * LARGEUR_CASE_RAPIDE + (NB_RAPIDES - 1) * ECART_CASES_RAPIDES;

    if (indice < 0 || indice >= NB_RAPIDES) {
        return zone;
    }
    zone.x = (LARGEUR_ECRAN - largeurBarre) / 2 + indice * (LARGEUR_CASE_RAPIDE + ECART_CASES_RAPIDES);
    zone.y = HAUTEUR_ECRAN - BAS_BARRE_RAPIDE - HAUTEUR_CASE_RAPIDE;
    zone.largeur = LARGEUR_CASE_RAPIDE;
    zone.hauteur = HAUTEUR_CASE_RAPIDE;
    return zone;
}

int affichageDessinerObjet(const Ressources *r, const Case *c, RectanglePixels zone) {
    char quantite[16];
    ZoneTexte nom;
    int ligne = affichageHauteurLigne(ECHELLE_TEXTE_MIN);
    float hauteurNom;

    if (c == NULL || c->type == OBJET_AUCUN || c->quantite <= 0) {
        return 1;
    }
    /* l'icone en haut a gauche, la quantite a sa droite, le nom dessous sur toute la largeur */
    affichageDessinerIcone(r, c->type, (float)(zone.x + MARGE / 2), (float)(zone.y + ECART_ICONE), TEINTE_NORMALE);
    nom.x = (float)(zone.x + MARGE / 2);
    nom.y = (float)(zone.y + 2 * ECART_ICONE + TAILLE_SPRITE);
    nom.largeur = (float)(zone.largeur - MARGE);
    nom.hauteur = (float)(zone.hauteur - 3 * ECART_ICONE - TAILLE_SPRITE);
    nom.echelle = ECHELLE_TEXTE_MIN;
    nom.alignement = ALLEGRO_ALIGN_LEFT;
    hauteurNom = affichageTexteZone(r, &nom, COULEUR_TEXTE, objetNom(c->type));
    snprintf(quantite, sizeof quantite, "x%d", c->quantite);
    affichageTexte(r, (float)(zone.x + zone.largeur - MARGE / 2),
                   (float)(zone.y + ECART_ICONE) + (TAILLE_SPRITE - (float)ligne) / 2.0f, ECHELLE_TEXTE_MIN,
                   COULEUR_SURBRILLANCE, ALLEGRO_ALIGN_RIGHT, quantite);
    return hauteurNom >= (float)(affichageNbLignes(r, nom.largeur, nom.echelle, objetNom(c->type))
                                 * affichagePasLigne(nom.echelle));
}

/* NB_RAPIDES emplacements, nom et quantite de chaque objet, l'emplacement actif entoure (3.4.2 a). */
static void affichageDessinerBarreRapide(const Ressources *r, const Jeu *jeu) {
    int i;

    for (i = 0; i < NB_RAPIDES; i++) {
        RectanglePixels zone = affichageCaseRapide(i);
        float x1 = (float)zone.x;
        float y1 = (float)zone.y;
        float x2 = (float)(zone.x + zone.largeur);
        float y2 = (float)(zone.y + zone.hauteur);

        affichageCadre(x1, y1, x2, y2, COULEUR_PANNEAU, COULEUR_BORD, EPAISSEUR_BORD);
        affichageDessinerObjet(r, &jeu->inventaire.rapide[i], zone);
        if (i == jeu->rapideActif) {
            al_draw_rectangle(x1 - 4.0f, y1 - 4.0f, x2 + 4.0f, y2 + 4.0f, COULEUR_SURBRILLANCE, EPAISSEUR_SELECTION);
        }
    }
}

/* ---------------------------------------------------------------- message et aide */

/* Met la boite (texte deja mesure) avec son haut en `haut`. */
static void affichagePlacerBoite(BoiteMessage *boite, float haut) {
    boite->cadre.y1 = haut;
    boite->texte.y = haut + HAUT_TEXTE_MESSAGE;
    boite->cadre.y2 = boite->texte.y + boite->texte.hauteur + BAS_TEXTE_MESSAGE;
}

/*
 * Centre dans la place laissee par la mini-carte ; la boite prend la hauteur de toutes ses lignes (un message
 * de MAX_TEXTE - 1 caracteres tient entier), sans depasser la moitie de la zone libre.
 */
int affichageBoiteMessage(const Ressources *r, const Jeu *jeu, BoiteMessage *boite) {
    const char *message;
    float pas = (float)affichagePasLigne(ECHELLE_TEXTE_MIN);
    float hauteurMax = HAUTEUR_ZONE_LIBRE / 2.0f - HAUT_TEXTE_MESSAGE - BAS_TEXTE_MESSAGE;
    RectangleEcran joueur;
    float largeur;
    float largeurMax;
    float gauche;
    float droite;

    if (jeu == NULL || boite == NULL) {
        return 0;
    }
    message = affichageChampTexte(jeu->message, sizeof jeu->message);
    if (message[0] == '\0') {
        return 0;
    }
    affichagePlaceLibre(jeu, &gauche, &droite);
    largeurMax = droite - gauche - 2.0f * MARGE;
    largeurMax = largeurMax < LARGEUR_MESSAGE ? largeurMax : LARGEUR_MESSAGE;
    largeur = (float)affichageLargeurTexte(r, ECHELLE_TEXTE_MIN, message);
    largeur = largeur < largeurMax ? largeur : largeurMax;
    boite->texte.x = (gauche + droite - largeur) / 2.0f;
    boite->texte.largeur = largeur;
    boite->texte.hauteur = (float)affichageNbLignes(r, largeur, ECHELLE_TEXTE_MIN, message) * pas;
    boite->texte.hauteur = boite->texte.hauteur < hauteurMax ? boite->texte.hauteur : hauteurMax;
    boite->texte.echelle = ECHELLE_TEXTE_MIN;
    boite->texte.alignement = ALLEGRO_ALIGN_CENTRE;
    boite->cadre.x1 = boite->texte.x - MARGE;
    boite->cadre.x2 = boite->texte.x + largeur + MARGE;
    affichagePlacerBoite(boite, HAUT_VUE_LIBRE);
    if (jeu->etat != JEU_EXPLORATION && jeu->etat != JEU_PORTE) {
        return 1;
    }
    /* la ville seule : au-dessus de la bande du bas, sauf si le joueur ou sa cible sont dessous */
    affichagePlacerBoite(boite, BAS_VUE_LIBRE - ECART_MESSAGE - (boite->cadre.y2 - boite->cadre.y1));
    if (affichagePlaceJoueur(jeu, &joueur) && affichageSeRecouvrent(&boite->cadre, &joueur)) {
        affichagePlacerBoite(boite, HAUT_VUE_LIBRE + ECART_MESSAGE);
    }
    return 1;
}

/* Le message du jeu tant qu'il n'est pas vide, a la place que donne affichageBoiteMessage. */
static void affichageDessinerMessage(const Ressources *r, const Jeu *jeu) {
    BoiteMessage boite;

    if (!affichageBoiteMessage(r, jeu, &boite)) {
        return;
    }
    affichageCadre(boite.cadre.x1, boite.cadre.y1, boite.cadre.x2, boite.cadre.y2, COULEUR_PANNEAU,
                   COULEUR_SURBRILLANCE, EPAISSEUR_BORD);
    affichageTexteZone(r, &boite.texte, COULEUR_TEXTE, affichageChampTexte(jeu->message, sizeof jeu->message));
}

/* Ligne d'aide de l'exploration : les touches suivent le dernier peripherique utilise (3.6.1, 3.6.6). */
static void affichageDessinerAideExploration(const Ressources *r, const EtatEntrees *e) {
    static const AideTouche AIDES[] = {
        { ACT_INTERAGIR, "Interagir" },
        { ACT_INVENTAIRE, "Inventaire" },
        { ACT_MINICARTE, "Mini-carte" },
        { ACT_PAUSE, "Pause" }
    };

    affichageLigneAide(r, e, AIDES, (int)(sizeof AIDES / sizeof AIDES[0]), LARGEUR_ECRAN / 2.0f,
                       Y_AIDE_EXPLORATION);
}

/* ---------------------------------------------------------------- mini-carte (P31) */

/* Nombre de colonnes et de lignes du plan (sections placees seulement). 0 si aucune section n'est placee. */
static int affichagePlanDimensions(const Monde *monde, double *nbColonnes, double *nbLignes) {
    int maxColonne = -1;
    int maxLigne = -1;
    int i;

    for (i = 0; i < monde->nbSections; i++) {
        const Section *s = &monde->sections[i];

        if (s->colonne >= 0 && s->ligne >= 0) {
            maxColonne = s->colonne > maxColonne ? s->colonne : maxColonne;
            maxLigne = s->ligne > maxLigne ? s->ligne : maxLigne;
        }
    }
    /* en double : une colonne egale a INT_MAX ne deborde pas */
    *nbColonnes = (double)maxColonne + 1.0;
    *nbLignes = (double)maxLigne + 1.0;
    return maxColonne >= 0;
}

/*
 * Place du plan, centre dans `largeur` (sa hauteur vaut PLAN_HAUTEUR_MIN s'il n'y a rien a dessiner). La
 * taille des cases s'adapte au nombre de colonnes (dans la largeur) et de lignes (dans `hauteurMax`, au moins
 * PLAN_HAUTEUR_MIN), sans depasser TAILLE_MAX_CASE_PLAN ; elle est arrondie au pixel pour que plus de cent
 * cases restent egales et separees. Retourne 0 si aucune section n'est placee ou si une case n'aurait pas un
 * pixel.
 */
static int affichagePlanCalculer(const Monde *monde, float x, float y, float largeur, float hauteurMax,
                                 PlanSections *plan) {
    double nbColonnes;
    double nbLignes;
    double taille;

    plan->hauteur = PLAN_HAUTEUR_MIN;
    if (monde->sections == NULL || !affichagePlanDimensions(monde, &nbColonnes, &nbLignes)) {
        return 0;
    }
    hauteurMax = hauteurMax < PLAN_HAUTEUR_MIN ? PLAN_HAUTEUR_MIN : hauteurMax;
    taille = largeur / nbColonnes < hauteurMax / nbLignes ? largeur / nbColonnes : hauteurMax / nbLignes;
    taille = floor(borner(taille, 0.0, TAILLE_MAX_CASE_PLAN));
    if (taille < 1.0) {
        return 0;
    }
    plan->taille = taille;
    /* un dixieme de la case de chaque cote, au moins un pixel tant qu'il reste deux pixels de case */
    plan->ecart = borner(floor(taille / 10.0), 1.0, ECART_PLAN);
    if (taille < 2.0 * plan->ecart + 2.0) {
        plan->ecart = 0.0;
    }
    plan->largeur = taille * nbColonnes;
    plan->hauteur = (float)borner(taille * nbLignes, PLAN_HAUTEUR_MIN, hauteurMax);
    plan->x = x + floor((largeur - plan->largeur) / 2.0);
    plan->y = y + floor((plan->hauteur - taille * nbLignes) / 2.0);
    return 1;
}

/* Rectangle rempli de la case d'une section placee sur le plan (retrait compris). */
static RectangleEcran affichageCasePlan(const PlanSections *plan, const Section *s) {
    RectangleEcran c;

    c.x1 = (float)(plan->x + s->colonne * plan->taille + plan->ecart);
    c.y1 = (float)(plan->y + s->ligne * plan->taille + plan->ecart);
    c.x2 = (float)(plan->x + (s->colonne + 1.0) * plan->taille - plan->ecart);
    c.y2 = (float)(plan->y + (s->ligne + 1.0) * plan->taille - plan->ecart);
    return c;
}

/*
 * La section revelee par l'indice (journal.sectionCarteRevelee, 3.4.3) : un anneau jaune dans l'ecart autour
 * de sa case. Il ne couvre pas la case : sa couleur (celle du joueur s'il y est) reste visible, meme petite.
 */
static void affichageDessinerSectionRevelee(const Jeu *jeu, const PlanSections *plan) {
    const Section *s = mondeSection(jeu->monde, jeu->journal.sectionCarteRevelee);
    float demi = EPAISSEUR_REVELEE / 2.0f;
    RectangleEcran c;

    if (s == NULL || s->colonne < 0 || s->ligne < 0) {
        return;
    }
    c = affichageCasePlan(plan, s);
    al_draw_rectangle(c.x1 - demi, c.y1 - demi, c.x2 + demi, c.y2 + demi, COULEUR_SURBRILLANCE, EPAISSEUR_REVELEE);
}

/* 1 si l'element `indiceElement` est une station Velo'v posee dans la grille de la section. */
static int affichageEstStation(const Section *s, int indiceElement) {
    const Element *e = &s->elements[indiceElement];

    return e->type == ELEM_STATION_VELO && sectionDansLimites(s, e->x, e->y);
}

/* 1 si la section contient au moins une station Velo'v. */
static int affichageSectionAStation(const Section *s) {
    int i;

    if (s->elements == NULL) {
        return 0;
    }
    for (i = 0; i < s->nbElements; i++) {
        if (affichageEstStation(s, i)) {
            return 1;
        }
    }
    return 0;
}

/*
 * Repere d'une section a station sur le plan (3.2.2) : un carre COULEUR_STATION dans le coin haut-droit.
 * Sur une case d'au moins 2 pixels, il laisse au moins une colonne et une ligne de la couleur de la case.
 * Sur une case d'un seul pixel, il la remplit (la section a station reste visible), sauf celle du joueur,
 * qui garde son reperage (affichage.h) et ne recoit pas de repere.
 */
static void affichageDessinerRepereStation(const RectangleEcran *c, int joueur) {
    float largeur = c->x2 - c->x1;
    float cote = floorf(largeur * PART_REPERE_STATION);
    float limite = largeur >= 2.0f ? largeur - 1.0f : (joueur ? 0.0f : largeur);

    cote = cote < COTE_MIN_REPERE_STATION ? COTE_MIN_REPERE_STATION : cote;
    cote = cote > limite ? limite : cote;
    if (cote <= 0.0f) {
        return;
    }
    al_draw_filled_rectangle(c->x2 - cote, c->y1, c->x2, c->y1 + cote, COULEUR_STATION);
}

/*
 * Les marques posees sur les cases : le repere rouge de chaque section a station, puis le carre dore de la
 * section de l'entree de l'ECE. Dessinees apres l'anneau de la section revelee : quand les cases se touchent
 * (ecart nul, plan de plus de cent sections), cet anneau deborde sur ses voisines et couvrirait le repere de
 * la section a sa gauche.
 */
static void affichageDessinerMarquesPlan(const Jeu *jeu, const PlanSections *plan) {
    const Monde *monde = jeu->monde;
    PositionTuile ecole;
    int aEcole = mondeTrouverEcole(monde, &ecole);
    int i;

    for (i = 0; i < monde->nbSections; i++) {
        const Section *s = &monde->sections[i];
        RectangleEcran c;

        if (s->colonne < 0 || s->ligne < 0) {
            continue;
        }
        c = affichageCasePlan(plan, s);
        if (affichageSectionAStation(s)) {
            affichageDessinerRepereStation(&c, i == jeu->joueur.section);
        }
        if (aEcole && ecole.section == i) {
            float cx = (c.x1 + c.x2) / 2.0f;
            float cy = (c.y1 + c.y2) / 2.0f;
            float d = (c.x2 - c.x1) / 5.0f;

            al_draw_filled_rectangle(cx - d, cy - d, cx + d, cy + d, COULEUR_ECOLE);
        }
    }
}

/*
 * Le plan des sections, placees par colonne et ligne : la section du joueur remplie de sa couleur et bordee
 * de blanc, puis l'anneau de la section revelee (aucune case voisine ne le couvre), puis les marques des cases
 * (stations en rouge, entree de l'ECE en or), qu'aucun anneau ne couvre. Cases jointives : le repere d'une
 * voisine peut couvrir un bout de l'anneau, qui reste visible sur ses autres cotes.
 */
static void affichageDessinerPlan(const Jeu *jeu, const PlanSections *plan) {
    const Monde *monde = jeu->monde;
    int i;

    for (i = 0; i < monde->nbSections; i++) {
        const Section *s = &monde->sections[i];
        int joueur = i == jeu->joueur.section;
        RectangleEcran c;

        if (s->colonne < 0 || s->ligne < 0) {
            continue;
        }
        c = affichageCasePlan(plan, s);
        affichageCadre(c.x1, c.y1, c.x2, c.y2, joueur ? COULEUR_JOUEUR : COULEUR_SECTION,
                       joueur ? COULEUR_TEXTE : COULEUR_BORD, 1.0f);
    }
    affichageDessinerSectionRevelee(jeu, plan);
    affichageDessinerMarquesPlan(jeu, plan);
}

/*
 * Categorie de couleur d'une tuile en reduction : l'entree de l'ECE, un decor qui bloque, sinon son sol
 * (la valeur de TypeSol). Deux tuiles de meme categorie ont la meme couleur.
 */
#define REDUIT_ECOLE (-1)
#define REDUIT_DECOR (-2)
#define REDUIT_FIN (-3)           /* apres la derniere tuile d'une ligne : ferme le dernier rectangle */

static int affichageCategorieReduite(const Section *s, int x, int y) {
    TypeDecor decor = sectionDecor(s, x, y);

    if (decor == DECOR_ENTREE_ECOLE) {
        return REDUIT_ECOLE;
    }
    if (decorBloque(decor)) {
        return REDUIT_DECOR;
    }
    return (int)sectionSol(s, x, y);
}

/* Couleur d'une categorie : l'or pour l'entree de l'ECE, un brun pour un decor qui bloque, sinon le sol. */
static ALLEGRO_COLOR affichageCouleurReduite(int categorie) {
    if (categorie == REDUIT_ECOLE) {
        return COULEUR_ECOLE;
    }
    if (categorie == REDUIT_DECOR) {
        return COULEUR_DECOR_MINI;
    }
    return affichageCouleurSol((TypeSol)categorie);
}

/*
 * Les tuiles de la section en reduction, ligne par ligne. Les tuiles voisines de meme couleur sont dessinees
 * en un seul rectangle : une section de 80 x 60 tuiles demande ainsi quelques centaines de rectangles par
 * image, au lieu de 4 800.
 */
static void affichageDessinerTuilesReduites(const Section *s, float ox, float oy, float pas) {
    int tx;
    int ty;

    for (ty = 0; ty < s->hauteur; ty++) {
        int debut = 0;
        int categorie = affichageCategorieReduite(s, 0, ty);

        for (tx = 1; tx <= s->largeur; tx++) {
            int suivante = tx < s->largeur ? affichageCategorieReduite(s, tx, ty) : REDUIT_FIN;

            if (suivante != categorie) {
                al_draw_filled_rectangle(ox + (float)debut * pas, oy + (float)ty * pas, ox + (float)tx * pas,
                                         oy + (float)(ty + 1) * pas, affichageCouleurReduite(categorie));
                debut = tx;
                categorie = suivante;
            }
        }
    }
}

/*
 * Un carre de demi-cote `demi` centre en (cx, cy), coupe au rectangle de la reduction : sur une tuile du bord,
 * ce carre, plus grand que la tuile reduite, ne deborde pas sur le fond du panneau.
 */
static void affichageCarreReduit(const RectangleEcran *reduction, float cx, float cy, float demi,
                                 ALLEGRO_COLOR couleur) {
    float x1 = cx - demi < reduction->x1 ? reduction->x1 : cx - demi;
    float y1 = cy - demi < reduction->y1 ? reduction->y1 : cy - demi;
    float x2 = cx + demi > reduction->x2 ? reduction->x2 : cx + demi;
    float y2 = cy + demi > reduction->y2 ? reduction->y2 : cy + demi;

    if (x1 < x2 && y1 < y2) {
        al_draw_filled_rectangle(x1, y1, x2, y2, couleur);
    }
}

/* La route du plan (jeu->chemin, P34) : les tuiles qui sont dans cette section. */
static void affichageDessinerRoute(const Jeu *jeu, const RectangleEcran *reduction, float pas) {
    int n = bornerEntier(jeu->longueurChemin, 0, MAX_CHEMIN);
    float demi = pas / 4.0f < 1.5f ? 1.5f : pas / 4.0f;
    int k;

    if (jeu->chemin == NULL) {
        return;
    }
    for (k = 0; k < n; k++) {
        const PositionTuile *t = &jeu->chemin[k];
        float cx = reduction->x1 + ((float)t->x + 0.5f) * pas;
        float cy = reduction->y1 + ((float)t->y + 0.5f) * pas;

        if (t->section == jeu->joueur.section) {
            affichageCarreReduit(reduction, cx, cy, demi, COULEUR_SURBRILLANCE);
        }
    }
}

/*
 * Les stations Velo'v de la section en reduction (3.2.2) : un carre COULEUR_STATION centre sur chaque tuile
 * de station, d'au moins COTE_MIN_STATION_REDUITE pixels, pour qu'on la repere meme quand la tuile reduite est
 * plus petite (2,55 pixels dans la reduction du quartier).
 */
static void affichageDessinerStationsReduites(const Section *s, const RectangleEcran *reduction, float pas) {
    float demi = (pas < COTE_MIN_STATION_REDUITE ? COTE_MIN_STATION_REDUITE : pas) / 2.0f;
    int i;

    if (s->elements == NULL) {
        return;
    }
    for (i = 0; i < s->nbElements; i++) {
        if (affichageEstStation(s, i)) {
            float cx = reduction->x1 + ((float)s->elements[i].x + 0.5f) * pas;
            float cy = reduction->y1 + ((float)s->elements[i].y + 0.5f) * pas;

            affichageCarreReduit(reduction, cx, cy, demi, COULEUR_STATION);
        }
    }
}

/* Hauteur que prend un titre de LIGNES_TITRE_MINI lignes avant la reduction (le pas compte un interligne de trop). */
static float affichageHauteurTitreMini(void) {
    int ligne = affichageHauteurLigne(ECHELLE_TEXTE_MIN);
    int pasLigne = affichagePasLigne(ECHELLE_TEXTE_MIN);

    return (float)(LIGNES_TITRE_MINI * pasLigne - (pasLigne - ligne)) + ECART_TITRE_MINI;
}

/*
 * Le titre affiche au joueur (Section.titre), sur LIGNES_TITRE_MINI lignes : plus long, il est coupe aux
 * espaces et finit par "..." (affichageTexteZone). Retourne ce qu'il prend avant la reduction, qui commence
 * sous sa derniere ligne.
 */
static float affichageDessinerTitreMini(const Ressources *r, const Section *s, float x, float y, float largeur) {
    int ligne = affichageHauteurLigne(ECHELLE_TEXTE_MIN);
    ZoneTexte titre = { x, y, largeur, (float)(ligne + (LIGNES_TITRE_MINI - 1) * affichagePasLigne(ECHELLE_TEXTE_MIN)),
                        ECHELLE_TEXTE_MIN, ALLEGRO_ALIGN_CENTRE };

    return affichageTexteZone(r, &titre, COULEUR_TEXTE, affichageChampTexte(s->titre, sizeof s->titre))
           - (float)(affichagePasLigne(ECHELLE_TEXTE_MIN) - ligne) + ECART_TITRE_MINI;
}

/*
 * La section courante en reduction, centree dans son rectangle : ses tuiles, la route, les stations, et
 * par-dessus tout la position du joueur.
 */
static void affichageDessinerCarteReduite(const Jeu *jeu, const Section *s, float x, float y, float largeur,
                                          float hauteur) {
    RectangleEcran reduction;
    float pas;
    float rayon;
    float ox;
    float oy;

    if (s->largeur <= 0 || s->hauteur <= 0 || largeur <= 0.0f || hauteur <= 0.0f) {
        return;
    }
    pas = largeur / (float)s->largeur < hauteur / (float)s->hauteur ? largeur / (float)s->largeur
                                                                    : hauteur / (float)s->hauteur;
    ox = x + (largeur - pas * (float)s->largeur) / 2.0f;
    oy = y + (hauteur - pas * (float)s->hauteur) / 2.0f;
    reduction.x1 = ox;
    reduction.y1 = oy;
    reduction.x2 = ox + pas * (float)s->largeur;
    reduction.y2 = oy + pas * (float)s->hauteur;
    affichageDessinerTuilesReduites(s, ox, oy, pas);
    affichageDessinerRoute(jeu, &reduction, pas);
    affichageDessinerStationsReduites(s, &reduction, pas);
    /* le repere du joueur reste dans la reduction, meme si sa position est hors de la section */
    ox += (float)borner(jeu->joueur.x, 0.0, s->largeur) * pas;
    oy += (float)borner(jeu->joueur.y, 0.0, s->hauteur) * pas;
    rayon = pas * 0.6f < RAYON_MIN_REPERE ? RAYON_MIN_REPERE : pas * 0.6f;
    al_draw_filled_circle(ox, oy, rayon, COULEUR_JOUEUR);
    al_draw_circle(ox, oy, rayon, COULEUR_TEXTE, EPAISSEUR_BORD);
}

/*
 * 1 si le plan a gauche, dans LARGEUR_PLAN_COTE pixels et `hauteur` (sous le titre), a de plus grandes cases
 * que dessus la reduction : un plan haut et etroit. Le plan dessus reste le choix a cases egales.
 */
static int affichagePlanACote(const Monde *monde, float largeur, float hauteur) {
    PlanSections dessus;
    PlanSections cote;
    int aDessus = affichagePlanCalculer(monde, 0.0f, 0.0f, largeur, PLAN_HAUTEUR_MAX, &dessus);

    if (!affichagePlanCalculer(monde, 0.0f, 0.0f, LARGEUR_PLAN_COTE, hauteur, &cote)) {
        return 0;
    }
    return !aDessus || cote.taille > dessus.taille;
}

/*
 * Plan haut et etroit : le titre sur toute la largeur, puis le plan a gauche, un trait vertical et la reduction
 * a droite, tous deux sous le titre jusqu'en bas du panneau.
 */
static void affichageDessinerMiniCarteACote(const Ressources *r, const Jeu *jeu, float x, float y, float largeur,
                                            float hauteur) {
    const Section *s = mondeSection(jeu->monde, jeu->joueur.section);
    float titre = affichageHauteurTitreMini();
    PlanSections plan;
    float xReduction;

    if (s != NULL && (s->largeur <= 0 || s->hauteur <= 0)) {
        s = NULL;
    }
    if (s != NULL) {
        affichageDessinerTitreMini(r, s, x, y, largeur);
    }
    if (!affichagePlanCalculer(jeu->monde, x, y + titre, LARGEUR_PLAN_COTE, hauteur - titre, &plan)) {
        return;
    }
    /* colle au bord gauche : toute la place laissee par le plan va a la reduction */
    plan.x = x;
    affichageDessinerPlan(jeu, &plan);
    xReduction = x + (float)plan.largeur + MARGE;
    al_draw_line(xReduction - MARGE / 2.0f, y + titre, xReduction - MARGE / 2.0f, y + hauteur, COULEUR_BORD, 1.0f);
    if (s != NULL) {
        affichageDessinerCarteReduite(jeu, s, xReduction, y + titre, x + largeur - xReduction, hauteur - titre);
    }
}

/*
 * La mini-carte a sa place (affichageRectangleMiniCarte) : a droite, ou a gauche quand le joueur est a droite.
 * Le plan dessus, puis le titre et la reduction, qui suivent le plan (sa hauteur depend du nombre de lignes) ;
 * ou bien le plan a cote (affichagePlanACote).
 */
void affichageDessinerMiniCarte(const Ressources *r, const Jeu *jeu) {
    RectangleEcran cadre;
    PlanSections plan;
    const Section *s;
    float x;
    float largeur;
    float yReduction;

    if (jeu == NULL || jeu->monde == NULL) {
        return;
    }
    cadre = affichageRectangleMiniCarte(jeu);
    x = cadre.x1 + MARGE;
    largeur = cadre.x2 - cadre.x1 - 2.0f * MARGE;
    affichageCadre(cadre.x1, cadre.y1, cadre.x2, cadre.y2, COULEUR_PANNEAU, COULEUR_BORD, EPAISSEUR_BORD);
    if (affichagePlanACote(jeu->monde, largeur, cadre.y2 - cadre.y1 - 2.0f * MARGE - affichageHauteurTitreMini())) {
        affichageDessinerMiniCarteACote(r, jeu, x, cadre.y1 + MARGE, largeur, cadre.y2 - cadre.y1 - 2.0f * MARGE);
        return;
    }
    if (affichagePlanCalculer(jeu->monde, x, cadre.y1 + MARGE, largeur, PLAN_HAUTEUR_MAX, &plan)) {
        affichageDessinerPlan(jeu, &plan);
    }
    yReduction = cadre.y1 + MARGE + plan.hauteur + MARGE;
    al_draw_line(x, yReduction - MARGE / 2.0f, x + largeur, yReduction - MARGE / 2.0f, COULEUR_BORD, 1.0f);
    s = mondeSection(jeu->monde, jeu->joueur.section);
    if (s != NULL && s->largeur > 0 && s->hauteur > 0) {
        yReduction += affichageDessinerTitreMini(r, s, x, yReduction, largeur);
        affichageDessinerCarteReduite(jeu, s, x, yReduction, largeur, cadre.y2 - MARGE - yReduction);
    }
}

void affichageDessinerHabillage(const Ressources *r, const Jeu *jeu, const EtatEntrees *e) {
    if (jeu == NULL) {
        return;
    }
    affichageDessinerHorloge(r, &jeu->chrono);
    affichageDessinerVariation(r, &jeu->chrono);
    affichageDessinerPieces(r, jeu->inventaire.argent);
    affichageDessinerBarreRapide(r, jeu);
    affichageDessinerMessage(r, jeu);
    if (jeu->etat == JEU_EXPLORATION) {
        affichageDessinerAideExploration(r, e);
    }
}
