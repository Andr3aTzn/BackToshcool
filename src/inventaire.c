#include "inventaire.h"

#include <limits.h>
#include <stddef.h>

/* Une case est vide si elle ne porte aucun type ou plus aucun objet. */
static int inventaireCaseEstVide(const Case *c) {
    return c->type == OBJET_AUCUN || c->quantite <= 0;
}

static void inventaireViderCase(Case *c) {
    c->type = OBJET_AUCUN;
    c->quantite = 0;
    c->verrouille = 0;
}

/* Un type qui designe un vrai objet : ni OBJET_AUCUN ni hors de l'enumeration. */
static int inventaireTypeValide(TypeObjet type) {
    return (int)type > OBJET_AUCUN && (int)type < NB_TYPES_OBJET;
}

/* a + b pour a >= 0 et b >= 0, sature a INT_MAX au lieu de deborder. */
static int inventaireSommeSaturee(int a, int b) {
    if (a > INT_MAX - b) {
        return INT_MAX;
    }
    return a + b;
}

/*
 * Une case peut-elle recevoir `type` ? ouvrir = 0 : seulement une pile existante du meme type ;
 * ouvrir = 1 : seulement une case vide, ou s'ouvre une nouvelle pile. Une case verrouillee ne recoit
 * jamais rien (P15 : le champ verrouille est respecte partout).
 */
static int inventaireCaseAccepte(const Case *c, TypeObjet type, int ouvrir) {
    if (c->verrouille) {
        return 0;
    }
    if (ouvrir) {
        return inventaireCaseEstVide(c);
    }
    return !inventaireCaseEstVide(c) && c->type == type;
}

/* Place disponible pour `type` dans une zone, selon la meme regle que inventaireRemplirZone. */
static int inventaireCapaciteZone(const Case *cases, int nb, TypeObjet type, int ouvrir) {
    int i;
    int place = 0;

    for (i = 0; i < nb; i++) {
        if (!inventaireCaseAccepte(&cases[i], type, ouvrir)) {
            continue;
        }
        if (ouvrir) {
            place += LIMITE_PILE;
        } else if (cases[i].quantite < LIMITE_PILE) {
            place += LIMITE_PILE - cases[i].quantite;
        }
    }
    return place;
}

/* Range au plus `reste` objets dans la zone (3.4.2 : piles limitees a LIMITE_PILE). Retourne ce qui reste. */
static int inventaireRemplirZone(Case *cases, int nb, TypeObjet type, int reste, int ouvrir) {
    int i;

    for (i = 0; i < nb && reste > 0; i++) {
        Case *c = &cases[i];
        int ajout;

        if (!inventaireCaseAccepte(c, type, ouvrir)) {
            continue;
        }
        if (ouvrir) {
            c->type = type;
            c->quantite = 0;
        }
        ajout = LIMITE_PILE - c->quantite;
        if (ajout <= 0) {
            continue;
        }
        if (ajout > reste) {
            ajout = reste;
        }
        c->quantite += ajout;
        reste -= ajout;
    }
    return reste;
}

/* Nombre d'objets de `type` dans une zone ; les cases verrouillees comptent seulement si demande. */
static int inventaireCompterZone(const Case *cases, int nb, TypeObjet type, int avecVerrouillees) {
    int i;
    int total = 0;

    for (i = 0; i < nb; i++) {
        if (inventaireCaseEstVide(&cases[i]) || cases[i].type != type) {
            continue;
        }
        if (cases[i].verrouille && !avecVerrouillees) {
            continue;
        }
        total = inventaireSommeSaturee(total, cases[i].quantite);
    }
    return total;
}

/* Retire `nombre` objets d'une case (nombre <= quantite) et la libere quand elle ne contient plus rien. */
static void inventaireOterDeCase(Case *c, int nombre) {
    c->quantite -= nombre;
    if (c->quantite <= 0) {
        inventaireViderCase(c);
    }
}

/* Retire au plus `reste` objets de `type` de la zone, cases verrouillees exclues. Retourne ce qui reste. */
static int inventairePrendreZone(Case *cases, int nb, TypeObjet type, int reste) {
    int i;

    for (i = 0; i < nb && reste > 0; i++) {
        Case *c = &cases[i];
        int retrait;

        if (c->verrouille || inventaireCaseEstVide(c) || c->type != type) {
            continue;
        }
        retrait = (c->quantite < reste) ? c->quantite : reste;
        reste -= retrait;
        inventaireOterDeCase(c, retrait);
    }
    return reste;
}

void inventaireInitialiser(Inventaire *inv) {
    int i;

    if (inv == NULL) {
        return;
    }
    for (i = 0; i < NB_CASES; i++) {
        inventaireViderCase(&inv->cases[i]);
    }
    for (i = 0; i < NB_RAPIDES; i++) {
        inventaireViderCase(&inv->rapide[i]);
    }
    inv->argent = 0;
    inv->aCarteEtudiante = 0;
}

/* Verdict de inventaireAjouter, sans rien modifier. */
static ResultatAjout inventaireVerifierAjout(const Inventaire *inv, TypeObjet type, int quantite) {
    int place;

    if (inv == NULL || !inventaireTypeValide(type) || quantite <= 0) {
        return AJOUT_INVALIDE;
    }
    /* P16 et P15 : les pieces et la carte ne prennent aucune case */
    if (type == PIECE_OBJET || type == CARTE) {
        return AJOUT_OK;
    }
    place = inventaireCapaciteZone(inv->rapide, NB_RAPIDES, type, 0)
          + inventaireCapaciteZone(inv->cases, NB_CASES, type, 0)
          + inventaireCapaciteZone(inv->cases, NB_CASES, type, 1);
    /* 3.4.2 a : seul un objet utilisable ouvre une pile dans la barre rapide */
    if (objetInfo(type)->estUtilisable) {
        place += inventaireCapaciteZone(inv->rapide, NB_RAPIDES, type, 1);
    }
    /* 3.4.2 : inventaire plein, l'objet n'est pas ramasse (tout ou rien) */
    return (quantite <= place) ? AJOUT_OK : AJOUT_INVENTAIRE_PLEIN;
}

ResultatAjout inventaireAjouter(Inventaire *inv, TypeObjet type, int quantite) {
    ResultatAjout verdict = inventaireVerifierAjout(inv, type, quantite);
    int reste = quantite;

    if (verdict != AJOUT_OK) {
        return verdict;
    }
    if (type == PIECE_OBJET) {
        inventaireAjouterArgent(inv, quantite);
        return AJOUT_OK;
    }
    if (type == CARTE) {
        inv->aCarteEtudiante = 1;
        return AJOUT_OK;
    }
    /* d'abord completer les piles existantes, barre rapide puis grille */
    reste = inventaireRemplirZone(inv->rapide, NB_RAPIDES, type, reste, 0);
    reste = inventaireRemplirZone(inv->cases, NB_CASES, type, reste, 0);
    /* puis ouvrir de nouvelles piles : barre rapide d'abord pour un objet utilisable (3.4.2 a) */
    if (objetInfo(type)->estUtilisable) {
        reste = inventaireRemplirZone(inv->rapide, NB_RAPIDES, type, reste, 1);
    }
    inventaireRemplirZone(inv->cases, NB_CASES, type, reste, 1);
    return AJOUT_OK;
}

int inventairePeutAjouter(const Inventaire *inv, TypeObjet type, int quantite) {
    return inventaireVerifierAjout(inv, type, quantite) == AJOUT_OK;
}

int inventaireCompter(const Inventaire *inv, TypeObjet type) {
    if (inv == NULL || !inventaireTypeValide(type)) {
        return 0;
    }
    if (type == CARTE) {
        return inv->aCarteEtudiante ? 1 : 0;
    }
    if (type == PIECE_OBJET) {
        return inv->argent;
    }
    return inventaireSommeSaturee(inventaireCompterZone(inv->rapide, NB_RAPIDES, type, 1),
                                  inventaireCompterZone(inv->cases, NB_CASES, type, 1));
}

int inventaireRetirer(Inventaire *inv, TypeObjet type, int quantite) {
    int disponible;
    int reste;

    /* 3.2.1 : la carte est protegee ; les pieces passent par l'argent */
    if (inv == NULL || !inventaireTypeValide(type) || type == CARTE || type == PIECE_OBJET
        || quantite <= 0) {
        return 0;
    }
    disponible = inventaireSommeSaturee(inventaireCompterZone(inv->rapide, NB_RAPIDES, type, 0),
                                        inventaireCompterZone(inv->cases, NB_CASES, type, 0));
    if (disponible < quantite) {
        return 0;
    }
    reste = inventairePrendreZone(inv->rapide, NB_RAPIDES, type, quantite);
    inventairePrendreZone(inv->cases, NB_CASES, type, reste);
    return 1;
}

Case *inventaireCase(Inventaire *inv, ZoneInventaire zone, int indice) {
    if (inv == NULL || indice < 0) {
        return NULL;
    }
    if (zone == ZONE_CASES && indice < NB_CASES) {
        return &inv->cases[indice];
    }
    if (zone == ZONE_RAPIDE && indice < NB_RAPIDES) {
        return &inv->rapide[indice];
    }
    return NULL;
}

int inventaireJeter(Inventaire *inv, ZoneInventaire zone, int indice) {
    Case *c = inventaireCase(inv, zone, indice);

    /* 3.4.2 et 3.2.1 : on jette pour liberer une case, jamais la carte */
    if (c == NULL || inventaireCaseEstVide(c) || c->verrouille || c->type == CARTE) {
        return 0;
    }
    inventaireViderCase(c);
    return 1;
}

int inventaireVendre(Inventaire *inv, ZoneInventaire zone, int indice) {
    Case *c = inventaireCase(inv, zone, indice);
    const InfoObjet *info;
    int prix;

    if (c == NULL || inventaireCaseEstVide(c) || c->verrouille || c->type == CARTE) {
        return 0;
    }
    info = objetInfo(c->type);
    prix = info->prixRevente;
    /* 3.4.2 : un objet de mission ne se vend pas ; prix 0 = ne se revend pas */
    if (info->estMission || prix <= 0) {
        return 0;
    }
    inventaireOterDeCase(c, 1);
    inventaireAjouterArgent(inv, prix);
    return prix;
}

void inventaireAjouterArgent(Inventaire *inv, int montant) {
    if (inv == NULL) {
        return;
    }
    /* 3.5.5 : l'argent n'est jamais negatif, meme si on l'a force de l'exterieur */
    if (inv->argent < 0) {
        inv->argent = 0;
    }
    if (montant >= 0) {
        inv->argent = inventaireSommeSaturee(inv->argent, montant);
    } else if (montant <= -inv->argent) {
        inv->argent = 0;
    } else {
        inv->argent += montant;
    }
}

int inventairePayer(Inventaire *inv, int prix) {
    if (inv == NULL || prix < 0 || inv->argent < prix) {
        return 0;
    }
    inv->argent -= prix;
    return 1;
}

int inventaireEstVide(const Inventaire *inv) {
    int i;

    if (inv == NULL) {
        return 1;
    }
    for (i = 0; i < NB_CASES; i++) {
        if (!inventaireCaseEstVide(&inv->cases[i])) {
            return 0;
        }
    }
    for (i = 0; i < NB_RAPIDES; i++) {
        if (!inventaireCaseEstVide(&inv->rapide[i])) {
            return 0;
        }
    }
    return 1;
}

/* Premiere case perdable d'une zone, par indice croissant : ni carte, ni mission, ni verrouillee (3.5.5). */
static Case *inventaireCasePerdable(Case *cases, int nb) {
    int i;

    for (i = 0; i < nb; i++) {
        Case *c = &cases[i];

        if (inventaireCaseEstVide(c) || c->verrouille || !inventaireTypeValide(c->type)) {
            continue;
        }
        if (c->type == CARTE || objetInfo(c->type)->estMission) {
            continue;
        }
        return c;
    }
    return NULL;
}

TypeObjet inventairePerdreObjetNonEssentiel(Inventaire *inv) {
    Case *c;
    TypeObjet perdu;

    if (inv == NULL) {
        return OBJET_AUCUN;
    }
    /* la grille d'abord, puis la barre rapide */
    c = inventaireCasePerdable(inv->cases, NB_CASES);
    if (c == NULL) {
        c = inventaireCasePerdable(inv->rapide, NB_RAPIDES);
    }
    if (c == NULL) {
        return OBJET_AUCUN;
    }
    perdu = c->type;
    inventaireOterDeCase(c, 1);
    return perdu;
}
