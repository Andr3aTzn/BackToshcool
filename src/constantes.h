#ifndef CONSTANTES_H
#define CONSTANTES_H

/*
 * Valeurs fixes du projet. Elles ne dependent d'aucun reglage de jeu.
 * Les valeurs "proposees" par le document de conception sont dans reglages.h.
 */

#define LARGEUR_ECRAN 1280          /* 3.6.6 : textes lisibles a 1280 x 720 */
#define HAUTEUR_ECRAN 720
#define FPS 60                      /* glossaire : ex. 60 FPS */
#define PAS_DE_TEMPS (1.0 / FPS)    /* duree d'un tour de boucle de jeu, en secondes */

#define PI 3.14159265358979323846

#define MAX_NOM 32                  /* taille des noms (section, PNJ, objet), '\0' compris */
#define MAX_TEXTE 200               /* taille des phrases affichees, '\0' compris */

#endif
