#ifndef OBJETS_H
#define OBJETS_H

/*
 * Catalogue des objets du jeu (3.4.2, 3.4.3, annexe 5.1).
 * Le type TypeObjet est celui que l'annexe 5.1 utilise dans la structure Case.
 */

typedef enum {
    OBJET_AUCUN = 0,    /* case vide */
    PIECE_OBJET,        /* annexe 5.1 : pieces ramassables, elles s'ajoutent a l'argent (P16) */
    TICKET,             /* annexe 5.1 : sans usage tant que le tram n'est pas tranche (P4) */
    INDICE,             /* annexe 5.1 : "Indice sur la carte", revele la section de la carte (3.4.3) */
    CARTE,              /* annexe 5.1 : la carte etudiante */
    PLAN,               /* "Raccourci (plan)" : affiche la route la plus courte (3.4.3) */
    BOISSON,            /* boisson energisante : +10 % de vitesse pendant 30 s (3.4.3) */
    COLIS,              /* objet de mission : colis a livrer (3.2.2) */
    OBJET_PERDU,        /* objet de mission : objet a retrouver (3.2.2) */
    BABIOLE,            /* objet trouve, revendable (3.2.2) */
    NB_TYPES_OBJET
} TypeObjet;

typedef struct {
    const char *identifiant;  /* nom utilise dans les fichiers de donnees, ex. "TICKET" */
    const char *nom;          /* nom affiche a l'ecran, ex. "Ticket" */
    int prixRevente;          /* gain a la revente ; 0 = ne se revend pas (valeurs provisoires, P21) */
    int estMission;           /* 1 = objet de mission : ne peut pas etre vendu (3.4.2) */
    int estUtilisable;        /* 1 = objet utilisable : range d'abord dans la barre d'acces rapide (3.4.2 a) */
} InfoObjet;

/*
 * Retourne la fiche d'un type d'objet. Jamais NULL : un type hors limites donne la fiche de OBJET_AUCUN.
 */
const InfoObjet *objetInfo(TypeObjet type);

/* Raccourci : nom affiche d'un type d'objet. */
const char *objetNom(TypeObjet type);

/*
 * Retrouve un type d'objet a partir de son identifiant de fichier de donnees ("TICKET", "BOISSON"...).
 * Retourne OBJET_AUCUN si l'identifiant est inconnu ou NULL.
 */
TypeObjet objetDepuisIdentifiant(const char *identifiant);

#endif
