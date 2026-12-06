#ifndef DIALOGUE_H
#define DIALOGUE_H

#include <stddef.h>

#include "entrees.h"
#include "inventaire.h"
#include "pnj.h"
#include "quete.h"

/*
 * Module dialogue (3.4.3, 3.2.1, 3.2.2) : la conversation avec un PNJ, sous forme de machine a etats
 * appelee une fois par tour. Elle applique elle-meme les achats, ventes, indices, missions et la remise de
 * la carte ; elle ne lance pas le duel : elle le DEMANDE au jeu (evenement DLG_DUEL).
 * Le compte a rebours continue pendant un dialogue : ce module ne le connait pas.
 */

#define MAX_CHOIX 9

typedef enum { DLG_FERME, DLG_PHRASES, DLG_CHOIX, DLG_ACHAT, DLG_VENTE, DLG_MESSAGE } EtatDialogue;

/* Les choix, dans l'ordre ou ils sont proposes. "Partir" est toujours le dernier. */
typedef enum {
    CHOIX_ACHETER,      /* "Acheter"              commercant ayant au moins un article */
    CHOIX_VENDRE,       /* "Vendre"               commercant (P17) */
    CHOIX_INDICE,       /* "Demander un indice"   PNJ avec un indice pas encore donne */
    CHOIX_MISSION,      /* "Accepter la mission"  PNJ dont la mission n'est pas commencee */
    CHOIX_RENDRE,       /* "Rendre l'objet"       mission RETROUVER en cours et objet en inventaire */
    CHOIX_LIVRER,       /* "Livrer le colis"      ce PNJ est le destinataire d'une mission LIVRER en cours
                                                  et l'objet est en inventaire */
    CHOIX_CARTE,        /* "Récupérer ma carte"   PNJ qui detient la carte etudiante */
    CHOIX_DEFIER,       /* "Défier"               PNJ qui peut dueller, non neutre, qui a encore de quoi miser
                                                  (pnjPeutMiser) et dont le joueur peut suivre la mise
                                                  (duelMisePossible, 3.5.5) */
    CHOIX_PARTIR        /* "Partir" */
} ChoixDialogue;

typedef enum {
    DLG_RIEN,       /* le dialogue continue */
    DLG_TERMINE,    /* le dialogue vient de se fermer */
    DLG_DUEL        /* le joueur a choisi "Défier" : le dialogue est ferme, le jeu doit lancer le duel
                       contre le PNJ d'indice dialogue.pnj */
} EvenementDialogue;

typedef struct {
    EtatDialogue etat;
    int pnj;                        /* indice du PNJ a qui l'on parle */
    int phrase;                     /* DLG_PHRASES : numero de la phrase affichee */
    ChoixDialogue choix[MAX_CHOIX]; /* DLG_CHOIX : choix proposes */
    int nbChoix;
    int selection;                  /* DLG_CHOIX : choix en surbrillance */
    int selectionListe;             /* DLG_ACHAT / DLG_VENTE : ligne en surbrillance */
    char message[MAX_TEXTE];        /* DLG_MESSAGE : texte affiche ; DLG_ACHAT / DLG_VENTE : derniere
                                       reponse ("Inventaire plein."), vide s'il n'y en a pas */
} Dialogue;

/* Dialogue ferme, tout a zero. */
void dialogueInitialiser(Dialogue *d);

/*
 * 1 si `message` est un refus du PNJ : argent manquant ("Il te manque ..."), "Rupture de stock." ou
 * "Inventaire plein." ; 0 sinon (message vide, recompense, indice, achat reussi...). Sert au son de refus.
 */
int dialogueMessageEstRefus(const Dialogue *d);

/*
 * Ouvre le dialogue avec le PNJ d'indice indicePnj.
 *  - S'il a des phrases : etat DLG_PHRASES sur la premiere.
 *  - Sinon : calcule ses choix ; s'il y en a d'autres que "Partir", etat DLG_CHOIX (selection 0) ; sinon
 *    le dialogue reste DLG_FERME (ce PNJ n'a rien a dire).
 * Indice hors limites : reste DLG_FERME.
 */
void dialogueOuvrir(Dialogue *d, int indicePnj, const Pnj *pnjs, int nbPnj, const Inventaire *inv);

/*
 * Un tour de boucle. Retourne DLG_TERMINE le tour ou le dialogue se ferme, DLG_DUEL si un duel est
 * demande, DLG_RIEN sinon (y compris quand le dialogue est deja ferme).
 *
 * DLG_PHRASES : ACT_INTERAGIR appuyee -> phrase suivante ; apres la derniere : calcul des choix ; s'il n'y
 *   a que "Partir" le dialogue se ferme (PNJ passant : "dialogue seul"), sinon DLG_CHOIX, selection 0.
 *   ACT_ANNULER appuyee -> ferme.
 * DLG_CHOIX : ACT_HAUT / ACT_BAS appuyee -> la selection monte / descend, en boucle.
 *   ACT_ANNULER appuyee -> ferme. ACT_INTERAGIR appuyee -> applique le choix :
 *   CHOIX_ACHETER -> DLG_ACHAT (selectionListe 0, message vide).
 *   CHOIX_VENDRE  -> DLG_VENTE (selectionListe 0, message vide).
 *   CHOIX_INDICE  -> selon conditionIndice : AUCUNE : donne ; PAYER : donne si inventairePayer(prixIndice)
 *     reussit, sinon message d'argent manquant ; MISSION : donne si la mission de ce PNJ est terminee,
 *     sinon "Rends-moi d'abord ce service." ; DUEL : donne si aEteVaincu, sinon "Bats-moi d'abord en
 *     duel.". Donner = journalAjouterIndice(texteIndice), indiceDonne = 1, message = texteIndice.
 *     Puis DLG_MESSAGE.
 *   CHOIX_MISSION -> LIVRER : si inventairePeutAjouter(objetMission, 1), ajoute l'objet, etatMission =
 *     MISSION_EN_COURS, journalAjouterMission(texteMission), message = texteMission ; sinon message
 *     "Inventaire plein." et rien ne change. RETROUVER : etatMission = MISSION_EN_COURS, journal, message
 *     = texteMission. Puis DLG_MESSAGE.
 *   CHOIX_RENDRE  -> retire 1 objetMission, ajoute la recompense a l'argent, etatMission =
 *     MISSION_TERMINEE, journalTerminerMission, message de recompense. Puis DLG_MESSAGE.
 *   CHOIX_LIVRER  -> pour la premiere mission LIVRER en cours dont ce PNJ est le destinataire et dont
 *     l'objet est en inventaire : retire 1 objet, ajoute la recompense du donneur a l'argent, marque la
 *     mission du donneur terminee (PNJ et journal), message de recompense. Puis DLG_MESSAGE.
 *   CHOIX_CARTE   -> conditionCarte PAYER : si inventairePayer(prixCarte) reussit, inventaireAjouter(CARTE),
 *     detientCarte = 0, message "Voici ta carte étudiante." ; sinon message d'argent manquant.
 *     conditionCarte DUEL : meme remise si aEteVaincu, sinon "Bats-moi d'abord en duel.". Puis DLG_MESSAGE.
 *   CHOIX_DEFIER  -> le dialogue se ferme et la fonction retourne DLG_DUEL.
 *   CHOIX_PARTIR  -> ferme.
 * DLG_MESSAGE : ACT_INTERAGIR ou ACT_ANNULER appuyee -> recalcule les choix ; DLG_CHOIX (selection 0), ou
 *   fermeture s'il ne reste que "Partir".
 * DLG_ACHAT : une ligne par article, puis une ligne "Retour". ACT_HAUT / ACT_BAS : en boucle.
 *   ACT_ANNULER, ou ACT_INTERAGIR sur "Retour" -> DLG_CHOIX (choix recalcules, selection 0).
 *   ACT_INTERAGIR sur un article, dans cet ordre : stock a 0 -> message "Rupture de stock." ;
 *   !inventairePeutAjouter -> "Inventaire plein." ; !inventairePayer(prix) -> message d'argent manquant ;
 *   sinon ajoute l'objet, stock - 1, message "Acheté : <nom de l'objet>." (3.4.3 : pas d'achat sans
 *   argent ni si l'inventaire est plein). On reste dans DLG_ACHAT.
 * DLG_VENTE : une ligne par case vendable (barre rapide puis grille, indices croissants ; vendable = non
 *   vide, non verrouillee, pas un objet de mission, prix de revente > 0), puis "Retour". Meme navigation.
 *   ACT_INTERAGIR sur une case : inventaireVendre ; message "Vendu : <nom> (+<prix> pièces)." ; si la
 *   liste raccourcit, selectionListe est ramenee sur la derniere ligne valide. On reste dans DLG_VENTE.
 *
 * Message d'argent manquant : "Il te manque <n> pièces." (ou "Il te manque 1 pièce.") : c'est le PNJ qui parle, il tutoie.
 * Message de recompense : "Merci ! Voici <n> pièces." (ou "Merci ! Voici 1 pièce.").
 * Dans tous les textes du dialogue (messages et lignes de liste), le mot s'accorde : "1 pièce".
 */
EvenementDialogue dialogueMettreAJour(Dialogue *d, Pnj *pnjs, int nbPnj, Inventaire *inv,
                                      Journal *journal, const EtatEntrees *e);

/* Libelle d'un choix, tel qu'ecrit dans l'enumeration ChoixDialogue ("" hors limites). */
const char *dialogueTexteChoix(ChoixDialogue choix);

/* DLG_ACHAT ou DLG_VENTE : nombre de lignes de la liste, "Retour" compris. 0 dans les autres etats. */
int dialogueNbLignes(const Dialogue *d, const Pnj *pnjs, int nbPnj, const Inventaire *inv);

/*
 * DLG_ACHAT ou DLG_VENTE : texte de la ligne numero `ligne`.
 *   achat : "<nom> - <prix> pièces (reste <stock>)"       vente : "<nom> x<quantite> - <prix> pièces"
 *   derniere ligne : "Retour". Ligne hors limites ou autre etat : tampon vide.
 */
void dialogueTexteLigne(const Dialogue *d, const Pnj *pnjs, int nbPnj, const Inventaire *inv,
                        int ligne, char *tampon, size_t taille);

#endif
