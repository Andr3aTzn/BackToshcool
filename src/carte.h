#ifndef CARTE_H
#define CARTE_H

#include <stddef.h>

#include "constantes.h"
#include "objets.h"
#include "reglages.h"

/*
 * Module carte (3.3, 3.2.3, 3.4.1) : le monde decoupe en sections, chaque section etant une grille de
 * tuiles lue dans des fichiers texte (un fichier pour les sols, un pour les decors, un de metadonnees).
 * Toutes les coordonnees sont en tuiles : x vers la droite, y vers le bas, (0, 0) en haut a gauche.
 *
 * Le FORMAT des fichiers est provisoire (P19) : il n'est lu que par carte_fichiers.c.
 */

/* ---------------------------------------------------------------- types de base */

typedef enum { DIR_BAS, DIR_HAUT, DIR_GAUCHE, DIR_DROITE } Direction;   /* DIR_HAUT = nord */

typedef enum { MODE_PIED, MODE_VELO } ModeDeplacement;

typedef struct {
    int section;   /* indice de la section dans le monde */
    int x, y;      /* tuile */
} PositionTuile;

/* Sols : caractere du fichier sol.txt entre parentheses. */
typedef enum {
    SOL_VIDE,             /* (espace) rien : infranchissable */
    SOL_TROTTOIR,         /* (.) */
    SOL_HERBE,            /* (,) parc */
    SOL_ROUTE,            /* (=) interdite a pied, ouverte a velo (3.2.3, reponse de Constantin n. 8) */
    SOL_PASSAGE_PIETON,   /* (#) le seul endroit ou un pieton traverse une route */
    SOL_EAU,              /* (~) Rhone, Saone : infranchissable */
    SOL_QUAI,             /* (_) */
    SOL_INTERIEUR,        /* (:) sol d'un batiment : interdit a velo (3.2.2) */
    NB_TYPES_SOL
} TypeSol;

/* Decors : caractere du fichier decor.txt entre parentheses. */
typedef enum {
    DECOR_AUCUN,          /* (.) */
    DECOR_BATIMENT,       /* (B) bloque */
    DECOR_ARBRE,          /* (A) bloque */
    DECOR_OBSTACLE,       /* (O) bloque */
    DECOR_POUBELLE,       /* (P) bloque, fouillable */
    DECOR_BANC,           /* (N) bloque, fouillable */
    DECOR_BUISSON,        /* (U) bloque, fouillable */
    DECOR_STATION_VELO,   /* (V) bloque, station Velo'v */
    DECOR_PORTE,          /* (D) bloque, on entre en interagissant */
    DECOR_ENTREE_ECOLE,   /* (E) ne bloque pas : c'est la zone d'entree de l'ECE (3.1.4) */
    NB_TYPES_DECOR
} TypeDecor;

/* Elements interactifs d'une section, decrits par les metadonnees (3.4.1). */
typedef enum { ELEM_FOUILLE, ELEM_OBJET_AU_SOL, ELEM_PORTE, ELEM_STATION_VELO } TypeElement;

typedef struct {
    TypeElement type;
    int x, y;                           /* tuile de l'element */
    int actif;                          /* fouille : 1 tant qu'elle n'a pas ete fouillee ("vide" ensuite) ;
                                           objet au sol : 1 tant qu'il n'est pas ramasse ; sinon toujours 1 */
    int pieces;                         /* fouille : pieces trouvees (0 si aucune) */
    TypeObjet objet;                    /* fouille ou objet au sol : OBJET_AUCUN si aucun ; CARTE = la carte
                                           etudiante cachee ici (3.2.1) */
    int quantite;                       /* nombre d'objets */
    char sectionDestination[MAX_NOM];   /* porte : nom de la section d'arrivee */
    double xArrivee, yArrivee;          /* porte : position d'arrivee du joueur, en tuiles */
    int prix;                           /* station : prix de la location */
} Element;

typedef struct {
    char nom[MAX_NOM];          /* nom technique, unique, sans espace ni accent : c'est aussi le nom du dossier */
    char titre[MAX_TEXTE];      /* nom affiche au joueur ("Rue Bonnefoi") ; par defaut, le nom technique */
    int largeur, hauteur;       /* en tuiles */
    int interieur;              /* 1 = sous-section (batiment) */
    int colonne, ligne;         /* place sur la mini-carte ; -1 si non precisee */
    int voisins[4];             /* indice de la section voisine pour chaque Direction, -1 si aucune */
    TypeSol *sol;               /* largeur * hauteur cases, ligne par ligne (alloue) */
    TypeDecor *decor;           /* idem (alloue) */
    Element *elements;          /* tableau alloue */
    int nbElements;
    int capaciteElements;
} Section;

typedef struct {
    Section *sections;          /* tableau alloue */
    int nbSections;
    int capaciteSections;
    int sectionDepart;          /* -1 tant que le depart n'est pas defini */
    double xDepart, yDepart;
} Monde;

/* ---------------------------------------------------------------- construction (carte.c) */

/* Monde vide, alloue. NULL si l'allocation echoue. */
Monde *mondeCreer(void);

/* Libere le monde et tout ce qu'il contient. Accepte NULL. */
void mondeLiberer(Monde *monde);

/*
 * Ajoute une section a partir du texte de ses deux grilles (lignes separees par '\n', "\r\n" accepte, la
 * derniere ligne peut finir sans '\n'). Les deux grilles doivent avoir les memes dimensions et toutes les
 * lignes la meme longueur ; les caracteres sont ceux listes dans TypeSol et TypeDecor.
 * Cree automatiquement un element ELEM_FOUILLE vide (0 piece, aucun objet, actif) pour chaque decor
 * fouillable, et un element ELEM_STATION_VELO au prix PRIX_VELO_DEFAUT pour chaque station.
 * Retourne l'indice de la nouvelle section, ou -1 en ecrivant la cause dans erreur (nom deja pris, nom
 * trop long, grille vide, lignes inegales, caractere inconnu, allocation).
 */
int mondeAjouterSection(Monde *monde, const char *nom, int interieur,
                        const char *texteSol, const char *texteDecor,
                        char *erreur, size_t tailleErreur);

/*
 * Lit le texte de metadonnees d'une section. Une instruction par ligne ; lignes vides et lignes
 * commencant par '#' ignorees :
 *   fouille <x> <y> pieces <n>                    contenu d'un decor fouillable
 *   fouille <x> <y> objet <IDENTIFIANT> <quantite>
 *   fouille <x> <y> carte                         la carte etudiante y est cachee (objet CARTE, quantite 1)
 *   objet <x> <y> <IDENTIFIANT> <quantite>        objet pose au sol (PIECE_OBJET et CARTE acceptes)
 *   porte <x> <y> <section> <xArrivee> <yArrivee> la tuile doit porter un decor PORTE
 *   station <x> <y> <prix>                        la tuile doit porter un decor STATION_VELO
 * "fouille" doit viser un decor fouillable ; "objet" une tuile franchissable a pied et sans element.
 * Retourne 1 si tout est valide, 0 sinon en ecrivant "ligne N : cause" dans erreur.
 */
int mondeLireMeta(Monde *monde, int indiceSection, const char *texteMeta,
                  char *erreur, size_t tailleErreur);

/* Declare que `voisin` est la section voisine de `section` dans cette direction (sens unique). */
void mondeRelierVoisin(Monde *monde, int section, Direction direction, int voisin);

/* Fixe le point d'apparition du joueur. */
void mondeDefinirDepart(Monde *monde, int section, double x, double y);

/*
 * Donne a une section le nom affiche au joueur (mini-carte, indice sur la carte). Le texte est copie sans
 * deborder ; un texte NULL ou vide remet le nom technique. Ne fait rien si la section n'existe pas.
 */
void mondeDefinirTitre(Monde *monde, int section, const char *titre);

/* Direction opposee : DIR_HAUT <-> DIR_BAS, DIR_GAUCHE <-> DIR_DROITE (une valeur inconnue donne DIR_HAUT). */
Direction directionOpposee(Direction direction);

/*
 * Controle final : un depart defini sur une tuile franchissable a pied, chaque decor PORTE a son element
 * ELEM_PORTE, chaque porte mene a une section existante et a une tuile d'arrivee franchissable a pied,
 * et chaque lien de voisinage est reciproque (si B est a l'est de A, A est a l'ouest de B).
 * Retourne 1 si le monde est coherent, 0 sinon en ecrivant la cause dans erreur.
 */
int mondeVerifier(const Monde *monde, char *erreur, size_t tailleErreur);

/* ---------------------------------------------------------------- fichiers (carte_fichiers.c) */

/*
 * Charge un monde complet depuis un dossier :
 *   <dossier>/monde.txt
 *   <dossier>/sections/<nom>/sol.txt, decor.txt et meta.txt (meta.txt est facultatif)
 * monde.txt, une instruction par ligne ('#' = commentaire) :
 *   section <nom> [interieur] [colonne=<n>] [ligne=<n>] [nord=<nom>] [sud=<nom>] [est=<nom>] [ouest=<nom>]
 *   titre <nom de section> <texte jusqu'a la fin de la ligne>     nom affiche au joueur (facultatif)
 *   depart <section> <x> <y>
 * Les voisins, "titre" et "depart" peuvent citer une section declaree plus bas. Se termine par
 * mondeVerifier.
 * Retourne le monde, ou NULL en ecrivant la cause (avec le nom du fichier) dans erreur.
 */
Monde *mondeCharger(const char *dossier, char *erreur, size_t tailleErreur);

/* ---------------------------------------------------------------- requetes (carte.c) */

/* Indice de la section portant ce nom, -1 si aucune. */
int mondeIndiceSection(const Monde *monde, const char *nom);

/* Adresse de la section, ou NULL si l'indice est hors limites. */
Section *mondeSection(const Monde *monde, int indice);

/* 1 si (x, y) est dans la grille de la section. */
int sectionDansLimites(const Section *section, int x, int y);

/* Sol et decor d'une tuile. Hors limites : SOL_VIDE et DECOR_AUCUN. */
TypeSol sectionSol(const Section *section, int x, int y);
TypeDecor sectionDecor(const Section *section, int x, int y);

/* 1 pour POUBELLE, BANC et BUISSON (3.2.1). */
int decorEstFouillable(TypeDecor decor);

/* 1 pour tous les decors qui bloquent le passage (tous sauf DECOR_AUCUN et DECOR_ENTREE_ECOLE). */
int decorBloque(TypeDecor decor);

/*
 * LA regle de circulation, a un seul endroit (3.2.3, 3.2.2, reponses de Constantin n. 8 et 13).
 * Retourne 1 si la tuile peut etre occupee dans ce mode :
 *   hors limites -> 0 ; decor bloquant -> 0 ;
 *   SOL_VIDE, SOL_EAU -> 0 ;
 *   a velo dans une section `interieur` -> 0, quel que soit le sol (3.2.2 : velo interdit en interieur) ;
 *   SOL_TROTTOIR, SOL_HERBE, SOL_QUAI, SOL_PASSAGE_PIETON -> 1 ;
 *   SOL_ROUTE -> 0 a pied (le pieton ne traverse qu'au passage pieton), 1 a velo (le velo va ou il veut
 *     sur la route et sur le trottoir) ;
 *   SOL_INTERIEUR -> 1 a pied, 0 a velo.
 */
int sectionTuileFranchissable(const Section *section, int x, int y, ModeDeplacement mode);

/* Indice dans section->elements de l'element pose sur cette tuile, -1 si aucun. */
int sectionIndiceElement(const Section *section, int x, int y);

/*
 * Bord de section (3.3 : "transfere vers la section adjacente"). Donne la tuile d'arrivee quand on sort de
 * `section` par le bord `direction` depuis la tuile (x, y). La coordonnee le long du bord est conservee,
 * ramenee dans la grille voisine si celle-ci est plus petite :
 *   DIR_DROITE -> (0, y)                    DIR_GAUCHE -> (largeurVoisine - 1, y)
 *   DIR_BAS    -> (x, 0)                    DIR_HAUT   -> (x, hauteurVoisine - 1)
 * Retourne 1 et remplit arrivee s'il y a une section voisine, 0 sinon.
 */
int mondeTransition(const Monde *monde, int section, int x, int y, Direction direction,
                    PositionTuile *arrivee);

/* Premiere tuile portant DECOR_ENTREE_ECOLE (parcours des sections puis ligne par ligne). 1 si trouvee. */
int mondeTrouverEcole(const Monde *monde, PositionTuile *position);

/* ---------------------------------------------------------------- chemin (carte_chemin.c) */

/*
 * Route la plus courte entre deux tuiles (3.4.3, "Raccourci (plan)"), par parcours en largeur.
 * Deplacements : les 4 tuiles voisines franchissables dans ce mode ; sortir par un bord mene a la section
 * voisine (mondeTransition) si la tuile d'arrivee est franchissable ; a pied seulement, une porte (decor
 * PORTE) voisine mene a sa tuile d'arrivee (xArrivee, yArrivee arrondis a la tuile).
 * depart et arrivee doivent etre franchissables dans ce mode.
 * Retourne le nombre de tuiles du chemin, depart et arrivee compris (1 si depart == arrivee), ou 0 s'il
 * n'existe aucun chemin. Ecrit les tailleMax premieres tuiles dans chemin (chemin peut etre NULL si
 * tailleMax vaut 0).
 */
int mondeChercherChemin(const Monde *monde, PositionTuile depart, PositionTuile arrivee,
                        ModeDeplacement mode, PositionTuile *chemin, int tailleMax);

#endif
