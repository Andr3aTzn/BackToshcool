#ifndef AFFICHAGE_H
#define AFFICHAGE_H

#include <stddef.h>

#include <allegro5/allegro.h>
#include <allegro5/allegro_font.h>

#include "camera.h"
#include "entrees.h"
#include "jeu.h"

/*
 * Module affichage : dessine une image complete du jeu a partir de la structure Jeu. Il ne modifie jamais
 * le jeu.
 *
 * Images : cinq planches PNG lues dans <dossier des donnees>/images/ (tuiles.png, decors.png,
 * personnages.png, objets.png, duel.png), fabriquees par un script de preparation (non livre) ; la
 * place de chaque dessin est decrite dans images/planches.txt et reprise par les constantes ci-dessous.
 * Un point de dessin fait 2 x 2 pixels, comme la police : une image n'est jamais dessinee a une echelle
 * qui ne serait pas un nombre entier.
 *
 * Police : la police integree d'Allegro (8 x 8 pixels), dessinee agrandie par une transformation. Mesure
 * sur ce projet : elle contient les lettres accentuees francaises, « », l'euro et ©, mais PAS l'apostrophe
 * courbe, le signe moins typographique ni les points de suspension : n'utiliser que ' - et trois points.
 * 3.6.6 : aucun texte n'est dessine a une echelle inferieure a ECHELLE_TEXTE_MIN (caracteres de 16 pixels).
 */

#define ECHELLE_TEXTE_MIN 2

#define DOSSIER_IMAGES "images"     /* sous-dossier du dossier des donnees */
#define TAILLE_SPRITE 32            /* case d'un personnage ou d'un objet, en pixels : deux tuiles */
#define TAILLE_CASE_DECOR 48        /* case d'un decor dans decors.png */
#define TAILLE_ICONE_DUEL 48        /* case de pierre, feuille, ciseaux dans duel.png */
#define NB_VARIANTES_SOL 4          /* lignes de variantes dans tuiles.png */
#define COLONNE_PASSAGE_NORD_SUD 8  /* tuiles.png : passage pieton d'une chaussee nord-sud */
#define COLONNE_TOIT 9              /* tuiles.png : toit d'un batiment */
#define LIGNE_BORDS_TOIT 4          /* tuiles.png : bords de toit (colonnes 0 nord, 1 sud, 2 ouest, 3 est) */
#define COLONNE_TAPIS_ECOLE 4       /* tuiles.png, ligne LIGNE_BORDS_TOIT : tapis de l'entree de l'ECE */

typedef struct {
    ALLEGRO_FONT *police;           /* police integree d'Allegro */
    ALLEGRO_BITMAP *tuiles;         /* sols et toits, cases de TAILLE_TUILE pixels */
    ALLEGRO_BITMAP *decors;         /* decors, cases de TAILLE_CASE_DECOR pixels */
    ALLEGRO_BITMAP *personnages;    /* joueur et PNJ, cases de TAILLE_SPRITE pixels */
    ALLEGRO_BITMAP *objets;         /* icones des objets, cases de TAILLE_SPRITE pixels */
    ALLEGRO_BITMAP *duel;           /* pierre, feuille, ciseaux, cases de TAILLE_ICONE_DUEL pixels */
} Ressources;

/*
 * Cree la police et lit les cinq planches dans <dossier>/DOSSIER_IMAGES/. A appeler apres al_init,
 * al_init_font_addon, al_init_primitives_addon et al_init_image_addon, une fois la fenetre creee (ou un
 * bitmap cible choisi).
 * Retourne 1 si tout est charge. Sinon 0 : `erreur` nomme ce qui manque ("images/tuiles.png : fichier
 * illisible", ou la police), et tout ce qui avait ete charge est libere (les champs sont remis a NULL).
 * Une planche plus petite que ce que planches.txt annonce est refusee de la meme facon.
 */
int affichageCharger(Ressources *r, const char *dossier, char *erreur, size_t tailleErreur);

/* Libere la police et les planches. Peut etre appelee meme si affichageCharger a echoue. */
void affichageLiberer(Ressources *r);

/*
 * Dessine l'image du tour dans la cible de dessin courante (fenetre ou bitmap), de LARGEUR_ECRAN x
 * HAUTEUR_ECRAN pixels. N'appelle pas al_flip_display. `e` sert aux aides a l'ecran (entreesNomAide).
 *
 * LA VILLE (tous les etats de partie sauf JEU_PRESENTATION) : la section du joueur vue par la camera
 * (cameraCalculer), en tuiles de TAILLE_TUILE pixels. Dans l'ordre :
 *  1. Les sols : pour chaque tuile visible, la case de tuiles.png de colonne TypeSol et de ligne
 *     « variante ». La variante (0 a NB_VARIANTES_SOL - 1) ne depend que de la position de la tuile : elle
 *     est toujours la meme pour une tuile donnee, et ne dessine aucun motif regulier visible. Pour SOL_EAU
 *     seulement, la variante avance d'un cran deux fois par seconde de jeu (d'apres jeu->chrono.restant) :
 *     l'eau scintille tant que le temps s'ecoule. Un SOL_PASSAGE_PIETON prend la colonne
 *     COLONNE_PASSAGE_NORD_SUD quand la chaussee qu'il coupe va du nord au sud : en partant de la tuile et
 *     en traversant les tuiles de passage, la route la plus proche est au-dessus ou au-dessous plutot qu'a
 *     gauche ou a droite.
 *  2. Les batiments (DECOR_BATIMENT) : la case COLONNE_TOIT (meme variante), puis un bord de toit sur
 *     chaque cote ou la tuile voisine de la section n'est pas un batiment (hors de la section : pas de bord).
 *  3. Le tapis dore (COLONNE_TAPIS_ECOLE) sous chaque tuile DECOR_ENTREE_ECOLE.
 *  4. Ligne de tuiles par ligne de tuiles, du haut de l'ecran vers le bas, pour que ce qui est plus bas
 *     passe devant :
 *       - les decors de la ligne autres que le batiment : leur case de decors.png (colonne TypeDecor),
 *         posee en bas au centre de la tuile (le dessin deborde sur les tuiles voisines) ; un element deja
 *         fouille (3.4.1, « vide ») prend la ligne 1 de la planche, en gris ; un element a fouiller porte en
 *         plus un point jaune ; l'enseigne de l'ECE n'est posee qu'une fois, sur la premiere tuile d'entree
 *         de la section ;
 *       - les objets au sol encore actifs : leur icone de objets.png, centree sur la tuile ;
 *       - les PNJ dont la tuile est sur cette ligne : leur case de personnages.png (colonne TypePnj, ligne
 *         2 ou 3 selon que leur rang dans jeu->pnjs est pair ou impair), les pieds en bas de leur tuile ;
 *       - le joueur quand le bas de son corps est sur cette ligne : ligne 0 a pied, ligne 1 a velo ;
 *         colonne 2 x direction + pose ; la pose 1 alterne avec la pose 0 six fois par seconde de jeu tant
 *         qu'il se deplace (JEU_EXPLORATION et un axe de `e` non nul), sinon pose 0. Le bas de la case est
 *         pose au bas du corps du joueur (joueur.y + DEMI_COTE_JOUEUR), son centre sur joueur.x.
 *     Tout dessin de planche est fait entre al_hold_bitmap_drawing(1) et al_hold_bitmap_drawing(0).
 *
 * L'HABILLAGE (JEU_EXPLORATION, JEU_INVENTAIRE, JEU_DIALOGUE, JEU_DUEL, JEU_PORTE, JEU_PAUSE) :
 *  - l'horloge en haut de l'ecran (tempsFormater) ; en alerte elle est rouge et n'est dessinee que si
 *    tempsHorlogeVisible ; la variation de temps a cote d'elle tant que tempsFormaterVariation en donne une
 *    (3.1.5) ;
 *  - le compteur de pieces, affiche en permanence (3.4.2), avec l'icone de la piece ;
 *  - la barre d'acces rapide en bas de l'ecran : NB_RAPIDES emplacements, icone, nom et quantite de chaque
 *    objet, l'emplacement actif entoure (3.4.2 a) ;
 *  - le message du jeu (jeu->message) tant qu'il n'est pas vide ;
 *  - en JEU_EXPLORATION : la bulle d'invite au-dessus de l'element vise (interactionsTexteInvite, 3.4.1),
 *    une jauge pendant la fouille, et une ligne d'aide dont les touches suivent le dernier peripherique
 *    utilise (3.6.1, 3.6.6) ;
 *  - la mini-carte si jeu->miniCarteVisible : le plan des sections (placees par colonne et ligne), la
 *    section du joueur reperee et son titre (Section.titre), la section revelee par l'indice mise en
 *    evidence, la section courante en reduction avec la position du joueur, l'entree de l'ECE et la route
 *    du plan (jeu->chemin) (3.4.3). Elle montre aussi les stations Velo'v, pour qu'on puisse les reperer
 *    (3.2.2, etape 1 de la location) : sur le plan, un repere rouge (COULEUR_STATION) dans la case de chaque
 *    section qui en contient une ; dans la reduction, chaque station est un carre COULEUR_STATION d'au moins
 *    6 pixels de cote, centre sur sa tuile, dessine par-dessus les tuiles et sous le repere du joueur.
 *    Le plan doit rester lisible avec plus de cent sections. La mini-carte ne
 *    cache jamais le joueur : en JEU_EXPLORATION, quand le joueur est dessine dans la moitie droite de
 *    l'ecran, elle se dessine a gauche, a la place symetrique ; dans les autres etats elle reste a droite.
 *
 * JEU_INVENTAIRE (3.4.2 b), par-dessus la ville assombrie : la grille de 12 cases (4 x 3) et la barre
 * rapide avec le curseur, l'icone de chaque objet, l'argent, l'emplacement de la carte etudiante (son icone,
 * grisee tant qu'elle n'est pas trouvee), le journal de quete (les trois objectifs avec leur etat, les
 * indices, les missions), et la demande de confirmation quand jeu->confirmationJeter vaut 1.
 *
 * JEU_DIALOGUE (3.4.3) : une boite de texte en bas de l'ecran avec le nom du PNJ et son portrait (sa case de
 * personnages.png, agrandie deux fois) ; selon l'etat du dialogue : la phrase, les choix avec la selection
 * en surbrillance, le message, ou la liste d'achat ou de vente (dialogueTexteLigne) avec sa selection et
 * sa derniere reponse.
 *
 * JEU_DUEL (3.5.10), par-dessus la ville assombrie : les portraits du joueur et du PNJ en haut (leurs cases
 * de personnages.png, agrandies trois fois), l'enjeu en haut au centre, les trois icones de choix au centre
 * (duel.png, agrandies deux fois) avec la selection en surbrillance, le score en pastilles
 * (MANCHES_POUR_GAGNER par camp), la jauge du temps de choix en bas pendant D_CHOIX, avec une ligne d'aide
 * qui donne les touches du choix direct (entreesNomAide des trois ACT_DUEL_..., soit 1 2 3 au clavier et
 * X Y B a la manette) et celle de la validation ; a la mise, les touches pour accepter et pour fuir ; a la
 * revelation, les deux coups (leurs icones) apparaissent en meme temps, en trois etapes sur la duree de
 * l'animation ; a la resolution, le texte "Gagné !", "Perdu !" ou "Égalité !" selon resultatManche.
 *
 * JEU_PORTE : la ville sous un voile noir dont l'opacite monte puis redescend pendant le fondu (3.4.1).
 *
 * JEU_MENU et JEU_PAUSE (3.6.5, 3.6.6) : le titre (menuTitre) et les entrees dans leurs rectangles
 * (menuRectangleEntree), la selection en surbrillance ; l'ecran des controles affiche le tableau du 3.6.2
 * (clavier et manette) et, hors pause, le credit du plan en bas de l'ecran ; l'ecran des options affiche
 * les deux volumes. La pause se dessine par-dessus la ville assombrie.
 *
 * JEU_PRESENTATION : le titre, le scenario en quelques lignes (3.1.2), les objectifs, et la touche pour
 * commencer. JEU_VICTOIRE : "Victoire !" et le temps restant (3.1.6). JEU_DEFAITE : "Temps écoulé".
 */
void affichageDessiner(const Ressources *r, const Jeu *jeu, const EtatEntrees *e);

#endif
