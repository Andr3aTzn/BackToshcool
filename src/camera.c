#include "camera.h"

#include <stddef.h>

/*
 * Position de la vue sur un axe. `joueur` est en tuiles, `tuiles` est la taille de la section sur cet axe ;
 * la zone ou la section se lit commence a `debutZone` pixels de l'ecran et en fait `tailleZone`
 * (toute la largeur de l'ecran en x, la zone libre entre les bandes de l'habillage en y).
 *  - section plus petite que la zone : elle y est centree ;
 *  - sinon le joueur est centre dans la zone, puis la vue est ramenee pour que la section couvre toute la
 *    zone. Une position qui n'est pas un nombre (NaN) donne le minimum, comme borner() : la vue reste
 *    dans la section.
 */
static double cameraAxe(double joueur, int tuiles, double debutZone, double tailleZone) {
    double taille = (double)tuiles * TAILLE_TUILE;
    double minimum = -debutZone;
    double maximum = taille - (debutZone + tailleZone);
    double position;

    if (taille < tailleZone) {
        return minimum - (tailleZone - taille) / 2.0;
    }
    position = joueur * TAILLE_TUILE - (debutZone + tailleZone / 2.0);
    if (!(position > minimum)) {
        return minimum;
    }
    if (position > maximum) {
        return maximum;
    }
    return position;
}

Camera cameraCalculer(double joueurX, double joueurY, int largeurSection, int hauteurSection) {
    Camera camera = { 0.0, 0.0 };

    if (largeurSection <= 0 || hauteurSection <= 0) {
        return camera;
    }
    camera.x = cameraAxe(joueurX, largeurSection, 0.0, LARGEUR_ECRAN);
    camera.y = cameraAxe(joueurY, hauteurSection, MARGE_HAUT_VUE, HAUTEUR_ZONE_LIBRE);
    return camera;
}

void cameraVersEcran(Camera camera, double xTuiles, double yTuiles, double *xEcran, double *yEcran) {
    if (xEcran != NULL) {
        *xEcran = xTuiles * TAILLE_TUILE - camera.x;
    }
    if (yEcran != NULL) {
        *yEcran = yTuiles * TAILLE_TUILE - camera.y;
    }
}
