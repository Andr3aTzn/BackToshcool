#include "dialogue.h"

#include <stdio.h>
#include <string.h>

#include "duel.h"
#include "objets.h"
#include "utilitaires.h"

/* Libelles des choix, dans l'ordre de l'enumeration ChoixDialogue. */
static const char *const LIBELLES_CHOIX[] = {
    "Acheter",
    "Vendre",
    "Demander un indice",
    "Accepter la mission",
    "Rendre l'objet",
    "Livrer le colis",
    "Récupérer ma carte",
    "Défier",
    "Partir"
};

#define NB_LIBELLES_CHOIX ((int)(sizeof LIBELLES_CHOIX / sizeof LIBELLES_CHOIX[0]))

/* Textes affiches (dialogue.h). */
#define TEXTE_INVENTAIRE_PLEIN "Inventaire plein."
#define TEXTE_RUPTURE "Rupture de stock."
#define TEXTE_SERVICE_D_ABORD "Rends-moi d'abord ce service."
#define TEXTE_DUEL_D_ABORD "Bats-moi d'abord en duel."
#define TEXTE_CARTE_RENDUE "Voici ta carte étudiante."
#define TEXTE_RETOUR "Retour"
#define TEXTE_MANQUE_DEBUT "Il te manque "   /* suivi du nombre de pieces manquantes */

/* ---------------------------------------------------------------- outils */

static int dialogueIndiceValide(int indice, const Pnj *pnjs, int nbPnj) {
    return pnjs != NULL && indice >= 0 && indice < nbPnj;
}

/*
 * Nombre de phrases dites avant les choix. La borne garantit la regle du 3.4.3 ("jamais plus de 3
 * phrases d'affilee sans proposer un choix") meme pour un PNJ construit a la main.
 */
static int dialogueNbPhrases(const Pnj *p) {
    return bornerEntier(p->nbPhrases, 0, MAX_PHRASES_SANS_CHOIX);
}

static int dialogueNbArticles(const Pnj *p) {
    return bornerEntier(p->nbArticles, 0, MAX_ARTICLES);
}

/* Copie un texte dans la zone de message du dialogue (tronque proprement s'il le faut). */
static void dialogueEcrireMessage(Dialogue *d, const char *texte) {
    copierTexte(d->message, sizeof d->message, texte);
}

/* Accord du mot dans tous les textes du dialogue : singulier pour 1 seulement. */
static const char *dialogueAccordPieces(long long nombre) {
    return nombre == 1 ? "pièce" : "pièces";
}

/* "Il te manque <n> pieces." (ou "1 piece"), n = prix - argent. */
static void dialogueMessageManque(Dialogue *d, const Inventaire *inv, int prix) {
    long long manque = (long long)prix - (long long)inv->argent;
    char texte[MAX_TEXTE];

    snprintf(texte, sizeof texte, TEXTE_MANQUE_DEBUT "%lld %s.", manque, dialogueAccordPieces(manque));
    dialogueEcrireMessage(d, texte);
}

/* "Merci ! Voici <n> pieces." (ou "1 piece"). */
static void dialogueMessageRecompense(Dialogue *d, int recompense) {
    char texte[MAX_TEXTE];

    snprintf(texte, sizeof texte, "Merci ! Voici %d %s.", recompense, dialogueAccordPieces(recompense));
    dialogueEcrireMessage(d, texte);
}

/* Le dialogue se ferme ; d->pnj est garde : apres "Defier", le jeu en a besoin pour lancer le duel. */
static void dialogueFermer(Dialogue *d) {
    d->etat = DLG_FERME;
    d->nbChoix = 0;
    d->selection = 0;
    d->selectionListe = 0;
    d->message[0] = '\0';
}

/* Selection deplacee d'un cran par ACT_HAUT / ACT_BAS, en boucle sur nb lignes. */
static int dialogueDeplacer(int selection, int nb, const EtatEntrees *e) {
    if (nb <= 0) {
        return 0;
    }
    selection = bornerEntier(selection, 0, nb - 1);
    if (e->appuyee[ACT_HAUT]) {
        selection = (selection + nb - 1) % nb;
    }
    if (e->appuyee[ACT_BAS]) {
        selection = (selection + 1) % nb;
    }
    return selection;
}

/* ---------------------------------------------------------------- calcul des choix */

/*
 * Indice du premier PNJ (ordre du tableau) dont la mission LIVRER est en cours, dont le destinataire est
 * le PNJ `destinataire` et dont l'objet est dans l'inventaire ; -1 si aucun.
 */
static int dialogueLivraison(const Pnj *pnjs, int nbPnj, int destinataire, const Inventaire *inv) {
    const char *identifiant = pnjs[destinataire].identifiant;
    int i;

    for (i = 0; i < nbPnj; i++) {
        const Pnj *q = &pnjs[i];

        if (q->typeMission == MISSION_LIVRER && q->etatMission == MISSION_EN_COURS
            && textesEgaux(q->destinataire, identifiant) && inventaireCompter(inv, q->objetMission) > 0) {
            return i;
        }
    }
    return -1;
}

static void dialogueAjouterChoix(Dialogue *d, ChoixDialogue choix) {
    if (d->nbChoix < MAX_CHOIX) {
        d->choix[d->nbChoix] = choix;
        d->nbChoix++;
    }
}

/* Remplit d->choix selon l'etat du PNJ d->pnj (valide) et de l'inventaire ; "Partir" en dernier. */
static void dialogueCalculerChoix(Dialogue *d, const Pnj *pnjs, int nbPnj, const Inventaire *inv) {
    const Pnj *p = &pnjs[d->pnj];

    d->nbChoix = 0;
    if (p->type == PNJ_COMMERCANT && dialogueNbArticles(p) > 0) {
        dialogueAjouterChoix(d, CHOIX_ACHETER);
    }
    if (p->type == PNJ_COMMERCANT) {
        dialogueAjouterChoix(d, CHOIX_VENDRE);   /* P17 */
    }
    if (p->aIndice && !p->indiceDonne) {
        dialogueAjouterChoix(d, CHOIX_INDICE);
    }
    if (p->typeMission != MISSION_AUCUNE && p->etatMission == MISSION_NON_COMMENCEE) {
        dialogueAjouterChoix(d, CHOIX_MISSION);
    }
    if (p->typeMission == MISSION_RETROUVER && p->etatMission == MISSION_EN_COURS
        && inventaireCompter(inv, p->objetMission) > 0) {
        dialogueAjouterChoix(d, CHOIX_RENDRE);
    }
    if (dialogueLivraison(pnjs, nbPnj, d->pnj, inv) >= 0) {
        dialogueAjouterChoix(d, CHOIX_LIVRER);
    }
    if (p->detientCarte) {
        dialogueAjouterChoix(d, CHOIX_CARTE);
    }
    /* 3.5.2 : pas de defi contre un PNJ neutre ; reponse de Constantin n. 12 : ni contre un PNJ qui n'a plus
     * rien a miser (pnjPeutMiser exige aussi peutDueller) ; 3.5.5 : mise d'argent seulement si le joueur la
     * possede */
    if (pnjPeutMiser(p) && !pnjEstNeutre(p) && duelMisePossible(p->enjeu, inv->argent)) {
        dialogueAjouterChoix(d, CHOIX_DEFIER);
    }
    dialogueAjouterChoix(d, CHOIX_PARTIR);
}

/*
 * Choix recalcules, selection 0 : DLG_CHOIX, ou fermeture s'il ne reste que "Partir" (PNJ qui n'a plus
 * rien a proposer). Retourne l'evenement du tour.
 */
static EvenementDialogue dialogueRevenirAuxChoix(Dialogue *d, const Pnj *pnjs, int nbPnj,
                                                 const Inventaire *inv) {
    dialogueCalculerChoix(d, pnjs, nbPnj, inv);
    if (d->nbChoix <= 1) {
        dialogueFermer(d);
        return DLG_TERMINE;
    }
    d->etat = DLG_CHOIX;
    d->selection = 0;
    d->message[0] = '\0';
    return DLG_RIEN;
}

/* ---------------------------------------------------------------- application des choix */

/* Paie prix pieces ; en cas d'echec, ecrit le message d'argent manquant. Retourne 1 si paye. */
static int dialoguePayer(Dialogue *d, Inventaire *inv, int prix) {
    if (inventairePayer(inv, prix)) {
        return 1;
    }
    dialogueMessageManque(d, inv, prix);
    return 0;
}

/* 3.2.1 : l'indice s'obtient contre de l'argent, une petite mission ou une victoire en duel. */
static void dialogueDemanderIndice(Dialogue *d, Pnj *p, Inventaire *inv, Journal *journal) {
    int obtenu = 0;

    switch (p->conditionIndice) {
    case CONDITION_AUCUNE:
        obtenu = 1;
        break;
    case CONDITION_PAYER:
        obtenu = dialoguePayer(d, inv, p->prixIndice);
        break;
    case CONDITION_MISSION:
        obtenu = p->etatMission == MISSION_TERMINEE;
        if (!obtenu) {
            dialogueEcrireMessage(d, TEXTE_SERVICE_D_ABORD);
        }
        break;
    case CONDITION_DUEL:
        obtenu = p->aEteVaincu;
        if (!obtenu) {
            dialogueEcrireMessage(d, TEXTE_DUEL_D_ABORD);
        }
        break;
    default:
        break;   /* condition inconnue (donnee abimee) : rien n'est donne */
    }
    if (obtenu) {
        journalAjouterIndice(journal, p->texteIndice);
        p->indiceDonne = 1;
        dialogueEcrireMessage(d, p->texteIndice);
    }
}

/* 3.2.2 : une mission acceptee est suivie dans le journal ; LIVRER remet d'abord le colis au joueur. */
static void dialogueAccepterMission(Dialogue *d, int indicePnj, Pnj *p, Inventaire *inv, Journal *journal) {
    if (p->typeMission == MISSION_LIVRER) {
        if (!inventairePeutAjouter(inv, p->objetMission, 1)) {
            dialogueEcrireMessage(d, TEXTE_INVENTAIRE_PLEIN);
            return;
        }
        inventaireAjouter(inv, p->objetMission, 1);
    } else if (p->typeMission != MISSION_RETROUVER) {
        return;   /* pas de mission : le choix n'aurait pas du etre propose */
    }
    p->etatMission = MISSION_EN_COURS;
    journalAjouterMission(journal, indicePnj, p->texteMission);
    dialogueEcrireMessage(d, p->texteMission);
}

/* Fin d'une mission : l'objet est rendu, le donneur paie, la mission est terminee (PNJ et journal). */
static void dialogueTerminerMission(Dialogue *d, int indiceDonneur, Pnj *donneur, Inventaire *inv,
                                    Journal *journal) {
    if (!inventaireRetirer(inv, donneur->objetMission, 1)) {
        return;   /* l'objet n'est plus la : rien ne change */
    }
    inventaireAjouterArgent(inv, donneur->recompense);
    donneur->etatMission = MISSION_TERMINEE;
    journalTerminerMission(journal, indiceDonneur);
    dialogueMessageRecompense(d, donneur->recompense);
}

/* 3.2.1, cas 2 : la carte confiee a un PNJ se recupere en payant ou en gagnant un duel. */
static void dialogueRecupererCarte(Dialogue *d, Pnj *p, Inventaire *inv) {
    int obtenue = 0;

    if (p->conditionCarte == CONDITION_PAYER) {
        obtenue = dialoguePayer(d, inv, p->prixCarte);
    } else if (p->conditionCarte == CONDITION_DUEL) {
        obtenue = p->aEteVaincu;
        if (!obtenue) {
            dialogueEcrireMessage(d, TEXTE_DUEL_D_ABORD);
        }
    }
    if (obtenue) {
        inventaireAjouter(inv, CARTE, 1);
        p->detientCarte = 0;
        dialogueEcrireMessage(d, TEXTE_CARTE_RENDUE);
    }
}

/* Applique le choix en surbrillance. d->pnj et d->selection sont valides. */
static EvenementDialogue dialogueAppliquerChoix(Dialogue *d, Pnj *pnjs, int nbPnj, Inventaire *inv,
                                                Journal *journal) {
    Pnj *p = &pnjs[d->pnj];
    int donneur;

    d->message[0] = '\0';
    switch (d->choix[d->selection]) {
    case CHOIX_ACHETER:
    case CHOIX_VENDRE:
        d->etat = d->choix[d->selection] == CHOIX_ACHETER ? DLG_ACHAT : DLG_VENTE;
        d->selectionListe = 0;
        return DLG_RIEN;
    case CHOIX_INDICE:
        dialogueDemanderIndice(d, p, inv, journal);
        break;
    case CHOIX_MISSION:
        dialogueAccepterMission(d, d->pnj, p, inv, journal);
        break;
    case CHOIX_RENDRE:
        dialogueTerminerMission(d, d->pnj, p, inv, journal);
        break;
    case CHOIX_LIVRER:
        donneur = dialogueLivraison(pnjs, nbPnj, d->pnj, inv);
        if (donneur >= 0) {
            dialogueTerminerMission(d, donneur, &pnjs[donneur], inv, journal);
        }
        break;
    case CHOIX_CARTE:
        dialogueRecupererCarte(d, p, inv);
        break;
    case CHOIX_DEFIER:
        dialogueFermer(d);
        return DLG_DUEL;
    default:   /* CHOIX_PARTIR */
        dialogueFermer(d);
        return DLG_TERMINE;
    }
    d->etat = DLG_MESSAGE;
    return DLG_RIEN;
}

/* ---------------------------------------------------------------- listes d'achat et de vente */

/* Vendable : non vide, non verrouillee, pas un objet de mission (3.4.2), prix de revente > 0. */
static int dialogueCaseVendable(const Case *c) {
    const InfoObjet *info = objetInfo(c->type);

    return c->type != OBJET_AUCUN && c->quantite > 0 && !c->verrouille && !info->estMission
           && info->prixRevente > 0;
}

/*
 * Case vendue par la ligne `ligne` de la liste de vente (barre rapide puis grille, indices croissants) :
 * ecrit sa zone et son indice et retourne la case, ou NULL si la ligne n'est pas une case.
 */
static const Case *dialogueCaseDeLigne(const Inventaire *inv, int ligne, ZoneInventaire *zone,
                                       int *indice) {
    int compte = 0;
    int i;

    for (i = 0; i < NB_RAPIDES + NB_CASES; i++) {
        const Case *c = i < NB_RAPIDES ? &inv->rapide[i] : &inv->cases[i - NB_RAPIDES];

        if (dialogueCaseVendable(c)) {
            if (compte == ligne) {
                *zone = i < NB_RAPIDES ? ZONE_RAPIDE : ZONE_CASES;
                *indice = i < NB_RAPIDES ? i : i - NB_RAPIDES;
                return c;
            }
            compte++;
        }
    }
    return NULL;
}

static int dialogueNbCasesVendables(const Inventaire *inv) {
    int nb = 0;
    int i;

    for (i = 0; i < NB_RAPIDES; i++) {
        nb += dialogueCaseVendable(&inv->rapide[i]);
    }
    for (i = 0; i < NB_CASES; i++) {
        nb += dialogueCaseVendable(&inv->cases[i]);
    }
    return nb;
}

/* Nombre de lignes de la liste en cours, "Retour" compris ; d->pnj est valide. */
static int dialogueLignes(const Dialogue *d, const Pnj *pnjs, const Inventaire *inv) {
    if (d->etat == DLG_ACHAT) {
        return dialogueNbArticles(&pnjs[d->pnj]) + 1;
    }
    if (d->etat == DLG_VENTE) {
        return dialogueNbCasesVendables(inv) + 1;
    }
    return 0;
}

/* 3.4.3 : pas d'achat sans assez d'argent ni avec un inventaire plein ; dans cet ordre (dialogue.h). */
static void dialogueAcheter(Dialogue *d, Article *a, Inventaire *inv) {
    char texte[MAX_TEXTE];

    if (a->stock <= 0) {
        dialogueEcrireMessage(d, TEXTE_RUPTURE);
        return;
    }
    if (!inventairePeutAjouter(inv, a->objet, 1)) {
        dialogueEcrireMessage(d, TEXTE_INVENTAIRE_PLEIN);
        return;
    }
    if (!dialoguePayer(d, inv, a->prix)) {
        return;
    }
    inventaireAjouter(inv, a->objet, 1);
    a->stock--;
    snprintf(texte, sizeof texte, "Acheté : %s.", objetNom(a->objet));
    dialogueEcrireMessage(d, texte);
}

/* 3.2.2 : la revente d'un objet trouve rapporte son prix. */
static void dialogueVendre(Dialogue *d, Inventaire *inv) {
    char texte[MAX_TEXTE];
    ZoneInventaire zone;
    int indice;
    int avant = dialogueNbCasesVendables(inv) + 1;
    int apres;
    int prix;
    const Case *c = dialogueCaseDeLigne(inv, d->selectionListe, &zone, &indice);
    TypeObjet type;

    if (c == NULL) {
        return;
    }
    type = c->type;   /* lu avant la vente : la case peut se vider */
    prix = inventaireVendre(inv, zone, indice);
    if (prix <= 0) {
        return;
    }
    snprintf(texte, sizeof texte, "Vendu : %s (+%d %s).", objetNom(type), prix, dialogueAccordPieces(prix));
    dialogueEcrireMessage(d, texte);
    apres = dialogueNbCasesVendables(inv) + 1;
    /* la pile vendue a disparu : la surbrillance ne doit pas glisser sur "Retour" (derniere case vendable) */
    if (apres < avant && d->selectionListe > apres - 2) {
        d->selectionListe = bornerEntier(apres - 2, 0, apres - 1);
    }
}

/* DLG_ACHAT et DLG_VENTE : meme navigation, "Retour" en derniere ligne. */
static EvenementDialogue dialogueMajListe(Dialogue *d, Pnj *pnjs, int nbPnj, Inventaire *inv,
                                          const EtatEntrees *e) {
    int nb = dialogueLignes(d, pnjs, inv);
    Pnj *p = &pnjs[d->pnj];

    d->selectionListe = dialogueDeplacer(d->selectionListe, nb, e);
    if (e->appuyee[ACT_ANNULER]
        || (e->appuyee[ACT_INTERAGIR] && d->selectionListe == nb - 1)) {
        return dialogueRevenirAuxChoix(d, pnjs, nbPnj, inv);
    }
    if (!e->appuyee[ACT_INTERAGIR]) {
        return DLG_RIEN;
    }
    d->message[0] = '\0';
    if (d->etat == DLG_ACHAT) {
        dialogueAcheter(d, &p->articles[d->selectionListe], inv);
    } else {
        dialogueVendre(d, inv);
    }
    return DLG_RIEN;
}

/* ---------------------------------------------------------------- etats du dialogue */

static EvenementDialogue dialogueMajPhrases(Dialogue *d, const Pnj *pnjs, int nbPnj, const Inventaire *inv,
                                            const EtatEntrees *e) {
    int nbPhrases;

    if (e->appuyee[ACT_ANNULER]) {
        dialogueFermer(d);
        return DLG_TERMINE;
    }
    if (!e->appuyee[ACT_INTERAGIR]) {
        return DLG_RIEN;
    }
    /*
     * On n'avance que d'une phrase valide vers la suivante : un numero abime (negatif, ou au-dela de la
     * derniere phrase) passe aux choix sans incrementer, donc ni debordement d'entier ni discours de plus
     * de MAX_PHRASES_SANS_CHOIX phrases (3.4.3).
     */
    nbPhrases = dialogueNbPhrases(&pnjs[d->pnj]);
    if (d->phrase >= 0 && d->phrase < nbPhrases - 1) {
        d->phrase++;
        return DLG_RIEN;
    }
    /* apres la derniere phrase, un choix est propose ; sans autre choix que "Partir" : dialogue seul */
    return dialogueRevenirAuxChoix(d, pnjs, nbPnj, inv);
}

/* Navigation d'abord, puis Annuler (ferme), puis Interagir (applique le choix en surbrillance). */
static EvenementDialogue dialogueMajChoix(Dialogue *d, Pnj *pnjs, int nbPnj, Inventaire *inv,
                                          Journal *journal, const EtatEntrees *e) {
    if (d->nbChoix < 1 || d->nbChoix > MAX_CHOIX) {
        return dialogueRevenirAuxChoix(d, pnjs, nbPnj, inv);   /* liste abimee : on la recalcule */
    }
    d->selection = dialogueDeplacer(d->selection, d->nbChoix, e);
    if (e->appuyee[ACT_ANNULER]) {
        dialogueFermer(d);
        return DLG_TERMINE;
    }
    if (e->appuyee[ACT_INTERAGIR]) {
        return dialogueAppliquerChoix(d, pnjs, nbPnj, inv, journal);
    }
    return DLG_RIEN;
}

/* ---------------------------------------------------------------- fonctions publiques */

void dialogueInitialiser(Dialogue *d) {
    if (d == NULL) {
        return;
    }
    memset(d, 0, sizeof *d);
    d->etat = DLG_FERME;
}

int dialogueMessageEstRefus(const Dialogue *d) {
    if (d == NULL) {
        return 0;
    }
    return strncmp(d->message, TEXTE_MANQUE_DEBUT, strlen(TEXTE_MANQUE_DEBUT)) == 0
           || textesEgaux(d->message, TEXTE_RUPTURE) || textesEgaux(d->message, TEXTE_INVENTAIRE_PLEIN);
}

void dialogueOuvrir(Dialogue *d, int indicePnj, const Pnj *pnjs, int nbPnj, const Inventaire *inv) {
    if (d == NULL) {
        return;
    }
    dialogueInitialiser(d);
    if (!dialogueIndiceValide(indicePnj, pnjs, nbPnj) || inv == NULL) {
        return;
    }
    d->pnj = indicePnj;
    if (dialogueNbPhrases(&pnjs[indicePnj]) > 0) {
        d->etat = DLG_PHRASES;
        d->phrase = 0;
        return;
    }
    if (dialogueRevenirAuxChoix(d, pnjs, nbPnj, inv) == DLG_TERMINE) {
        dialogueInitialiser(d);   /* ce PNJ n'a rien a dire : le dialogue ne s'ouvre pas */
    }
}

EvenementDialogue dialogueMettreAJour(Dialogue *d, Pnj *pnjs, int nbPnj, Inventaire *inv,
                                      Journal *journal, const EtatEntrees *e) {
    if (d == NULL || inv == NULL || journal == NULL || e == NULL || d->etat == DLG_FERME) {
        return DLG_RIEN;
    }
    if (!dialogueIndiceValide(d->pnj, pnjs, nbPnj)) {
        dialogueFermer(d);   /* le PNJ n'existe plus : on ne lit rien hors du tableau */
        return DLG_TERMINE;
    }
    switch (d->etat) {
    case DLG_PHRASES:
        return dialogueMajPhrases(d, pnjs, nbPnj, inv, e);
    case DLG_CHOIX:
        return dialogueMajChoix(d, pnjs, nbPnj, inv, journal, e);
    case DLG_ACHAT:
    case DLG_VENTE:
        return dialogueMajListe(d, pnjs, nbPnj, inv, e);
    case DLG_MESSAGE:
        if (e->appuyee[ACT_INTERAGIR] || e->appuyee[ACT_ANNULER]) {
            return dialogueRevenirAuxChoix(d, pnjs, nbPnj, inv);
        }
        return DLG_RIEN;
    default:
        dialogueFermer(d);   /* etat inconnu */
        return DLG_TERMINE;
    }
}

const char *dialogueTexteChoix(ChoixDialogue choix) {
    if ((int)choix < 0 || (int)choix >= NB_LIBELLES_CHOIX) {
        return "";
    }
    return LIBELLES_CHOIX[choix];
}

int dialogueNbLignes(const Dialogue *d, const Pnj *pnjs, int nbPnj, const Inventaire *inv) {
    if (d == NULL || inv == NULL || !dialogueIndiceValide(d->pnj, pnjs, nbPnj)) {
        return 0;
    }
    return dialogueLignes(d, pnjs, inv);
}

void dialogueTexteLigne(const Dialogue *d, const Pnj *pnjs, int nbPnj, const Inventaire *inv,
                        int ligne, char *tampon, size_t taille) {
    char texte[MAX_TEXTE] = "";
    int nb = dialogueNbLignes(d, pnjs, nbPnj, inv);
    ZoneInventaire zone;
    int indice;
    const Case *c;
    const Article *a;

    if (ligne >= 0 && ligne == nb - 1) {
        copierTexte(texte, sizeof texte, TEXTE_RETOUR);
    } else if (ligne >= 0 && ligne < nb - 1 && d->etat == DLG_ACHAT) {
        a = &pnjs[d->pnj].articles[ligne];
        snprintf(texte, sizeof texte, "%s - %d %s (reste %d)", objetNom(a->objet), a->prix,
                 dialogueAccordPieces(a->prix), a->stock);
    } else if (ligne >= 0 && ligne < nb - 1) {
        c = dialogueCaseDeLigne(inv, ligne, &zone, &indice);
        if (c != NULL) {
            snprintf(texte, sizeof texte, "%s x%d - %d %s", objetNom(c->type), c->quantite,
                     objetInfo(c->type)->prixRevente, dialogueAccordPieces(objetInfo(c->type)->prixRevente));
        }
    }
    copierTexte(tampon, taille, texte);
}
