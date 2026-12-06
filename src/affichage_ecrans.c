#include <math.h>
#include <stdio.h>
#include <string.h>

#include <allegro5/allegro_primitives.h>

#include "affichage_interne.h"
#include "utilitaires.h"

/*
 * Les ecrans qui se dessinent par-dessus la ville (inventaire, dialogue, duel, pause, fins) ou a sa place
 * (menu principal, presentation). Icones et portraits viennent des planches (affichage.h).
 */

#define PANNEAU_X1 40.0f
#define PANNEAU_X2 1240.0f
#define ECHELLE_TITRE 3
#define PAS_LIGNE ((float)affichagePasLigne(ECHELLE_TEXTE_MIN))   /* interligne compris */

/*
 * Inventaire complet (3.4.2 b). Une case de 192 pixels laisse 176 pixels au nom : 11 caracteres par ligne,
 * si bien que chaque nom du catalogue tient sur les deux lignes de la case ("Boisson / énergisante"). La
 * case fait 80 pixels de haut, comme celles de la barre rapide : l'icone au-dessus, le nom dessous.
 */
#define GRILLE_X 56
#define GRILLE_Y 184
#define LARGEUR_CASE 192
#define HAUTEUR_CASE 80
#define ECART_CASES 8
#define COULEUR_CASE al_map_rgb(46, 54, 72)   /* fond d'une case de la grille et de la carte trouvee */
#define LARGEUR_GRILLE (NB_COLONNES_INVENTAIRE * (LARGEUR_CASE + ECART_CASES) - ECART_CASES)
#define CARTE_Y1 448.0f           /* sous la grille, qui finit en y = 440 */
#define CARTE_Y2 504.0f
#define ARGENT_Y 520.0f
#define AIDE_INVENTAIRE_Y 584.0f
#define JOURNAL_X 864.0f          /* a droite de la grille, qui finit en x = 848 */
#define LARGEUR_JOURNAL (PANNEAU_X2 - MARGE - JOURNAL_X)
#define BAS_JOURNAL (BAS_PANNEAUX - MARGE / 2.0f)
#define CONFIRMATION_DEMI_LARGEUR 300.0f
#define CONFIRMATION_Y1 250.0f
#define CONFIRMATION_Y2 350.0f

/*
 * Fond d'un texte ecrit directement sur la ville assombrie (titres de la pause, tableau des controles en pause,
 * noms et resultat du duel) : la teinte du fond de la ligne d'aide (FOND_AIDE, affichage.c), mais opaque, pour
 * que rien de la ville (PNJ, decor) ne se voie entre les lettres. Il deborde des lettres (leur encre, pas leur
 * largeur d'avance : affichageEncreLigne) de MARGE_AIDE pixels de chaque cote.
 */
#define COULEUR_FOND_TEXTE al_map_rgb(10, 12, 18)

/* ---------------------------------------------------------------- fonds des textes poses sur la ville */

/* Fond sous le texte qui occupe [x1, x2] x [y1, y2], agrandi de MARGE_AIDE pixels de chaque cote. */
static void affichageFondTexte(float x1, float y1, float x2, float y2) {
    al_draw_filled_rectangle(x1 - MARGE_AIDE, y1 - MARGE_AIDE, x2 + MARGE_AIDE, y2 + MARGE_AIDE, COULEUR_FOND_TEXTE);
}

/* Fin du mot qui suit `position` dans le texte (les espaces qui le precedent sont sautes). */
static size_t affichageFinMot(const char *texte, size_t position) {
    while (texte[position] == ' ') {
        position++;
    }
    while (texte[position] != '\0' && texte[position] != ' ') {
        position++;
    }
    return position;
}

/* Largeur en pixels des `n` premiers octets du texte (n < MAX_TEXTE). */
static float affichageLargeurDebut(const Ressources *r, int echelle, const char *texte, size_t n) {
    char debut[MAX_TEXTE];

    snprintf(debut, sizeof debut, "%.*s", (int)n, texte);
    return (float)affichageLargeurTexte(r, echelle, debut);
}

/*
 * Colonnes allumees des `n` premiers octets du texte, dessines par la police a l'echelle 1 : la premiere
 * (*debut) et celle qui suit la derniere (*fin). La largeur d'avance (al_get_text_width) ne suffit pas : chaque
 * lettre ou chiffre de la police integree y compte une a trois colonnes vides a sa droite (deux pour "e", trois
 * pour "i", "l" et "I"), et al_get_text_dimensions ne donne pas mieux pour cette police (mesure : bbx = 0 et
 * bbw = 40 pour "Pause", sa largeur d'avance). La ligne est donc dessinee dans une petite image du type courant
 * (video dans le jeu, comme la police), verrouillee une fois pour y chercher ses colonnes allumees. Mesure dans
 * une fenetre : une image de la pause passe de 0,9 a 1,9 milliseconde, une image du duel de 1,0 a 2,2 ms (avec
 * une image memoire, qui doit relire la police, 2,6 et 3,9 ms). Retourne 0 si la ligne n'a aucun pixel ou si
 * l'image n'a pas pu etre creee ou lue.
 */
static int affichageEncreLigne(const Ressources *r, const char *texte, size_t n, int *debut, int *fin) {
    ALLEGRO_USTR_INFO info;
    const ALLEGRO_USTR *ligne = al_ref_buffer(&info, texte, n);
    int largeur = al_get_ustr_width(r->police, ligne);
    int hauteur = al_get_font_line_height(r->police);
    ALLEGRO_STATE etat;
    ALLEGRO_TRANSFORM identite;
    ALLEGRO_BITMAP *image;
    int x;
    int y;

    *debut = largeur;
    *fin = 0;
    if (largeur <= 0 || hauteur <= 0) {
        return 0;
    }
    /* la cible et sa transformation sont rendues telles quelles a l'appelant */
    al_store_state(&etat, ALLEGRO_STATE_TARGET_BITMAP | ALLEGRO_STATE_TRANSFORM);
    image = al_create_bitmap(largeur, hauteur);
    if (image != NULL) {
        al_set_target_bitmap(image);
        al_identity_transform(&identite);
        al_use_transform(&identite);
        al_clear_to_color(al_map_rgba(0, 0, 0, 0));
        al_draw_ustr(r->police, al_map_rgb(255, 255, 255), 0.0f, 0.0f, 0, ligne);
    }
    al_restore_state(&etat);
    if (image == NULL) {
        return 0;
    }
    if (al_lock_bitmap(image, ALLEGRO_PIXEL_FORMAT_ANY, ALLEGRO_LOCK_READONLY) == NULL) {
        al_destroy_bitmap(image);
        return 0;
    }
    for (x = 0; x < largeur; x++) {
        for (y = 0; y < hauteur; y++) {
            unsigned char rouge, vert, bleu, alpha;

            al_unmap_rgba(al_get_pixel(image, x, y), &rouge, &vert, &bleu, &alpha);
            if (alpha > 0) {
                *debut = x < *debut ? x : *debut;
                *fin = x + 1;
            }
        }
    }
    al_unlock_bitmap(image);
    al_destroy_bitmap(image);
    return *fin > *debut;
}

/*
 * Bornes en x de l'encre des `n` premiers octets du texte, dessines a l'echelle `echelle` et centres en `cx`
 * (ALLEGRO_ALIGN_CENTRE : la ligne commence en cx - largeur / 2, toutes les largeurs etant des multiples de 8).
 * Retourne 0 si la ligne n'a aucun pixel.
 */
static int affichageEncreCentree(const Ressources *r, float cx, int echelle, const char *texte, size_t n,
                                 float *gauche, float *droite) {
    ALLEGRO_USTR_INFO info;
    int e = affichageEchelle(echelle);
    int debut;
    int fin;
    float x;

    if (r == NULL || r->police == NULL || !affichageEncreLigne(r, texte, n, &debut, &fin)) {
        return 0;
    }
    x = cx - (float)(al_get_ustr_width(r->police, al_ref_buffer(&info, texte, n)) * e) / 2.0f;
    *gauche = x + (float)(debut * e);
    *droite = x + (float)(fin * e);
    return 1;
}

/*
 * Texte d'une ligne ecrit a partir de `y` et centre sur son ENCRE en `cx`, pas sur sa largeur d'avance : la
 * police integree laisse des colonnes vides a droite de chaque lettre ou chiffre (affichageEncreLigne), si bien
 * qu'ALLEGRO_ALIGN_CENTRE pose les lettres trop a gauche ("Pause" a l'echelle 5 : de 5 pixels), ce qui se voit
 * contre un fond ou au-dessus des boutons. Le decalage est arrondi au pixel : les lettres restent sur la grille
 * de la police. Avec `avecFond`, le fond (affichageFondTexte) est pose sous ces lettres, a egale distance de `cx`
 * a un demi-pixel pres en x ; en y, il suit la hauteur de ligne de la police, pas l'encre, pour garder la meme
 * boite d'un texte a l'autre (un texte sans jambage, comme "Pause", y parait donc un peu haut : 6 pixels d'air
 * au-dessus, 11 au-dessous). Si l'encre ne peut pas etre mesuree (police absente, image impossible), le texte
 * est centre sur son avance, sans fond.
 * Servent ainsi les titres des menus et les libelles d'une ligne de leurs boutons, les noms et l'enjeu d'une
 * ligne du duel (sous leur portrait, dans leur cadre), et les grands textes (echelle 3 et plus) de l'ecran de presentation, des ecrans de fin et
 * du resultat d'une manche. Les autres textes centres restent centres sur leur avance : ceux qui passent sur
 * plusieurs lignes et ceux de l'echelle minimale (1 a 3 pixels trop a gauche) et, hors de ce fichier, l'horloge
 * (2 a 4 pixels selon son dernier chiffre) et les lignes d'aide. La mesure coute une image creee et relue a
 * chaque appel (affichageEncreLigne), qui ne se garde pas d'une image a l'autre (aucune variable statique
 * modifiable, et les en-tetes figes ne permettent pas de la partager avec affichage.c ou affichage_hud.c).
 */
static void affichageTexteCentreEncre(const Ressources *r, float cx, float y, int echelle, ALLEGRO_COLOR couleur,
                                      const char *texte, int avecFond) {
    float gauche;
    float droite;
    float decalage = 0.0f;

    if (texte == NULL) {
        return;
    }
    if (affichageEncreCentree(r, cx, echelle, texte, strlen(texte), &gauche, &droite)) {
        decalage = floorf(cx - (gauche + droite) / 2.0f + 0.5f);
        if (avecFond) {
            affichageFondTexte(gauche + decalage, y, droite + decalage, y + (float)affichageHauteurLigne(echelle));
        }
    }
    affichageTexte(r, cx + decalage, y, echelle, couleur, ALLEGRO_ALIGN_CENTRE, texte);
}

/*
 * Bornes en x de l'encre des `nbLignes` premieres lignes du texte coupe pour la zone et centre dans sa largeur,
 * par la regle de affichageTexteZone : chaque ligne prend le plus de mots entiers qui tiennent dans la largeur.
 * Si un mot est plus large que la zone (affichageTexteZone le coupe entre deux caracteres) ou si le texte est
 * trop long pour etre mesure ici, le resultat est la largeur de la zone, qu'aucune ligne ne depasse.
 */
static void affichageEncreLignes(const Ressources *r, const ZoneTexte *zone, const char *texte, int nbLignes,
                                 float *gauche, float *droite) {
    int echelle = affichageEchelle(zone->echelle);
    float cx = zone->x + zone->largeur / 2.0f;
    const char *reste = texte;
    int mesurable = strlen(texte) < MAX_TEXTE;
    int k;

    *gauche = cx;
    *droite = cx;
    for (k = 0; k < nbLignes && mesurable; k++) {
        size_t fin = 0;
        size_t mot;
        float g;
        float d;

        while (*reste == ' ') {
            reste++;
        }
        /* comme affichageFinDeLigne (affichage.c) : on ajoute des mots tant que la ligne tient */
        for (mot = affichageFinMot(reste, 0); mot > fin; mot = affichageFinMot(reste, mot)) {
            if (affichageLargeurDebut(r, echelle, reste, mot) > zone->largeur) {
                break;
            }
            fin = mot;
        }
        if (fin == 0 && *reste != '\0') {
            break;
        }
        if (affichageEncreCentree(r, cx, echelle, reste, fin, &g, &d)) {
            *gauche = g < *gauche ? g : *gauche;
            *droite = d > *droite ? d : *droite;
        }
        reste += fin;
    }
    if (k < nbLignes) {
        *gauche = zone->x;
        *droite = zone->x + zone->largeur;
    }
}

/*
 * Fond sous un texte centre dans sa zone (affichageTexteZone) : sur les lignes qui tiennent dans la hauteur de
 * la zone, comme affichageTexteZone les compte, et de la premiere a la derniere colonne allumee de ces lignes,
 * si bien qu'il deborde des lettres de MARGE_AIDE pixels de chaque cote. Si le texte est coupe ("..." en fin de
 * derniere ligne), cette ligne peut aller jusqu'au bord : le fond prend la largeur de la zone. Rien pour un
 * texte vide.
 */
static void affichageFondZone(const Ressources *r, const ZoneTexte *zone, const char *texte) {
    int echelle = affichageEchelle(zone->echelle);
    float ligne = (float)affichageHauteurLigne(echelle);
    float pas = (float)affichagePasLigne(echelle);
    int nbTotal = affichageNbLignes(r, zone->largeur, echelle, texte);
    int nbLignes = nbTotal;
    float gauche = zone->x;
    float droite = zone->x + zone->largeur;

    /* la ligne k n'est dessinee que si k * pas + ligne tient dans la hauteur (affichageTexteZone) */
    while (nbLignes > 0 && (float)(nbLignes - 1) * pas + ligne > zone->hauteur) {
        nbLignes--;
    }
    if (nbLignes <= 0) {
        return;
    }
    if (nbLignes == nbTotal) {
        affichageEncreLignes(r, zone, texte, nbLignes, &gauche, &droite);
    }
    affichageFondTexte(gauche, zone->y, droite, zone->y + ligne + (float)(nbLignes - 1) * pas);
}

/* ---------------------------------------------------------------- inventaire complet (3.4.2 b) */

RectanglePixels affichageCaseGrille(int indice) {
    RectanglePixels zone = { 0, 0, 0, 0 };

    if (indice < 0 || indice >= NB_CASES) {
        return zone;
    }
    zone.x = GRILLE_X + (indice % NB_COLONNES_INVENTAIRE) * (LARGEUR_CASE + ECART_CASES);
    zone.y = GRILLE_Y + (indice / NB_COLONNES_INVENTAIRE) * (HAUTEUR_CASE + ECART_CASES);
    zone.largeur = LARGEUR_CASE;
    zone.hauteur = HAUTEUR_CASE;
    return zone;
}

/* Case designee par le curseur : 0 a 11 = grille, 12 a 16 = barre rapide ; NULL hors limites. */
static const Case *affichageCaseCurseur(const Inventaire *inv, int curseur) {
    if (curseur >= 0 && curseur < NB_CASES) {
        return &inv->cases[curseur];
    }
    if (curseur >= NB_CASES && curseur < NB_CASES_CURSEUR) {
        return &inv->rapide[curseur - NB_CASES];
    }
    return NULL;
}

/* Rectangle entoure du curseur, a l'interieur de la case (il reste visible sur l'emplacement actif). */
static void affichageEntourerCurseur(RectanglePixels zone) {
    al_draw_rectangle((float)zone.x + 4.0f, (float)zone.y + 4.0f, (float)(zone.x + zone.largeur) - 4.0f,
                      (float)(zone.y + zone.hauteur) - 4.0f, COULEUR_CURSEUR, EPAISSEUR_SELECTION);
}

static void affichageDessinerGrille(const Ressources *r, const Jeu *jeu) {
    int i;

    for (i = 0; i < NB_CASES; i++) {
        RectanglePixels zone = affichageCaseGrille(i);

        affichageCadre((float)zone.x, (float)zone.y, (float)(zone.x + zone.largeur), (float)(zone.y + zone.hauteur),
                       COULEUR_CASE, COULEUR_BORD, EPAISSEUR_BORD);
        affichageDessinerObjet(r, &jeu->inventaire.cases[i], zone);
        if (i == jeu->curseurInventaire) {
            affichageEntourerCurseur(zone);
        }
    }
}

/* Emplacement dedie et verrouille de la carte etudiante : grise tant qu'elle n'est pas trouvee (3.4.2 b, P15). */
static void affichageDessinerEmplacementCarte(const Ressources *r, int aCarte) {
    float x1 = (float)GRILLE_X;
    float x2 = (float)(GRILLE_X + LARGEUR_GRILLE);
    float milieu = (CARTE_Y1 + CARTE_Y2) / 2.0f;
    ALLEGRO_COLOR texte = aCarte ? COULEUR_TEXTE : COULEUR_TEXTE_GRIS;
    ALLEGRO_COLOR fond = aCarte ? COULEUR_CASE : al_map_rgb(40, 42, 48);

    affichageCadre(x1, CARTE_Y1, x2, CARTE_Y2, fond, aCarte ? COULEUR_GAIN : COULEUR_BORD, EPAISSEUR_BORD);
    affichageDessinerIcone(r, CARTE, x1 + MARGE, milieu - TAILLE_SPRITE / 2.0f,
                           aCarte ? TEINTE_NORMALE : TEINTE_GRISEE);
    affichageTexte(r, x1 + 2.0f * MARGE + TAILLE_SPRITE, milieu - (float)affichageHauteurLigne(ECHELLE_TEXTE_MIN) / 2.0f,
                   ECHELLE_TEXTE_MIN, texte, ALLEGRO_ALIGN_LEFT,
                   aCarte ? "Carte étudiante" : "Carte étudiante (pas encore trouvée)");
    /* cadenas : l'emplacement est verrouille, la carte ne peut etre ni jetee ni vendue (3.2.1) */
    al_draw_arc(x2 - MARGE - 8.0f, milieu - 4.0f, 6.0f, (float)PI, (float)PI, texte, EPAISSEUR_BORD);
    al_draw_filled_rectangle(x2 - MARGE - 16.0f, milieu - 4.0f, x2 - MARGE, milieu + 10.0f, texte);
}

/* Position d'ecriture dans le journal : `y` de la prochaine ligne, `fin` = aucun pixel au-dela. */
typedef struct {
    float y;
    float fin;
    int plein;    /* 1 quand une entree a ete coupee : la suite de cette partie n'est plus dessinee */
} CurseurJournal;

/*
 * Ecrit une entree du journal. S'il vient d'autres entrees apres elle (`suite`), elle doit laisser une
 * ligne libre au-dessus de `fin`. Si elle ne tient pas, ce qui tient est dessine et la coupure est
 * signalee : sa derniere ligne finit par "..." (affichageTexteZone), ou, si elle tient seulement jusqu'a
 * `fin` alors que d'autres suivent, elle est suivie de " ...". La partie est alors pleine.
 * Une entree commence par sa `marque` en x = JOURNAL_X : la case a cocher "[x]" ou "[ ]" d'un objectif ou d'une
 * mission, le tiret "-" d'un indice. Son texte, suite comprise, est aligne apres cette marque et une espace
 * (NULL : pas de marque, texte en JOURNAL_X).
 */
static void affichageEntreeJournal(const Ressources *r, CurseurJournal *c, int suite, ALLEGRO_COLOR couleur,
                                   const char *marque, const char *texte) {
    float hauteur = (float)affichageHauteurLigne(ECHELLE_TEXTE_MIN);
    float limite = suite ? c->fin - PAS_LIGNE : c->fin;
    float retrait = marque == NULL ? 0.0f : (float)affichageLargeurTexte(r, ECHELLE_TEXTE_MIN, marque)
                                                 + (float)affichageLargeurTexte(r, ECHELLE_TEXTE_MIN, " ");
    ZoneTexte zone = { JOURNAL_X + retrait, c->y, LARGEUR_JOURNAL - retrait, limite - c->y, ECHELLE_TEXTE_MIN,
                       ALLEGRO_ALIGN_LEFT };
    int nbLignes = affichageNbLignes(r, zone.largeur, ECHELLE_TEXTE_MIN, texte);
    char coupe[MAX_TEXTE + 16];

    if (c->plein) {
        return;
    }
    /* une marque prend sa ligne meme si le texte est vide */
    if (marque != NULL && nbLignes < 1) {
        nbLignes = 1;
    }
    /* derniere ligne de l'entree : son bas est a c->y + (nbLignes - 1) * PAS_LIGNE + hauteur */
    if (c->y + (float)(nbLignes - 1) * PAS_LIGNE + hauteur <= limite) {
        affichageTexte(r, JOURNAL_X, c->y, ECHELLE_TEXTE_MIN, couleur, ALLEGRO_ALIGN_LEFT, marque);
        affichageTexteZone(r, &zone, couleur, texte);
        c->y += (float)nbLignes * PAS_LIGNE;
        return;
    }
    if (c->y + hauteur <= c->fin) {
        snprintf(coupe, sizeof coupe, "%s %s", texte, POINTS_DE_COUPURE);
        zone.hauteur = c->fin - c->y;
        affichageTexte(r, JOURNAL_X, c->y, ECHELLE_TEXTE_MIN, couleur, ALLEGRO_ALIGN_LEFT, marque);
        affichageTexteZone(r, &zone, couleur, suite ? coupe : texte);
    }
    c->plein = 1;
    c->y = c->fin + (PAS_LIGNE - hauteur);
}

/*
 * Titre d'une partie du journal ("Indices :"), apres une demi-ligne d'air. Sans entree, la ligne porte
 * `vide` en gris ("(aucun)") ; si aucune entree ne tient sous le titre, elle porte "..." : la coupure reste
 * signalee et la partie est pleine.
 */
static void affichageTitreJournal(const Ressources *r, CurseurJournal *c, const char *titre, int nbEntrees,
                                  const char *vide) {
    float hauteur = (float)affichageHauteurLigne(ECHELLE_TEXTE_MIN);
    float xSuite = JOURNAL_X + (float)affichageLargeurTexte(r, ECHELLE_TEXTE_MIN, titre)
                   + (float)affichageLargeurTexte(r, ECHELLE_TEXTE_MIN, " ");
    const char *suiteTitre = NULL;

    c->y += PAS_LIGNE / 2.0f;
    if (c->plein || c->y + hauteur > c->fin) {
        c->plein = 1;
        return;
    }
    affichageTexte(r, JOURNAL_X, c->y, ECHELLE_TEXTE_MIN, COULEUR_NOM, ALLEGRO_ALIGN_LEFT, titre);
    if (nbEntrees <= 0) {
        suiteTitre = vide;
    } else if (c->y + PAS_LIGNE + hauteur > c->fin) {
        suiteTitre = POINTS_DE_COUPURE;
        c->plein = 1;
    }
    if (suiteTitre != NULL) {
        affichageTexte(r, xSuite, c->y, ECHELLE_TEXTE_MIN, COULEUR_TEXTE_GRIS, ALLEGRO_ALIGN_LEFT, suiteTitre);
    }
    c->y += PAS_LIGNE;
}

/* Haut de la partie droite du panneau, celle du journal : sous la mini-carte quand elle est visible. */
static float affichageHautJournal(const Jeu *jeu) {
    return jeu->miniCarteVisible ? MINI_Y2 + MARGE / 2.0f : (float)HAUT_PANNEAUX;
}

/*
 * Le bord du panneau en L, a l'interieur du panneau : six bandes de EPAISSEUR_BORD pixels (haut de la partie
 * gauche, marche du coude, haut de la partie droite, bord droit, bas, bord gauche). Des rectangles pleins et
 * non al_draw_polygon : cette fonction n'existe pas dans Allegro 5.0, la version de l'equipe.
 */
static void affichageBordEnL(float haut, float coude) {
    const float e = EPAISSEUR_BORD;
    const float bandes[6][4] = {
        { PANNEAU_X1, HAUT_PANNEAUX, coude, HAUT_PANNEAUX + e },
        { coude - e, HAUT_PANNEAUX, coude, haut + e },
        { coude - e, haut, PANNEAU_X2, haut + e },
        { PANNEAU_X2 - e, haut, PANNEAU_X2, BAS_PANNEAUX },
        { PANNEAU_X1, BAS_PANNEAUX - e, PANNEAU_X2, BAS_PANNEAUX },
        { PANNEAU_X1, HAUT_PANNEAUX, PANNEAU_X1 + e, BAS_PANNEAUX }
    };
    int k;

    for (k = 0; k < 6; k++) {
        al_draw_filled_rectangle(bandes[k][0], bandes[k][1], bandes[k][2], bandes[k][3], COULEUR_BORD);
    }
}

/* Le panneau de l'inventaire ; quand la mini-carte est visible, il la contourne par le bas (forme en L). */
static void affichageDessinerPanneauInventaire(const Jeu *jeu) {
    float haut = affichageHautJournal(jeu);
    float coude = MINI_X1 - MARGE;

    if (!jeu->miniCarteVisible) {
        affichageCadre(PANNEAU_X1, HAUT_PANNEAUX, PANNEAU_X2, BAS_PANNEAUX, COULEUR_PANNEAU, COULEUR_BORD,
                       EPAISSEUR_BORD);
        return;
    }
    al_draw_filled_rectangle(PANNEAU_X1, HAUT_PANNEAUX, coude, BAS_PANNEAUX, COULEUR_PANNEAU);
    al_draw_filled_rectangle(coude, haut, PANNEAU_X2, BAS_PANNEAUX, COULEUR_PANNEAU);
    affichageBordEnL(haut, coude);
}

/* Les trois objectifs avec leur etat : "[x]" en vert quand il est atteint (3.2). */
static void affichageDessinerObjectifs(const Ressources *r, const Jeu *jeu, CurseurJournal *c) {
    char objectif[MAX_TEXTE];
    int i;

    for (i = 0; i < NB_OBJECTIFS; i++) {
        int atteint = journalObjectif(i, jeu->inventaire.aCarteEtudiante, jeu->joueur.aLoueVelo, objectif,
                                      sizeof objectif);

        affichageEntreeJournal(r, c, 1, atteint ? COULEUR_GAIN : COULEUR_TEXTE, atteint ? "[x]" : "[ ]", objectif);
    }
}

/* Les missions acceptees, "[x]" en vert une fois terminees. */
static void affichageDessinerMissions(const Ressources *r, const Journal *j, int nbMissions, CurseurJournal *c) {
    int i;

    affichageTitreJournal(r, c, "Missions :", nbMissions, "(aucune)");
    for (i = 0; i < nbMissions; i++) {
        const MissionJournal *m = &j->missions[i];

        affichageEntreeJournal(r, c, i < nbMissions - 1, m->terminee ? COULEUR_GAIN : COULEUR_TEXTE,
                               m->terminee ? "[x]" : "[ ]", affichageChampTexte(m->texte, sizeof m->texte));
    }
}

/*
 * Journal de quete : les trois objectifs avec leur etat, les indices, les missions (3.2, 3.4.2 b). Ce qui ne
 * tient pas dans le panneau est signale par "...". Les objectifs et les indices s'arretent assez haut pour
 * laisser aux missions leur titre et leur premiere ligne : meme sous la mini-carte, ou le journal a moins
 * de dix lignes, aucune partie n'est cachee. Cette place est fixe, en bas du panneau, avec le meme air au-dessus
 * du titre "Missions :" que partout ailleurs (PAS_LIGNE / 2 et l'interligne) ; les lignes des indices, elles,
 * tombent tous les PAS_LIGNE depuis le haut. Quand un indice est coupe, il peut donc rester jusqu'a une ligne
 * presque entiere de vide entre son "..." et ce titre : la ligne suivante ne tiendrait qu'en serrant l'air du
 * titre (mesure : il manque 2 pixels dans le journal plein sans mini-carte), ce qui n'est pas fait.
 */
static void affichageDessinerJournal(const Ressources *r, const Jeu *jeu) {
    const Journal *j = &jeu->journal;
    int nbIndices = bornerEntier(j->nbIndices, 0, MAX_INDICES);
    int nbMissions = bornerEntier(j->nbMissions, 0, MAX_MISSIONS);
    CurseurJournal c;
    int i;

    c.y = affichageHautJournal(jeu) + MARGE;
    c.fin = BAS_JOURNAL - PAS_LIGNE / 2.0f - PAS_LIGNE * (nbMissions > 0 ? 2.0f : 1.0f);
    c.plein = 0;
    affichageTexte(r, JOURNAL_X, c.y, ECHELLE_TEXTE_MIN, COULEUR_NOM, ALLEGRO_ALIGN_LEFT, "Journal de quête");
    c.y += PAS_LIGNE * 1.5f;
    affichageDessinerObjectifs(r, jeu, &c);
    affichageTitreJournal(r, &c, "Indices :", nbIndices, "(aucun)");
    /* chaque indice a son tiret, comme les objectifs ont leur case : deux indices ne se lisent pas d'un bloc */
    for (i = 0; i < nbIndices; i++) {
        affichageEntreeJournal(r, &c, i < nbIndices - 1, COULEUR_TEXTE, "-",
                               affichageChampTexte(j->indices[i], MAX_TEXTE));
    }
    /* les missions reprennent sous les indices, ou a la place qui leur est gardee si ceux-ci sont coupes */
    c.fin = BAS_JOURNAL;
    c.plein = 0;
    affichageDessinerMissions(r, j, nbMissions, &c);
}

/* "Jeter ... ?" quand jeu->confirmationJeter vaut 1 (P28), au milieu de la grille. */
static void affichageDessinerConfirmationJeter(const Ressources *r, const Jeu *jeu, const EtatEntrees *e) {
    static const AideTouche AIDES[] = { { ACT_INTERAGIR, "Oui" }, { ACT_ANNULER, "Non" } };
    const Case *c = affichageCaseCurseur(&jeu->inventaire, jeu->curseurInventaire);
    char question[MAX_TEXTE];
    float centre = (float)GRILLE_X + LARGEUR_GRILLE / 2.0f;
    /* la question tient sur deux lignes au-dessus de la ligne d'aide */
    ZoneTexte zone = { centre - CONFIRMATION_DEMI_LARGEUR + MARGE, CONFIRMATION_Y1 + MARGE / 2.0f,
                       2.0f * (CONFIRMATION_DEMI_LARGEUR - MARGE), 2.0f * PAS_LIGNE, ECHELLE_TEXTE_MIN,
                       ALLEGRO_ALIGN_CENTRE };

    if (c != NULL && c->type != OBJET_AUCUN && c->quantite > 0) {
        snprintf(question, sizeof question, "Jeter %s x%d ?", objetNom(c->type), c->quantite);
    } else {
        copierTexte(question, sizeof question, "Jeter ?");
    }
    affichageCadre(centre - CONFIRMATION_DEMI_LARGEUR, CONFIRMATION_Y1, centre + CONFIRMATION_DEMI_LARGEUR,
                   CONFIRMATION_Y2, COULEUR_PANNEAU, COULEUR_ALERTE, 3.0f);
    affichageTexteZone(r, &zone, COULEUR_TEXTE, question);
    affichageLigneAide(r, e, AIDES, 2, centre, CONFIRMATION_Y2 - MARGE - (float)affichageHauteurLigne(ECHELLE_TEXTE_MIN));
}

void affichageDessinerInventaire(const Ressources *r, const Jeu *jeu, const EtatEntrees *e) {
    static const AideTouche AIDES[] = { { ACT_INTERAGIR, "Jeter" }, { ACT_INVENTAIRE, "Fermer" } };
    char argent[48];
    int a = jeu->inventaire.argent;

    affichageVoile(OPACITE_VOILE);
    affichageDessinerPanneauInventaire(jeu);
    affichageTexte(r, (float)GRILLE_X, HAUT_PANNEAUX + MARGE, ECHELLE_TITRE, COULEUR_TEXTE, ALLEGRO_ALIGN_LEFT, "Inventaire");
    affichageDessinerGrille(r, jeu);
    affichageDessinerEmplacementCarte(r, jeu->inventaire.aCarteEtudiante);
    snprintf(argent, sizeof argent, "Argent : %d %s", a, a == 1 ? "pièce" : "pièces");
    affichageTexte(r, (float)GRILLE_X, ARGENT_Y, ECHELLE_TEXTE_MIN, COULEUR_SURBRILLANCE, ALLEGRO_ALIGN_LEFT, argent);
    affichageDessinerJournal(r, jeu);
    if (jeu->confirmationJeter) {
        affichageDessinerConfirmationJeter(r, jeu, e);
    } else {
        affichageLigneAide(r, e, AIDES, 2, (float)GRILLE_X + LARGEUR_GRILLE / 2.0f, AIDE_INVENTAIRE_Y);
    }
}

/* ---------------------------------------------------------------- dialogue (3.4.3) */

#define DIALOGUE_Y1 400.0f
#define PORTRAIT_DIALOGUE_X 60.0f /* le portrait du PNJ, en haut a gauche de la boite */
#define DIALOGUE_X (PORTRAIT_DIALOGUE_X + TAILLE_SPRITE * FACTEUR_PORTRAIT_DIALOGUE + MARGE)   /* le texte */
#define DIALOGUE_CONTENU_Y 444.0f
#define DIALOGUE_LARGEUR 1080.0f  /* le texte finit en x = 1220, a 20 pixels du bord de la boite */
#define DIALOGUE_HAUTEUR 128.0f   /* hauteur du contenu, au-dessus de la ligne d'aide */
#define AIDE_DIALOGUE_Y 586.0f
#define CHOIX_PAR_COLONNE 5
#define LARGEUR_COLONNE_CHOIX 540.0f
#define PAS_CHOIX 26.0f
#define LIGNES_VISIBLES 6         /* listes d'achat et de vente : fenetre qui suit la selection */
/*
 * 760 pixels laissent 748 pixels, 46 caracteres, au texte d'une ligne : la plus longue ligne d'achat du
 * catalogue, "Boisson énergisante - 999 pièces (reste 999)", tient entiere. La derniere reponse prend la
 * colonne de droite (288 pixels a cote du portrait, 18 caracteres par ligne, sur six lignes).
 */
#define LARGEUR_LISTE 760.0f
#define PAS_LISTE 22.0f
#define RETRAIT_LIGNE 6.0f        /* le fond jaune de la selection deborde du texte de chaque cote */

/* Le PNJ a qui l'on parle, ou NULL si l'indice est hors limites. */
static const Pnj *affichagePnj(const Jeu *jeu, int indice) {
    if (jeu->pnjs == NULL || indice < 0 || indice >= jeu->nbPnj) {
        return NULL;
    }
    return &jeu->pnjs[indice];
}

/*
 * Une ligne de liste ou de choix, bornee a sa largeur (un texte trop long finit par "...") ; la ligne
 * selectionnee est sur fond jaune, en texte fonce.
 */
static void affichageLigneSelectionnable(const Ressources *r, float x, float y, float largeur, int selectionnee,
                                         const char *texte) {
    ALLEGRO_COLOR couleur = COULEUR_TEXTE;
    ZoneTexte zone = { x, y, largeur - 2.0f * RETRAIT_LIGNE, (float)affichageHauteurLigne(ECHELLE_TEXTE_MIN),
                       ECHELLE_TEXTE_MIN, ALLEGRO_ALIGN_LEFT };

    if (selectionnee) {
        al_draw_filled_rectangle(x - RETRAIT_LIGNE, y - 3.0f, x + largeur - RETRAIT_LIGNE, y + PAS_LISTE - 3.0f,
                                 COULEUR_SURBRILLANCE);
        couleur = COULEUR_TEXTE_FONCE;
    }
    affichageTexteZone(r, &zone, couleur, texte);
}

/* Texte sur plusieurs lignes dans la zone de contenu de la boite. */
static void affichageContenuDialogue(const Ressources *r, float x, float largeur, ALLEGRO_COLOR couleur,
                                     const char *texte) {
    ZoneTexte zone = { x, DIALOGUE_CONTENU_Y, largeur, DIALOGUE_HAUTEUR, ECHELLE_TEXTE_MIN, ALLEGRO_ALIGN_LEFT };

    affichageTexteZone(r, &zone, couleur, texte);
}

/* Les choix proposes (Acheter, Demander un indice, Défier, Partir...), en colonnes de CHOIX_PAR_COLONNE. */
static void affichageDessinerChoix(const Ressources *r, const Dialogue *d) {
    int nb = bornerEntier(d->nbChoix, 0, MAX_CHOIX);
    int i;

    for (i = 0; i < nb; i++) {
        float x = DIALOGUE_X + (float)(i / CHOIX_PAR_COLONNE) * LARGEUR_COLONNE_CHOIX;
        float y = DIALOGUE_CONTENU_Y + (float)(i % CHOIX_PAR_COLONNE) * PAS_CHOIX;

        affichageLigneSelectionnable(r, x + RETRAIT_LIGNE, y, LARGEUR_COLONNE_CHOIX - MARGE, i == d->selection,
                                     dialogueTexteChoix(d->choix[i]));
    }
}

/* Petite fleche (triangle) qui signale des lignes cachees au-dessus (sens -1) ou au-dessous (sens 1). */
static void affichageFlecheListe(float x, float y, float sens) {
    al_draw_filled_triangle(x - 6.0f, y, x + 6.0f, y, x, y + 6.0f * sens, COULEUR_TEXTE_GRIS);
}

/* Liste d'achat ou de vente (dialogueTexteLigne), la selection et la derniere reponse. */
static void affichageDessinerListe(const Ressources *r, const Jeu *jeu) {
    const Dialogue *d = &jeu->dialogue;
    int n = dialogueNbLignes(d, jeu->pnjs, jeu->nbPnj, &jeu->inventaire);
    /* la selection est bornee AVANT la soustraction : aucun debordement d'entier meme pour INT_MIN */
    int selection = bornerEntier(d->selectionListe, 0, n > 0 ? n - 1 : 0);
    int premiere = bornerEntier(selection - LIGNES_VISIBLES + 1, 0, n > LIGNES_VISIBLES ? n - LIGNES_VISIBLES : 0);
    char ligne[MAX_TEXTE];
    int i;

    for (i = premiere; i < n && i < premiere + LIGNES_VISIBLES; i++) {
        dialogueTexteLigne(d, jeu->pnjs, jeu->nbPnj, &jeu->inventaire, i, ligne, sizeof ligne);
        affichageLigneSelectionnable(r, DIALOGUE_X + RETRAIT_LIGNE, DIALOGUE_CONTENU_Y + (float)(i - premiere) * PAS_LISTE,
                                     LARGEUR_LISTE, i == d->selectionListe, ligne);
    }
    if (premiere > 0) {
        affichageFlecheListe(DIALOGUE_X + LARGEUR_LISTE, DIALOGUE_CONTENU_Y + 6.0f, -1.0f);
    }
    if (premiere + LIGNES_VISIBLES < n) {
        affichageFlecheListe(DIALOGUE_X + LARGEUR_LISTE, DIALOGUE_CONTENU_Y + LIGNES_VISIBLES * PAS_LISTE - 8.0f, 1.0f);
    }
    affichageContenuDialogue(r, DIALOGUE_X + LARGEUR_LISTE + 2.0f * MARGE,
                             DIALOGUE_LARGEUR - LARGEUR_LISTE - 2.0f * MARGE, COULEUR_SURBRILLANCE,
                             affichageChampTexte(d->message, sizeof d->message));
}

/* Le contenu de la boite selon l'etat du dialogue, et la ligne d'aide qui va avec. */
static void affichageContenuSelonEtat(const Ressources *r, const Jeu *jeu, const EtatEntrees *e, const Pnj *p) {
    static const AideTouche SUIVANT[] = { { ACT_INTERAGIR, "Continuer" }, { ACT_ANNULER, "Partir" } };
    static const AideTouche CHOISIR[] = { { ACT_INTERAGIR, "Valider" }, { ACT_ANNULER, "Partir" } };
    static const AideTouche LISTE[] = { { ACT_INTERAGIR, "Valider" }, { ACT_ANNULER, "Retour" } };
    const Dialogue *d = &jeu->dialogue;
    float centre = LARGEUR_ECRAN / 2.0f;

    if (d->etat == DLG_PHRASES) {
        if (p != NULL && d->phrase >= 0 && d->phrase < p->nbPhrases && d->phrase < MAX_PHRASES_SANS_CHOIX) {
            affichageContenuDialogue(r, DIALOGUE_X, DIALOGUE_LARGEUR, COULEUR_TEXTE,
                                     affichageChampTexte(p->phrases[d->phrase], MAX_TEXTE));
        }
        affichageLigneAide(r, e, SUIVANT, 2, centre, AIDE_DIALOGUE_Y);
    } else if (d->etat == DLG_CHOIX) {
        affichageDessinerChoix(r, d);
        affichageLigneAide(r, e, CHOISIR, 2, centre, AIDE_DIALOGUE_Y);
    } else if (d->etat == DLG_MESSAGE) {
        affichageContenuDialogue(r, DIALOGUE_X, DIALOGUE_LARGEUR, COULEUR_TEXTE,
                                 affichageChampTexte(d->message, sizeof d->message));
        affichageLigneAide(r, e, SUIVANT, 1, centre, AIDE_DIALOGUE_Y);
    } else if (d->etat == DLG_ACHAT || d->etat == DLG_VENTE) {
        affichageDessinerListe(r, jeu);
        affichageLigneAide(r, e, LISTE, 2, centre, AIDE_DIALOGUE_Y);
    }
}

void affichageDessinerDialogue(const Ressources *r, const Jeu *jeu, const EtatEntrees *e) {
    const Pnj *p = affichagePnj(jeu, jeu->dialogue.pnj);
    char titre[MAX_NOM + 16];

    affichageCadre(PANNEAU_X1, DIALOGUE_Y1, PANNEAU_X2, BAS_PANNEAUX, COULEUR_PANNEAU, COULEUR_NOM, EPAISSEUR_BORD);
    /* son portrait (affichage.h : sa case de personnages.png agrandie deux fois) */
    al_hold_bitmap_drawing(1);
    affichageDessinerPnj(r, jeu, jeu->dialogue.pnj, PORTRAIT_DIALOGUE_X, DIALOGUE_Y1 + MARGE,
                         FACTEUR_PORTRAIT_DIALOGUE);
    al_hold_bitmap_drawing(0);
    /* le nom du PNJ (3.4.3), suivi du nom de la liste en achat ou en vente */
    snprintf(titre, sizeof titre, "%s%s", p != NULL ? affichageChampTexte(p->nom, sizeof p->nom) : "",
             jeu->dialogue.etat == DLG_ACHAT ? " - Acheter" : jeu->dialogue.etat == DLG_VENTE ? " - Vendre" : "");
    affichageTexte(r, DIALOGUE_X, DIALOGUE_Y1 + MARGE, ECHELLE_TEXTE_MIN, COULEUR_NOM, ALLEGRO_ALIGN_LEFT, titre);
    affichageContenuSelonEtat(r, jeu, e, p);
}

/* ---------------------------------------------------------------- duel (3.5.10) */

/*
 * Tout le duel est place par rapport a son centre horizontal, le milieu de la place que laisse la mini-carte
 * (affichagePlaceLibre ; hors exploration elle est a droite) : 640 sans elle, 460 avec elle. Il tient ainsi
 * dans 888 pixels de large.
 */
#define DECALAGE_PORTRAIT 348.0f  /* centres des portraits, en haut a gauche et a droite du centre */
#define PORTRAIT_Y1 128.0f
#define PORTRAIT_Y2 256.0f
#define PORTRAIT_DEMI_LARGEUR 80.0f
#define NOM_Y 262.0f              /* le fond du nom (MARGE_AIDE au-dessus) touche le cadre du portrait, fini en 255 */
#define NOM_DEMI_LARGEUR 96.0f    /* 12 caracteres par ligne */
#define LIGNES_NOM 4              /* un nom de MAX_NOM - 1 caracteres tient sur 4 lignes de 12 */
#define PASTILLES_Y 363.0f        /* centre des pastilles du score : 8 pixels sous le fond d'un nom de 4 lignes (fini
                                     en y = 344), 6 (MARGE_AIDE) au-dessus des mains agrandies 3 fois (y = 380) */
#define RAYON_PASTILLE 10.0f
#define ECART_PASTILLES 28.0f
#define ICONES_Y1 188.0f          /* les trois icones de choix, au centre */
#define CADRE_ICONE 136.0f        /* cadre d'une icone de choix : l'icone (96 pixels) et le nom du coup */
#define ECART_ICONES 24.0f
#define MAINS_Y 452.0f            /* centre des deux mains, sous les pastilles (agrandies 3 fois : 380 a 524) */
#define NB_ETAPES_MAINS 3         /* 3.5.10 : sprites a 3 frames ; l'etape k montre l'icone agrandie k fois */
#define RESULTAT_Y 400.0f
#define ECHELLE_RESULTAT 5
#define AIDE_DUEL_Y 520.0f
#define JAUGE_DEMI_LARGEUR 300.0f
#define JAUGE_Y1 560.0f
#define JAUGE_Y2 580.0f

/* Icone d'un coup (duel.png) centree en (cx, cy), agrandie `facteur` fois. Coup inconnu : rien. */
static void affichageDessinerCoup(const Ressources *r, int coup, float cx, float cy, int facteur) {
    float demi = (float)(TAILLE_ICONE_DUEL * facteur) / 2.0f;

    if (r == NULL) {
        return;
    }
    affichageDessinerCase(r->duel, TAILLE_ICONE_DUEL, coup, 0, cx - demi, cy - demi, facteur, TEINTE_NORMALE);
}

/*
 * L'enjeu, en haut au centre : "5 pièces contre 5 pièces", le texte du 3.5.3, ou l'objet, le passage, le malus.
 * La mise est ecrite sans "Enjeu : " devant : la phrase entiere ("Enjeu : 3 pièces contre 3 pièces", 32
 * caracteres, 512 pixels) ne tient pas sur une ligne du cadre (472 pixels) et se coupait entre "3" et "pièces" ;
 * sans ce mot, elle tient sur une ligne meme pour une mise de 999 (28 caracteres, 448 pixels). De meme, le
 * malus s'ecrit "Enjeu : -15 s si défaite" (24 caracteres, 384 pixels) : "en cas de défaite" laissait "défaite"
 * seul sur la seconde ligne. Seul l'enjeu d'un objet, plus long, passe sur deux lignes.
 */
static void affichageTexteEnjeu(const Enjeu *enjeu, char *tampon, size_t taille) {
    const char *unite = enjeu->valeur == 1 ? "pièce" : "pièces";

    switch (enjeu->type) {
    case ENJEU_ARGENT:
        snprintf(tampon, taille, "%d %s contre %d %s", enjeu->valeur, unite, enjeu->valeur, unite);
        break;
    case ENJEU_OBJET:
        snprintf(tampon, taille, "Enjeu : %s contre un de vos objets", objetNom(enjeu->objet));
        break;
    case ENJEU_PASSAGE:
        copierTexte(tampon, taille, "Enjeu : le passage");
        break;
    case ENJEU_TEMPS:
        snprintf(tampon, taille, "Enjeu : -%.0f s si défaite", MALUS_DEFAITE_S);
        break;
    default:
        copierTexte(tampon, taille, "");
        break;
    }
}

/*
 * Cadre du portrait, nom et score en pastilles : MANCHES_POUR_GAGNER par camp. Le nom passe a la ligne sous
 * le portrait, sans deborder sur les icones ni sur la mini-carte. L'image du portrait est posee ensuite dans
 * le cadre (affichageDessinerVisages).
 */
static void affichageDessinerPortrait(const Ressources *r, float cx, const char *nom, int score,
                                      ALLEGRO_COLOR couleurScore) {
    float premiere = cx - ECART_PASTILLES * (MANCHES_POUR_GAGNER - 1) / 2.0f;
    ZoneTexte zone = { cx - NOM_DEMI_LARGEUR, NOM_Y, 2.0f * NOM_DEMI_LARGEUR,
                       (float)affichageHauteurLigne(ECHELLE_TEXTE_MIN) + (LIGNES_NOM - 1) * PAS_LIGNE,
                       ECHELLE_TEXTE_MIN, ALLEGRO_ALIGN_CENTRE };
    int i;

    affichageCadre(cx - PORTRAIT_DEMI_LARGEUR, PORTRAIT_Y1, cx + PORTRAIT_DEMI_LARGEUR, PORTRAIT_Y2,
                   COULEUR_PANNEAU, COULEUR_BORD, EPAISSEUR_BORD);
    /*
     * le nom est ecrit sur la ville assombrie, hors du cadre : il a son fond ; sur une ligne ("Vous", la plupart
     * des PNJ), il est centre sur ses lettres, sous l'axe du portrait et des pastilles
     */
    if (affichageNbLignes(r, zone.largeur, ECHELLE_TEXTE_MIN, nom) == 1) {
        affichageTexteCentreEncre(r, cx, NOM_Y, ECHELLE_TEXTE_MIN, COULEUR_TEXTE, nom, 1);
    } else {
        affichageFondZone(r, &zone, nom);
        affichageTexteZone(r, &zone, COULEUR_TEXTE, nom);
    }
    for (i = 0; i < MANCHES_POUR_GAGNER; i++) {
        float x = premiere + (float)i * ECART_PASTILLES;

        if (i < score) {
            al_draw_filled_circle(x, PASTILLES_Y, RAYON_PASTILLE, couleurScore);
        }
        al_draw_circle(x, PASTILLES_Y, RAYON_PASTILLE, COULEUR_TEXTE, EPAISSEUR_BORD);
    }
}

/*
 * Les deux portraits (affichage.h : leurs cases de personnages.png agrandies trois fois), centres dans leurs
 * cadres : le joueur a pied, de face et debout ; le PNJ avec la ligne de son rang, comme dans la ville.
 */
static void affichageDessinerVisages(const Ressources *r, const Jeu *jeu, float cx) {
    float demi = (float)(TAILLE_SPRITE * FACTEUR_PORTRAIT_DUEL) / 2.0f;
    float y = (PORTRAIT_Y1 + PORTRAIT_Y2) / 2.0f - demi;

    al_hold_bitmap_drawing(1);
    affichageDessinerCase(r != NULL ? r->personnages : NULL, TAILLE_SPRITE, NB_POSES * DIR_BAS, LIGNE_JOUEUR_PIED,
                          cx - DECALAGE_PORTRAIT - demi, y, FACTEUR_PORTRAIT_DUEL, TEINTE_NORMALE);
    affichageDessinerPnj(r, jeu, jeu->pnjDuel, cx + DECALAGE_PORTRAIT - demi, y, FACTEUR_PORTRAIT_DUEL);
    al_hold_bitmap_drawing(0);
}

/*
 * Les trois icones de choix au centre (duel.png agrandi deux fois), le coup `selection` en surbrillance ; une
 * selection hors de 0 a NB_COUPS - 1 (-1 a la mise) n'en surligne aucun.
 */
static void affichageDessinerIcones(const Ressources *r, float cx, int selection) {
    float premier = cx - (NB_COUPS * CADRE_ICONE + (NB_COUPS - 1) * ECART_ICONES) / 2.0f;
    float pas = CADRE_ICONE + ECART_ICONES;
    float demiIcone = (float)(TAILLE_ICONE_DUEL * FACTEUR_ICONE_DUEL) / 2.0f;
    int c;

    for (c = 0; c < NB_COUPS; c++) {
        float x = premier + (float)c * pas;
        int choisie = c == selection;

        affichageCadre(x, ICONES_Y1, x + CADRE_ICONE, ICONES_Y1 + CADRE_ICONE,
                       choisie ? al_map_rgb(70, 78, 100) : COULEUR_PANNEAU,
                       choisie ? COULEUR_SURBRILLANCE : COULEUR_BORD, choisie ? EPAISSEUR_SELECTION : EPAISSEUR_BORD);
        affichageTexte(r, x + CADRE_ICONE / 2.0f, ICONES_Y1 + CADRE_ICONE - 26.0f, ECHELLE_TEXTE_MIN,
                       choisie ? COULEUR_SURBRILLANCE : COULEUR_TEXTE, ALLEGRO_ALIGN_CENTRE, duelNomCoup((Coup)c));
    }
    /* l'icone au-dessus du nom, a 8 pixels du haut du cadre */
    al_hold_bitmap_drawing(1);
    for (c = 0; c < NB_COUPS; c++) {
        affichageDessinerCoup(r, c, premier + (float)c * pas + CADRE_ICONE / 2.0f,
                              ICONES_Y1 + MARGE / 2.0f + demiIcone, FACTEUR_ICONE_DUEL);
    }
    al_hold_bitmap_drawing(0);
}

/*
 * Revelation (3.5.10) : les deux coups (leurs icones) apparaissent en meme temps, en NB_ETAPES_MAINS etapes
 * sur la duree de l'animation ; a l'etape k (1 a 3), l'icone est agrandie k fois. A la resolution, elles
 * restent a la derniere etape.
 */
static void affichageDessinerMains(const Ressources *r, const Duel *duel, float cx) {
    int total = DUREE_REVELATION_S * FPS;
    int etape = NB_ETAPES_MAINS - 1;

    if (duel->etat == D_REVELATION && total > 0) {
        /* timerAnim borne d'abord : aucun debordement d'entier meme pour une valeur absurde */
        int ecoule = total - bornerEntier(duel->timerAnim, 0, total);

        etape = bornerEntier(ecoule * NB_ETAPES_MAINS / total, 0, NB_ETAPES_MAINS - 1);
    }
    al_hold_bitmap_drawing(1);
    affichageDessinerCoup(r, (int)duel->coupJoueur, cx - DECALAGE_PORTRAIT, MAINS_Y, etape + 1);
    affichageDessinerCoup(r, (int)duel->coupPnj, cx + DECALAGE_PORTRAIT, MAINS_Y, etape + 1);
    al_hold_bitmap_drawing(0);
}

/*
 * Resolution : "Gagné !", "Perdu !" ou "Égalité !" selon resultatManche (3.5.10), sur son fond (le texte est
 * ecrit sur la ville assombrie). Resultat inconnu : rien.
 */
static void affichageDessinerResultat(const Ressources *r, float cx, int resultat) {
    const char *texte = NULL;
    ALLEGRO_COLOR couleur = COULEUR_TEXTE;

    if (resultat == RESULTAT_VICTOIRE_JOUEUR) {
        texte = "Gagné !";
        couleur = COULEUR_GAIN;
    } else if (resultat == RESULTAT_VICTOIRE_PNJ) {
        texte = "Perdu !";
        couleur = COULEUR_ALERTE;
    } else if (resultat == RESULTAT_EGALITE) {
        texte = "Égalité !";
    }
    if (texte == NULL) {
        return;
    }
    affichageTexteCentreEncre(r, cx, RESULTAT_Y, ECHELLE_RESULTAT, couleur, texte, 1);
}

/* Jauge du temps de choix, en bas, pendant D_CHOIX : elle se vide avec timerChoix (3.5.3). */
static void affichageDessinerJaugeChoix(const Duel *duel, float cx) {
    double plein = (double)DUREE_CHOIX_DUEL_S * FPS;
    float fraction = (float)borner(duel->timerChoix / plein, 0.0, 1.0);
    float x1 = cx - JAUGE_DEMI_LARGEUR;

    affichageCadre(x1, JAUGE_Y1, cx + JAUGE_DEMI_LARGEUR, JAUGE_Y2, COULEUR_NOIR, COULEUR_BORD,
                   EPAISSEUR_BORD);
    al_draw_filled_rectangle(x1 + 3.0f, JAUGE_Y1 + 3.0f, x1 + 3.0f + (2.0f * JAUGE_DEMI_LARGEUR - 6.0f) * fraction,
                             JAUGE_Y2 - 3.0f, COULEUR_SURBRILLANCE);
}

/* Ce qui depend de l'etape : touches de la mise, jauge du choix, mains, texte du resultat. */
static void affichageDessinerEtapeDuel(const Ressources *r, const Duel *duel, const EtatEntrees *e, float cx) {
    static const AideTouche MISE[] = { { ACT_INTERAGIR, "Accepter" }, { ACT_ANNULER, "Fuir" } };
    /* choix direct (3.5.8 ; manette : reponse de Constantin n. 10) : 1 2 3 au clavier, X Y B a la manette */
    static const AideTouche CHOIX[] = {
        { ACT_DUEL_PIERRE, "Pierre" }, { ACT_DUEL_FEUILLE, "Feuille" }, { ACT_DUEL_CISEAUX, "Ciseaux" },
        { ACT_INTERAGIR, "Valider" }
    };

    if (duel->etat == D_MISE) {
        affichageLigneAide(r, e, MISE, 2, cx, AIDE_DUEL_Y);
    } else if (duel->etat == D_CHOIX) {
        affichageLigneAide(r, e, CHOIX, (int)(sizeof CHOIX / sizeof CHOIX[0]), cx, AIDE_DUEL_Y);
        affichageDessinerJaugeChoix(duel, cx);
    } else if (duel->etat == D_REVELATION || duel->etat == D_RESOLUTION) {
        affichageDessinerMains(r, duel, cx);
        if (duel->etat == D_RESOLUTION) {
            affichageDessinerResultat(r, cx, duel->resultatManche);
        }
    }
}

/*
 * L'enjeu en haut au centre, entre les deux portraits, sur deux lignes au plus. Le cadre laisse MARGE / 2 au-dessus
 * et au-dessous du texte (interligne de la derniere ligne non compris) : sur deux lignes, il finit en y = 180,
 * 8 pixels au-dessus des cartes de choix (ICONES_Y1).
 */
static void affichageDessinerEnjeu(const Ressources *r, const Enjeu *enjeu, float cx) {
    char texte[MAX_TEXTE];
    float largeurMax = 2.0f * (DECALAGE_PORTRAIT - PORTRAIT_DEMI_LARGEUR) - 4.0f * MARGE;
    ZoneTexte zone = { 0.0f, HAUT_PANNEAUX + MARGE / 2.0f, 0.0f, 2.0f * PAS_LIGNE, ECHELLE_TEXTE_MIN,
                       ALLEGRO_ALIGN_CENTRE };
    int nbLignes;

    affichageTexteEnjeu(enjeu, texte, sizeof texte);
    nbLignes = bornerEntier(affichageNbLignes(r, largeurMax, ECHELLE_TEXTE_MIN, texte), 1, 2);
    zone.largeur = (float)affichageLargeurTexte(r, ECHELLE_TEXTE_MIN, texte);
    zone.largeur = zone.largeur < largeurMax ? zone.largeur : largeurMax;
    zone.x = cx - zone.largeur / 2.0f;
    affichageCadre(zone.x - MARGE, HAUT_PANNEAUX, zone.x + zone.largeur + MARGE,
                   HAUT_PANNEAUX + MARGE + (float)(nbLignes - 1) * PAS_LIGNE
                   + (float)affichageHauteurLigne(ECHELLE_TEXTE_MIN),
                   COULEUR_PANNEAU, COULEUR_SURBRILLANCE, EPAISSEUR_BORD);
    /* sur une ligne (les enjeux du vrai quartier), le texte est centre sur ses lettres dans son cadre */
    if (nbLignes == 1) {
        affichageTexteCentreEncre(r, cx, zone.y, ECHELLE_TEXTE_MIN, COULEUR_TEXTE, texte, 0);
    } else {
        affichageTexteZone(r, &zone, COULEUR_TEXTE, texte);
    }
}

void affichageDessinerDuel(const Ressources *r, const Jeu *jeu, const EtatEntrees *e) {
    const Duel *duel = &jeu->duel;
    const Pnj *p = affichagePnj(jeu, jeu->pnjDuel);
    float gauche;
    float droite;
    float cx;

    affichagePlaceLibre(jeu, &gauche, &droite);
    cx = (gauche + droite) / 2.0f;
    affichageVoile(OPACITE_VOILE);
    affichageDessinerPortrait(r, cx - DECALAGE_PORTRAIT, "Vous", duel->scoreJoueur, COULEUR_GAIN);
    affichageDessinerPortrait(r, cx + DECALAGE_PORTRAIT, p != NULL ? affichageChampTexte(p->nom, sizeof p->nom) : "",
                              duel->scorePnj, COULEUR_ALERTE);
    affichageDessinerVisages(r, jeu, cx);
    affichageDessinerEnjeu(r, &duel->enjeu, cx);
    /*
     * a la mise, aucun coup n'est encore choisi et les fleches ne bougent rien : pas de carte en surbrillance
     * (affichage.h, fige, decrit l'ecran du duel "avec la selection en surbrillance" : c'est vrai des le choix)
     */
    affichageDessinerIcones(r, cx, duel->etat == D_MISE ? -1 : duel->selection);
    affichageDessinerEtapeDuel(r, duel, e, cx);
}

/* ---------------------------------------------------------------- menus et pause (3.6.5, 3.6.6) */

#define ECHELLE_TITRE_MENU 5
#define TITRE_MENU_Y 180.0f
#define ECHELLE_ENTREE 3
#define AIDE_MENU_Y 594.0f        /* fond de la ligne d'aide (MARGE_AIDE autour) de 588 a 615, 6 pixels au-dessus du
                                     cadre jaune de la case active de la barre rapide (y = 622), comme les panneaux ;
                                     celle de l'exploration (Y_AIDE_EXPLORATION, en-tete fige) en laisse 4 */
#define NB_COLONNES_CONTROLES 3
#define ECART_LIGNES_CONTROLES 2.0f   /* en plus du pas de ligne, entre deux lignes du tableau */
#define ECART_LIGNES_SERRE 1.0f       /* le meme en pause sous la mini-carte : le tableau finit au-dessus de la barre */

/*
 * Credit du plan : les rues du quartier viennent d'OpenStreetMap (licence ODbL), qui demande de citer sa
 * source. Une ligne discrete en bas de l'ecran des controles.
 */
#define CREDIT_PLAN "Plan : © les contributeurs d'OpenStreetMap"
#define CREDIT_PLAN_Y 684.0f

/* Tableau des controles du 3.6.2, ligne d'en-tete comprise. */
static const char *const CONTROLES[][NB_COLONNES_CONTROLES] = {
    { "Action", "Clavier / souris", "Manette (type Xbox)" },
    { "Déplacement à 360°", "Z, Q, S, D (ou flèches)", "Stick gauche" },
    { "Interagir / valider", "E", "Bouton A" },
    { "Annuler / retour", "Échap ou Retour arrière", "Bouton B" },
    { "Ouvrir l'inventaire", "TAB", "Bouton Y" },
    { "Sélection rapide d'un objet", "Touches 1 à 5 ou molette", "Gâchettes LB / RB" },
    { "Mini-carte", "M", "Bouton Select (Back)" },
    { "Pause / menu", "Échap", "Bouton Start" },
    { "Navigation dans les menus", "Flèches ou souris", "Croix directionnelle ou stick gauche" }
};

#define NB_LIGNES_CONTROLES ((int)(sizeof CONTROLES / sizeof CONTROLES[0]))

/* Colonnes du tableau : debut et largeur, en pixels (la premiere et la deuxieme tiennent sans coupure). */
static const float COLONNES_X[NB_COLONNES_CONTROLES] = { 16.0f, 464.0f, 864.0f };
static const float COLONNES_LARGEUR[NB_COLONNES_CONTROLES] = { 432.0f, 384.0f, 400.0f };

/* Nombre de lignes de texte de la ligne `ligne` du tableau : celui de sa case la plus haute, au moins un. */
static int affichageLignesControle(const Ressources *r, int ligne) {
    int nbLignes = 1;
    int colonne;

    for (colonne = 0; colonne < NB_COLONNES_CONTROLES; colonne++) {
        int n = affichageNbLignes(r, COLONNES_LARGEUR[colonne], ECHELLE_TEXTE_MIN, CONTROLES[ligne][colonne]);

        nbLignes = n > nbLignes ? n : nbLignes;
    }
    return nbLignes;
}

/*
 * Pendant la pause, le tableau est ecrit sur la ville assombrie : un fond sous tout le tableau, de `y` (haut de
 * la premiere ligne) au bas du texte de la derniere ligne, les lignes separees de `ecart` pixels en plus du pas,
 * sur la largeur des traits de separation.
 */
static void affichageFondControles(const Ressources *r, float y, float ecart) {
    float fin = y;
    int ligne;

    for (ligne = 0; ligne < NB_LIGNES_CONTROLES; ligne++) {
        fin += (float)affichageLignesControle(r, ligne) * PAS_LIGNE + ecart;
    }
    /* le pas de la derniere ligne compte l'ecart et l'interligne sous son texte */
    fin -= ecart + PAS_LIGNE - (float)affichageHauteurLigne(ECHELLE_TEXTE_MIN);
    affichageFondTexte(BORD_ECRAN, y, LARGEUR_ECRAN - BORD_ECRAN, fin);
}

/*
 * Le tableau, sous l'entree "Retour" (dont la place est fixee par menuRectangleEntree). Pendant la pause,
 * l'habillage reste a l'ecran : le tableau commence alors sous la mini-carte si elle est visible, son fond (qui
 * deborde du texte de MARGE_AIDE) a MARGE / 2 du cadre de la mini-carte, et ses lignes se serrent d'un pixel
 * (ECART_LIGNES_SERRE) pour qu'il finisse au-dessus de la barre rapide ; il a son fond (affichageFondControles).
 * Hors pause, le credit du plan est ecrit en bas de l'ecran.
 */
static void affichageDessinerControles(const Ressources *r, const Jeu *jeu) {
    const Menu *m = &jeu->menu;
    RectanglePixels retour = menuRectangleEntree(m, menuNbEntrees(m) - 1);
    float y = (float)(retour.y + retour.hauteur) + MARGE;
    float ecart = ECART_LIGNES_CONTROLES;
    int ligne;
    int colonne;

    if (jeu->etat == JEU_PAUSE && jeu->miniCarteVisible && y < MINI_Y2 + MARGE / 2.0f + MARGE_AIDE) {
        y = MINI_Y2 + MARGE / 2.0f + MARGE_AIDE;
        ecart = ECART_LIGNES_SERRE;
    }
    if (jeu->etat == JEU_PAUSE) {
        affichageFondControles(r, y, ecart);
    }

    for (ligne = 0; ligne < NB_LIGNES_CONTROLES; ligne++) {
        for (colonne = 0; colonne < NB_COLONNES_CONTROLES; colonne++) {
            ZoneTexte zone = { COLONNES_X[colonne], y, COLONNES_LARGEUR[colonne], 2.0f * PAS_LIGNE,
                               ECHELLE_TEXTE_MIN, ALLEGRO_ALIGN_LEFT };

            affichageTexteZone(r, &zone, ligne == 0 ? COULEUR_NOM : COULEUR_TEXTE, CONTROLES[ligne][colonne]);
        }
        y += (float)affichageLignesControle(r, ligne) * PAS_LIGNE + ecart;
        /*
         * trait d'un pixel sur la rangee y - 3 (centre de la rangee : y - 2,5), dans l'interligne : 2 pixels sous
         * les jambages de la ligne et 2 au-dessus de la suivante quand les lignes sont serrees, 3 et 2 sinon. En
         * pause, le bord du fond ferme le tableau : pas de trait sous la derniere ligne, qui doublerait ce bord.
         */
        if (jeu->etat != JEU_PAUSE || ligne < NB_LIGNES_CONTROLES - 1) {
            al_draw_line(BORD_ECRAN, y - 2.5f, LARGEUR_ECRAN - BORD_ECRAN, y - 2.5f, COULEUR_BORD, 1.0f);
        }
    }
    /* pendant la pause, la barre rapide occupe le bas de l'ecran : le credit n'y est pas repete */
    if (jeu->etat != JEU_PAUSE) {
        ZoneTexte credit = { BORD_ECRAN, CREDIT_PLAN_Y, LARGEUR_ECRAN - 2.0f * BORD_ECRAN, PAS_LIGNE,
                             ECHELLE_TEXTE_MIN, ALLEGRO_ALIGN_CENTRE };

        affichageTexteZone(r, &credit, COULEUR_TEXTE_GRIS, CREDIT_PLAN);
    }
}

/* Libelle d'une entree ; sur l'ecran des options, les deux volumes y ajoutent leur valeur (3.6.6). */
static int affichageTexteEntree(const Menu *m, int indice, char *tampon, size_t taille) {
    int estVolume = m->ecran == ECRAN_OPTIONS && (indice == 0 || indice == 1);
    int volume = indice == 0 ? m->volumeMusique : m->volumeEffets;

    if (estVolume) {
        snprintf(tampon, taille, "%s : %d", menuTexteEntree(m, indice), volume);
    } else {
        copierTexte(tampon, taille, menuTexteEntree(m, indice));
    }
    return estVolume;
}

/*
 * Une entree dans son rectangle (menuRectangleEntree), la selection en surbrillance. Le libelle est a
 * l'echelle ECHELLE_ENTREE s'il tient dans le rectangle (marges comprises) ; sinon a l'echelle minimale, sur
 * autant de lignes qu'il en faut ("Quitter vers le menu principal" en prend deux). Sur une ligne, il est centre
 * sur ses lettres, comme le titre au-dessus (affichageTexteCentreEncre).
 */
static void affichageDessinerEntree(const Ressources *r, const Menu *m, int indice) {
    RectanglePixels z = menuRectangleEntree(m, indice);
    int choisie = indice == m->selection;
    ALLEGRO_COLOR couleur = choisie ? COULEUR_TEXTE_FONCE : COULEUR_TEXTE;
    char texte[MAX_TEXTE];
    int estVolume = affichageTexteEntree(m, indice, texte, sizeof texte);
    ZoneTexte zone = { (float)z.x + MARGE, 0.0f, (float)z.largeur - 2.0f * MARGE, 0.0f, ECHELLE_ENTREE,
                       ALLEGRO_ALIGN_CENTRE };
    float hauteurTexte;
    int nbLignes;
    int k;

    if (affichageLargeurTexte(r, zone.echelle, texte) > zone.largeur) {
        zone.echelle = ECHELLE_TEXTE_MIN;
    }
    nbLignes = affichageNbLignes(r, zone.largeur, zone.echelle, texte);
    hauteurTexte = (float)affichageHauteurLigne(zone.echelle)
                   + (float)((nbLignes - 1) * affichagePasLigne(zone.echelle));
    zone.y = (float)z.y + ((float)z.hauteur - hauteurTexte) / 2.0f;
    affichageCadre((float)z.x, (float)z.y, (float)(z.x + z.largeur), (float)(z.y + z.hauteur),
                   choisie ? COULEUR_SURBRILLANCE : COULEUR_PANNEAU, COULEUR_BORD, choisie ? 0.0f : EPAISSEUR_BORD);
    if (estVolume) {
        int volume = bornerEntier(indice == 0 ? m->volumeMusique : m->volumeEffets, 0, VOLUME_MAX);
        float pas = ((float)z.largeur - 2.0f * MARGE) / VOLUME_MAX;

        /* le libelle monte en haut du rectangle pour laisser la place a la jauge */
        zone.y = (float)z.y + 8.0f;
        for (k = 0; k < VOLUME_MAX; k++) {
            float x = (float)z.x + MARGE + (float)k * pas;

            al_draw_filled_rectangle(x + 1.0f, (float)(z.y + z.hauteur) - 16.0f, x + pas - 1.0f,
                                     (float)(z.y + z.hauteur) - 8.0f,
                                     k < volume ? (choisie ? COULEUR_TEXTE_FONCE : COULEUR_GAIN) : COULEUR_BORD);
        }
    }
    zone.y = zone.y > (float)z.y ? zone.y : (float)z.y;
    zone.hauteur = (float)(z.y + z.hauteur) - zone.y;
    if (nbLignes == 1) {
        affichageTexteCentreEncre(r, zone.x + zone.largeur / 2.0f, zone.y, zone.echelle, couleur, texte, 0);
    } else {
        affichageTexteZone(r, &zone, couleur, texte);
    }
}

/*
 * Titre du menu (menuTitre), centre au-dessus des entrees en x = LARGEUR_ECRAN / 2. Pendant la pause, la
 * mini-carte reste a l'ecran, a droite : le titre tient alors entre elle (affichagePlaceLibre) et le point
 * symetrique a gauche. Il prend la plus grande echelle, jusqu'a ECHELLE_TITRE_MENU, a laquelle il tient sur
 * une ligne, centre sur ses lettres (affichageTexteCentreEncre) ; a l'echelle minimale, s'il ne tient toujours
 * pas, il passe a la ligne (aucun titre de menus.c n'en arrive la). Pendant la pause, il est ecrit sur la ville
 * assombrie et a son fond : aucun PNJ ni decor ne se voit entre ses lettres. Mini-carte ouverte, la place libre
 * fait 528 pixels : "Quitter la partie ?" (19 caracteres) n'y tient qu'a l'echelle 3, celle des boutons ; il
 * reste entier sur une ligne plutot que d'etre coupe en deux ou raccourci.
 */
static void affichageDessinerTitreMenu(const Ressources *r, const Jeu *jeu) {
    const char *titre = menuTitre(&jeu->menu);
    float gauche = BORD_ECRAN;
    float bord = LARGEUR_ECRAN - BORD_ECRAN;
    ZoneTexte zone;

    if (jeu->etat == JEU_PAUSE) {
        affichagePlaceLibre(jeu, &gauche, &bord);
    }
    zone.x = LARGEUR_ECRAN - bord;
    zone.y = TITRE_MENU_Y;
    zone.largeur = 2.0f * bord - LARGEUR_ECRAN;
    zone.hauteur = 0.0f;
    zone.echelle = ECHELLE_TITRE_MENU;
    zone.alignement = ALLEGRO_ALIGN_CENTRE;

    while (zone.echelle > ECHELLE_TEXTE_MIN && (float)affichageLargeurTexte(r, zone.echelle, titre) > zone.largeur) {
        zone.echelle--;
    }
    if ((float)affichageLargeurTexte(r, zone.echelle, titre) <= zone.largeur) {
        affichageTexteCentreEncre(r, zone.x + zone.largeur / 2.0f, zone.y, zone.echelle, COULEUR_NOM, titre,
                                  jeu->etat == JEU_PAUSE);
        return;
    }
    zone.hauteur = (float)(affichageHauteurLigne(zone.echelle) + affichagePasLigne(zone.echelle));
    if (jeu->etat == JEU_PAUSE) {
        affichageFondZone(r, &zone, titre);
    }
    affichageTexteZone(r, &zone, COULEUR_NOM, titre);
}

void affichageDessinerMenu(const Ressources *r, const Jeu *jeu, const EtatEntrees *e) {
    static const AideTouche AIDES[] = { { ACT_INTERAGIR, "Valider" }, { ACT_ANNULER, "Retour" } };
    static const AideTouche AIDES_PAUSE[] = { { ACT_INTERAGIR, "Valider" }, { ACT_ANNULER, "Reprendre" } };
    const Menu *m = &jeu->menu;
    int i;

    if (jeu->etat == JEU_PAUSE) {
        affichageVoile(OPACITE_VOILE);
    }
    affichageDessinerTitreMenu(r, jeu);
    for (i = 0; i < menuNbEntrees(m); i++) {
        affichageDessinerEntree(r, m, i);
    }
    if (m->ecran == ECRAN_CONTROLES) {
        affichageDessinerControles(r, jeu);
    } else {
        /* Annuler ne fait rien sur le menu principal et referme la pause (menus.h) */
        affichageLigneAide(r, e, m->ecran == ECRAN_PAUSE ? AIDES_PAUSE : AIDES, m->ecran == ECRAN_PRINCIPAL ? 1 : 2,
                           LARGEUR_ECRAN / 2.0f, AIDE_MENU_Y);
    }
}

/* ---------------------------------------------------------------- presentation, fins, fondu */

#define ECHELLE_GRAND_TITRE 6

/* 3.1.2, en quelques lignes. */
static const char SCENARIO[] =
    "Ce matin, vous vous réveillez en retard : votre carte étudiante a disparu et vous n'avez pas un "
    "centime en poche. Il faut rejoindre l'ECE avant le début des cours, mais la porte ne s'ouvrira pas "
    "sans la carte, et la ville est trop grande pour être traversée à pied dans le temps imparti.";

/*
 * Les objectifs de la presentation, un par ligne avec son tiret, alignes a gauche dans un bloc centre a l'ecran :
 * les tirets sont en colonne, comme les marques du journal (centrees une a une, ils faisaient un escalier).
 */
static void affichageDessinerObjectifsPresentation(const Ressources *r, const Jeu *jeu) {
    char objectif[MAX_TEXTE];
    char lignes[NB_OBJECTIFS][MAX_TEXTE + 4];
    float largeurMax = 0.0f;
    int i;

    for (i = 0; i < NB_OBJECTIFS; i++) {
        float largeur;

        journalObjectif(i, jeu->inventaire.aCarteEtudiante, jeu->joueur.aLoueVelo, objectif, sizeof objectif);
        snprintf(lignes[i], sizeof lignes[i], "- %s", objectif);
        largeur = (float)affichageLargeurTexte(r, ECHELLE_TEXTE_MIN, lignes[i]);
        largeurMax = largeur > largeurMax ? largeur : largeurMax;
    }
    for (i = 0; i < NB_OBJECTIFS; i++) {
        affichageTexte(r, (LARGEUR_ECRAN - largeurMax) / 2.0f, 372.0f + (float)i * (PAS_LIGNE + 6.0f),
                       ECHELLE_TEXTE_MIN, COULEUR_TEXTE, ALLEGRO_ALIGN_LEFT, lignes[i]);
    }
}

void affichageDessinerPresentation(const Ressources *r, const Jeu *jeu, const EtatEntrees *e) {
    static const AideTouche AIDE[] = { { ACT_INTERAGIR, "Commencer" } };
    ZoneTexte scenario = { 140.0f, 170.0f, 1000.0f, 6.0f * PAS_LIGNE, ECHELLE_TEXTE_MIN, ALLEGRO_ALIGN_CENTRE };
    char ligne[MAX_TEXTE + 4];
    char temps[16];

    /* les grands textes sont centres sur leurs lettres (affichageTexteCentreEncre), comme le titre du menu */
    affichageTexteCentreEncre(r, LARGEUR_ECRAN / 2.0f, 60.0f, ECHELLE_GRAND_TITRE, COULEUR_NOM, "BackToSchool", 0);
    affichageTexteZone(r, &scenario, COULEUR_TEXTE, SCENARIO);
    affichageTexteCentreEncre(r, LARGEUR_ECRAN / 2.0f, 330.0f, ECHELLE_TITRE, COULEUR_NOM, "Objectifs", 0);
    affichageDessinerObjectifsPresentation(r, jeu);
    tempsFormater(&jeu->chrono, temps, sizeof temps);
    snprintf(ligne, sizeof ligne, "Temps imparti : %s", temps);
    affichageTexteCentreEncre(r, LARGEUR_ECRAN / 2.0f, 480.0f, ECHELLE_TITRE, COULEUR_TEXTE, ligne, 0);
    affichageLigneAide(r, e, AIDE, 1, LARGEUR_ECRAN / 2.0f, 620.0f);
}

#define CADRE_FIN_Y1 220.0f
#define CADRE_FIN_Y2 400.0f

/*
 * JEU_VICTOIRE : "Victoire !" et le temps restant (3.1.6). JEU_DEFAITE : "Temps écoulé" (3.1.4), seul, donc
 * centre aussi en hauteur dans le cadre. Les textes sont centres sur leurs lettres dans le cadre, centre a
 * l'ecran (affichageTexteCentreEncre).
 */
void affichageDessinerFin(const Ressources *r, const Jeu *jeu, const EtatEntrees *e) {
    static const AideTouche AIDE[] = { { ACT_INTERAGIR, "Menu principal" } };
    float milieu = (CADRE_FIN_Y1 + CADRE_FIN_Y2) / 2.0f;
    char temps[16];
    char ligne[48];

    affichageVoile(OPACITE_VOILE);
    affichageCadre(320.0f, CADRE_FIN_Y1, LARGEUR_ECRAN - 320.0f, CADRE_FIN_Y2, COULEUR_PANNEAU, COULEUR_BORD,
                   EPAISSEUR_BORD);
    if (jeu->etat == JEU_VICTOIRE) {
        affichageTexteCentreEncre(r, LARGEUR_ECRAN / 2.0f, 250.0f, ECHELLE_GRAND_TITRE, COULEUR_GAIN, "Victoire !", 0);
        tempsFormater(&jeu->chrono, temps, sizeof temps);
        snprintf(ligne, sizeof ligne, "Temps restant : %s", temps);
        affichageTexteCentreEncre(r, LARGEUR_ECRAN / 2.0f, 350.0f, ECHELLE_TITRE, COULEUR_TEXTE, ligne, 0);
    } else {
        affichageTexteCentreEncre(r, LARGEUR_ECRAN / 2.0f,
                                  milieu - (float)affichageHauteurLigne(ECHELLE_GRAND_TITRE) / 2.0f,
                                  ECHELLE_GRAND_TITRE, COULEUR_ALERTE, "Temps écoulé", 0);
    }
    affichageLigneAide(r, e, AIDE, 1, LARGEUR_ECRAN / 2.0f, 600.0f);
}

/* JEU_PORTE : le voile monte de 0 a 1 pendant la premiere moitie du fondu, puis redescend (3.4.1). */
void affichageDessinerFondu(const Jeu *jeu) {
    double progression = borner(jeu->fonduRestant / DUREE_FONDU_PORTE_S, 0.0, 1.0);

    affichageVoile((float)(1.0 - fabs(2.0 * progression - 1.0)));
}

void affichageDessinerCurseurRapide(const Jeu *jeu) {
    if (jeu == NULL || jeu->curseurInventaire < NB_CASES || jeu->curseurInventaire >= NB_CASES_CURSEUR) {
        return;
    }
    affichageEntourerCurseur(affichageCaseRapide(jeu->curseurInventaire - NB_CASES));
}
