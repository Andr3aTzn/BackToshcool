# Guide du code de BackToSchool

Ce guide sert à comprendre tout le programme et à le défendre à l'oral. Il se lit en deux temps : la
**vue d'ensemble** (partie 1, une dizaine de minutes) suffit pour expliquer le programme ; les parties
suivantes approfondissent chaque module, les données, les tests, et préparent les questions du jury.

Les références « 3.4.2 », « annexe 5.1 »… renvoient aux sections du document de conception
(`specification/document-conception.txt`). Les références « P12 », « P27 »… renvoient aux points
qui n'étaient pas tranchés par le document et au choix fait en attendant
(`specification/points-en-attente.md`). Les parties de ce guide, elles, sont toujours précédées du mot
« partie » (par exemple « partie 3.1 », la partie de `main.c`).

## Table des matières

1. [Vue d'ensemble](#1-vue-densemble)
   1. [Ce que fait le jeu](#11-ce-que-fait-le-jeu)
   2. [Les fichiers du projet](#12-les-fichiers-du-projet)
   3. [La boucle de jeu](#13-la-boucle-de-jeu)
   4. [Un tour de jeu, étape par étape](#14-un-tour-de-jeu-étape-par-étape)
   5. [Logique, affichage, son : qui fait quoi](#15-logique-affichage-son--qui-fait-quoi)
   6. [Les données lues dans des fichiers](#16-les-données-lues-dans-des-fichiers)
   7. [Schéma des dépendances](#17-schéma-des-dépendances)
   8. [Le chemin d'une touche jusqu'à l'image](#18-le-chemin-dune-touche-jusquà-limage)
   9. [Allegro 5.0 et Allegro 5.2](#19-allegro-50-et-allegro-52)
2. [Les règles de code suivies](#2-les-règles-de-code-suivies)
3. [Les modules, un par un](#3-les-modules-un-par-un)
4. [Les fichiers de données](#4-les-fichiers-de-données)
5. [Les tests](#5-les-tests)
6. [Questions probables du jury](#6-questions-probables-du-jury)
7. [Limites connues](#7-limites-connues)

---

## 1. Vue d'ensemble

### 1.1 Ce que fait le jeu

BackToSchool est un jeu d'aventure en 2D vu de dessus, en C avec Allegro 5 (document, 3.1.1).
Le joueur incarne un étudiant de l'ECE, en retard, sans sa carte étudiante et sans argent (3.1.2). Il doit
atteindre l'entrée de l'ECE **avec la carte dans son inventaire** avant la fin d'un compte à rebours de
8 minutes (3.1.3 à 3.1.5). Pour y arriver :

- il explore un vrai quartier de Lyon (le 3ᵉ arrondissement, autour de l'avenue Maréchal-de-Saxe et de la
  rue Bonnefoi, de la rue Chaponnay au cours Gambetta : 256 × 384 m, le quart demandé par l'équipe le 25/11,
  P58), découpé en 32 sections de 80 × 60
  tuiles ; on passe d'une section à la voisine en franchissant son bord (3.3) ;
- à pied, il ne traverse une route qu'aux passages piétons ; à vélo, il va où il veut sur la route et sur
  le trottoir (3.2.3 et P5) ;
- il gagne de l'argent en fouillant poubelles, bancs et buissons, en faisant des missions pour des PNJ
  (personnages non joueurs), en revendant des objets ou en gagnant des duels (3.2.2) ;
- il loue un Vélo'v à la station Saxe / Moncey, la seule du quart : 12 tuiles par seconde au lieu de 6
  (3.2.2 disait 6 au lieu de 3 ; vitesses doublées à la demande de l'équipe, P59) ;
- il retrouve sa carte, confiée à un PNJ, grâce aux indices d'autres PNJ (3.2.1) ;
- il peut affronter certains PNJ au pierre-feuille-ciseaux, en deux manches gagnantes (3.5).

Le temps continue de s'écouler pendant les dialogues, l'inventaire et les duels ; seul le menu pause le
fige (3.1.5, 3.6.5). Le jeu se joue au clavier (et à la souris dans les menus) ou à la manette, et les aides
à l'écran affichent les touches du dernier périphérique utilisé (3.6.1).

### 1.2 Les fichiers du projet

| Dossier | Contenu |
|---|---|
| `src/` | le programme : 28 fichiers `.c` et 25 fichiers `.h` |
| `donnees/` | ce que le programme lit au démarrage : le plan (`monde.txt`, `sections/`), les PNJ (`pnj.txt`), les images (`images/`), les sons (`sons/`) |
| `tests/` | un banc de tests par module (`test_<module>.c`), le mini cadre de tests `mini_test.h`, la liste `modules.txt` |
| `specification/` | la transcription du document de conception et la liste des points en attente |

Un **module** est un en-tête `.h` de `src/` (son contrat public, très commenté) et le ou les `.c` qui le
réalisent. Exemple : le module carte est `carte.h`, réalisé par `carte.c`, `carte_fichiers.c` et
`carte_chemin.c`, avec un en-tête privé `carte_interne.h` partagé entre ces trois fichiers.

**Lire un module, c'est d'abord lire son `.h`** : chaque fonction publique y est décrite avec ses cas
limites. Les tests vérifient exactement ces descriptions.

### 1.3 La boucle de jeu

Le glossaire du document définit la boucle de jeu : « à chaque image, lit les entrées, met à jour l'état
du jeu et redessine l'écran ». Elle est dans `main.c`, fonction `mainBoucle` :

```c
al_start_timer(p->minuteur);                 /* minuteur Allegro : un tic tous les 1/60 s */
while (!p->fenetreFermee && !jeuDoitQuitter(&p->jeu)) {
    al_wait_for_event(p->file, &evenement);  /* on dort jusqu'au prochain événement */
    if (mainTraiterEvenement(p, &evenement)) {   /* 1 si c'était un tic : un tour a été joué */
        aRedessiner = 1;
    }
    if (aRedessiner && al_is_event_queue_empty(p->file)) {
        affichageDessiner(&p->ressources, &p->jeu, &p->entrees);
        al_flip_display();
        aRedessiner = 0;
    }
}
```

- Le **minuteur** (`al_create_timer(PAS_DE_TEMPS)`, avec `PAS_DE_TEMPS = 1.0 / FPS` et `FPS = 60` dans
  `constantes.h`) envoie un événement `ALLEGRO_EVENT_TIMER` 60 fois par seconde. Chaque tic fait jouer
  **un tour** de logique.
- **Tous** les événements (touches, souris, manette, fermeture de fenêtre) passent d'abord par
  `entreesTraiterEvenement`, qui met à jour le tableau d'états des entrées.
- L'image n'est redessinée que quand la file d'événements est vide. Si l'ordinateur prend du retard, les
  tics en attente sont tous joués avant de redessiner : le jeu garde sa vitesse (60 tours par seconde de
  jeu), seule l'image saute.

Un tic (`mainJouerTour`) fait toujours, dans cet ordre :

```c
entreesPreparerTour(&p->entrees);        /* calcule le vecteur de déplacement du tour */
jeuMettreAJour(&p->jeu, &p->entrees);    /* toute la logique du tour */
sonJouerTour(&p->sons, &p->jeu);         /* joue les sons demandés par le tour */
entreesFinTour(&p->entrees);             /* efface les « vient d'être appuyée » */
```

Il n'y a **aucune variable globale** : tout l'état du programme est dans une structure `Programme` (la
fenêtre, le minuteur, la file d'événements, les images, les sons, les entrées, et la partie `Jeu`),
déclarée dans `main` et passée par adresse.

### 1.4 Un tour de jeu, étape par étape

`jeuMettreAJour` (`jeu.c`) est **la seule porte d'entrée de la logique**. Elle reçoit la partie et le
tableau d'états des entrées, et :

1. remet à zéro le tableau `jeu->sons` (les sons demandés pendant ce tour) ;
2. **photographie** l'état du début du tour (`jeuPhotographier` : état du jeu, argent, nombre d'objets,
   mode à pied ou à vélo, sélections des menus…) ;
3. joue le tour (`jeuJouerTour`) :
   - si la partie est en cours (`jeuPartieEnCours` : exploration, inventaire, dialogue, duel, passage
     d'une porte), le temps avance d'un pas (`jeuFaireVieillir` : compte à rebours, délai « neutre » des
     PNJ, boisson énergisante, durée du message à l'écran, signal sonore des 10 dernières secondes), puis
     `jeuVerifierDefaite` regarde si le temps est écoulé ;
   - `jeuAiguiller` appelle la fonction de l'état courant (`jeuMajMenu`, `jeuMajExploration`,
     `jeuMajInventaire`, `jeuMajDialogue`, `jeuMajDuel`, `jeuMajPorte`, `jeuMajPause`…) ;
   - `jeuVerifierDefaite` est rappelée, car un malus de temps peut tomber pendant le tour ;
4. **déduit les sons** en comparant la fin du tour à la photo du début (`jeuDeduireSons`).

La partie est une **machine à états** (à chaque tour, elle est dans un seul état, qui a sa propre fonction
de mise à jour et décide de l'état suivant ; `EtatJeu` dans `jeu.h`) : `JEU_MENU`, `JEU_PRESENTATION`,
`JEU_EXPLORATION`, `JEU_INVENTAIRE`, `JEU_DIALOGUE`, `JEU_DUEL`, `JEU_PORTE`, `JEU_PAUSE`, `JEU_VICTOIRE`,
`JEU_DEFAITE`, `JEU_QUITTER`. Le dialogue et le duel sont eux-mêmes des machines à états plus petites
(`EtatDialogue`, `EtatDuel`), appelées une fois par tour.

### 1.5 Logique, affichage, son : qui fait quoi

| Rôle | Fichiers | Appelle Allegro ? |
|---|---|---|
| Boucle et liaison | `main.c` | oui (fenêtre, minuteur, file d'événements) |
| Entrées | `entrees.c` | deux appels d'Allegro, tous deux pour rebrancher une manette à chaud (`al_is_joystick_installed` puis `al_reconfigure_joysticks`, dans `entreesReconfigurerManettes`) ; le reste ne fait que lire les événements reçus |
| Logique | tous les autres `.c` sauf ceux de l'affichage et du son | **non** |
| Affichage | `affichage.c`, `affichage_monde.c`, `affichage_hud.c`, `affichage_ecrans.c` | oui (dessin) |
| Son | `son.c` | oui (audio) |

- **La logique n'appelle jamais Allegro.** Elle reçoit le tableau d'états des entrées (une structure C
  ordinaire) et le pas de temps, et modifie la structure `Jeu`. Certains modules de logique (`duel`,
  `menus`, `pnj`, `dialogue`, `interactions`, `jeu`) incluent `allegro.h` à travers `entrees.h` (qui en a
  besoin pour le type `ALLEGRO_EVENT` et le numéro de version d'Allegro) ; les autres (`carte`, `collisions`, `joueur`,
  `transports`, `inventaire`, `objets`, `temps`, `quete`, `camera`, `utilitaires`) ne l'incluent même pas.
  Aucune fonction `al_…` n'apparaît dans les `.c` de logique (les deux seuls appels hors affichage, son et
  `main.c` sont ceux d'`entrees.c` décrits dans le tableau). Conséquence : toute la logique se teste sans fenêtre,
  tour par tour, avec des entrées remplies à la main (voir la partie 5).
- **L'affichage ne fait que lire.** `affichageDessiner` reçoit un `const Jeu *` : le compilateur interdit
  qu'il modifie la partie. Il redessine toute l'image à partir de l'état.
- **Le son ne décide de rien.** Pendant le tour, la logique remplit le tableau `jeu->sons[NB_SONS]` (1 =
  « ce son doit être joué ce tour ») ; `sonJouerTour` le lit et joue les sons demandés. La plupart de ces
  demandes sont **déduites de ce qui a changé** pendant le tour : si l'argent est plus grand qu'au début
  du tour, `SON_PIECE` ; si l'état vient de devenir `JEU_DUEL`, `SON_DUEL_DEBUT`, etc.

### 1.6 Les données lues dans des fichiers

Le plan, les fouilles, les portes, les stations, les PNJ et leurs phrases sont lus dans des fichiers texte
de `donnees/` (3.3 : « modélisée par des fichiers texte ») : aucun n'est écrit dans le code. Restent dans le
code : le catalogue des objets (`objets.c`), les libellés des menus (`menus.c`), les messages du jeu
(`jeu_exploration.c`, `jeu_etats.c`, `interactions.c`, `dialogue.c`), le scénario de la présentation, le
tableau des contrôles et les écrans de fin (`affichage_ecrans.c`). Deux fichiers seulement connaissent les
formats de données : `carte_fichiers.c` pour le plan, et `pnj_fichiers.c` pour les PNJ (P19).

- Au lancement, `jeuInitialiser` charge le monde et les PNJ une première fois, puis les libère : une
  erreur de données (caractère inconnu, PNJ mal placé…) est signalée tout de suite avec sa cause, avant
  même l'ouverture de la fenêtre.
- À chaque clic sur « Jouer », `jeuNouvellePartie` **recharge** le monde et les PNJ : les poubelles déjà
  fouillées et les PNJ déjà vaincus repartent de zéro.
- Les images (`images/*.png`) sont lues par `affichageCharger`, les sons (`sons/*.wav`) par `sonCharger`.

Le plan vient d'OpenStreetMap (voir la partie 4.1) ; il est converti une fois pour toutes en fichiers texte, et le
jeu ne se connecte jamais à rien.

### 1.7 Schéma des dépendances

Une flèche `A --> B` veut dire « l'en-tête de A inclut celui de B » (A se sert des types de B). Pour que
le schéma reste lisible, une inclusion qui découle déjà d'une autre flèche n'est pas redessinée (`jeu.h`
inclut aussi `carte.h`, `pnj.h`, `duel.h`…), et les en-têtes communs `constantes.h` et `reglages.h`,
inclus presque partout, ainsi que `utilitaires.h`, inclus par les `.c`, ne sont pas dessinés.

```mermaid
graph TD
    main["main.c"] --> affichage
    main --> son
    affichage --> jeu
    affichage --> camera
    son --> jeu
    jeu --> dialogue
    jeu --> interactions
    jeu --> transports
    jeu --> menus
    jeu --> temps
    dialogue --> pnj
    dialogue --> quete
    dialogue --> inventaire
    interactions --> pnj
    interactions --> joueur
    interactions --> inventaire
    transports --> joueur
    transports --> inventaire
    pnj --> duel
    pnj --> carte
    joueur --> collisions
    collisions --> carte
    inventaire --> objets
    carte --> objets
    duel --> objets
    duel --> entrees
    menus --> entrees
    entrees --> allegro(["Allegro 5"])
```

À lire de bas en haut : en bas, les modules qui ne dépendent de presque rien (`objets`, `temps`,
`utilitaires`, `camera`) ; au milieu, le monde (`carte`, `collisions`, `joueur`) et les règles (`inventaire`,
`duel`, `pnj`, `dialogue`, `interactions`, `transports`, `quete`, `menus`) ; au-dessus, `jeu` qui les relie ;
tout en haut, l'affichage et le son qui lisent `jeu`, et `main.c` qui branche le tout sur Allegro. Aucune
flèche ne remonte : un module ne connaît jamais ceux qui l'utilisent. Par exemple `carte` ne sait rien du
joueur, et `duel` ne touche ni à l'inventaire ni au compte à rebours : il expose son issue, et `jeu`
applique gains et malus.

### 1.8 Le chemin d'une touche jusqu'à l'image

Exemple : le joueur est devant une poubelle et appuie sur **E**.

1. **Allegro** place un événement `ALLEGRO_EVENT_KEY_DOWN` dans la file. `mainBoucle` le reçoit par
   `al_wait_for_event` et le passe à `mainTraiterEvenement`.
2. **Entrées** : `entreesTraiterEvenement` reconnaît la touche E, qui commande l'action abstraite
   `ACT_INTERAGIR` (comme Entrée et le bouton A de la manette). Le compteur `touches[ACT_INTERAGIR]` passe
   à 1 ; `entreesActualiserActions` met `maintenue[ACT_INTERAGIR]` à 1 et, comme elle valait 0,
   `appuyee[ACT_INTERAGIR]` à 1 (un « front montant »). `dernierPeripherique` devient `PERIPH_CLAVIER`.
   Rien d'autre ne se passe : la logique ne tourne qu'au prochain tic.
3. **Le tic** : l'événement `ALLEGRO_EVENT_TIMER` arrive (au plus 1/60 s plus tard). `mainJouerTour`
   appelle `entreesPreparerTour` (vecteur de déplacement du tour), puis `jeuMettreAJour`.
4. **Logique** : l'état est `JEU_EXPLORATION`, donc `jeuAiguiller` appelle `jeuMajExploration`. Après le
   déplacement, l'étape « cible » appelle `interactionsChercherCible` : la poubelle est à moins d'une tuile,
   dans le cône du regard, pas encore fouillée, donc la cible est cet élément avec le verbe
   `VERBE_FOUILLER`. Comme `appuyee[ACT_INTERAGIR]` vaut 1, `jeuExplorerInteragir` appelle
   `fouilleCommencer` (2 secondes, P24) et met `jeu->sons[SON_FOUILLE]` à 1.
5. **Son** : `sonJouerTour` voit `sons[SON_FOUILLE]` et joue `fouille.wav` une fois (`al_play_sample`), au
   volume des effets choisi dans les options.
6. **Fin du tour** : `entreesFinTour` remet `appuyee[]` à 0. Si E reste enfoncée, elle reste « maintenue »
   mais n'est plus « appuyée » : la fouille ne recommence pas à chaque tour.
7. **Image** : la file est vide, donc `affichageDessiner` redessine tout à partir de la structure `Jeu` : la
   ville (`affichageDessinerVille`, avec la caméra de `cameraCalculer`), l'habillage (horloge, pièces,
   barre rapide), puis la jauge de fouille (`affichageDessinerInvite`, car `jeu->fouille.enCours` vaut 1).
   `al_flip_display` montre l'image.
8. **Les tours suivants** : pendant 2 s, `jeuMajExploration` ne fait qu'avancer la fouille
   (`fouilleMettreAJour`) ; le joueur ne bouge pas. Au tour où elle se termine, `interactionsRecolter` donne
   le contenu de la poubelle (lu dans `meta.txt`), et le message « Vous trouvez 2 pièces. » s'affiche ;
   l'argent ayant augmenté pendant ce tour, `jeuDeduireSons` demande `SON_PIECE`.

À la manette, seule l'étape 2 change (bouton A, événement `ALLEGRO_EVENT_JOYSTICK_BUTTON_DOWN`) : tout le
reste du programme ne voit que `ACT_INTERAGIR` (3.6.4).

### 1.9 Allegro 5.0 et Allegro 5.2

L'équipe compile avec Allegro 5.0.10 ; le code a été écrit avec Allegro 5.2 et il est vérifié avec les deux
versions. Les différences, et un contournement propre aux binaires officiels de la 5.0.10, sont traités
dans les seuls fichiers qui parlent à Allegro :

| Différence | Où et comment |
|---|---|
| Sous Windows, `allegro.h` de la 5.0 inclut `windows.h`, qui déclare déjà une fonction `Rectangle()` | le type rectangle du menu s'appelle `RectanglePixels` (`menus.h`) |
| `al_init_font_addon` et `al_fclose` ne rendent rien en 5.0 | `mainInitialiserAllegro` appelle `al_init_font_addon` sans tester de résultat ; `al_fclose` n'est utilisé que dans un test (`test_partie.c`), jamais dans `src/`, et son résultat n'y est pas testé non plus |
| `al_premul_rgba` et `al_draw_polygon` n'existent pas en 5.0 | macro `PREMUL_RGBA` (`affichage_interne.h`) qui fait le même calcul avec `al_map_rgba_f` ; bord dessiné en bandes dans `affichage_ecrans.c` |
| Allegro 5.0 lit la manette par DirectInput, la 5.2 par XInput : les sticks n'ont pas les mêmes numéros | `entrees.h` choisit les valeurs de `MANETTE_STICK_CROIX` et `MANETTE_STICK_GAUCHE` selon `ALLEGRO_VERSION` et `ALLEGRO_SUB_VERSION` ; les numéros de boutons sont les mêmes |
| Avec la bibliothèque C `msvcrt` (MinGW 32 bits, binaires officiels de la 5.0.10), la fermeture par `atexit` pouvait bloquer à cause du chargeur PNG par GDI+ | `main` appelle `al_uninstall_system()` après `mainFermer`, avant de rendre (détail en partie 3.1) |

---

## 2. Les règles de code suivies

| Règle | Pourquoi |
|---|---|
| **C11 strict**, compilé avec `-Wall -Wextra -pedantic -Wshadow -Wstrict-prototypes -Wmissing-prototypes` (`CMakeLists.txt`), sans aucun avertissement | le sujet et la grille ne sont pas connus (P2) : le code doit compiler proprement partout ; les avertissements signalent la plupart des erreurs de débutant |
| **Aucune variable globale** | chaque fonction ne dépend que de ses paramètres : on sait ce qu'elle lit et modifie en lisant sa signature, et on peut la tester seule. Les seules données au niveau du fichier sont des tableaux `static const` (tables de noms, catalogue des objets) qui ne changent jamais |
| **Un module = un `.h` + un ou plusieurs `.c`**, les fonctions internes en `static` | objectif technique du document : « modules indépendants » ; ce qui n'est pas dans le `.h` ne peut pas être appelé d'ailleurs |
| **En-têtes privés** (`carte_interne.h`, `jeu_interne.h`, `affichage_interne.h`, `affichage_zones.h`) | un module trop long pour un seul `.c` partage quelques fonctions entre ses fichiers sans les montrer aux autres modules |
| **Fonctions de 60 lignes au plus** | une fonction se lit d'un coup d'œil et s'explique à l'oral |
| **Noms en français**, en camelCase (mots collés, une majuscule à chaque nouveau mot), préfixés par le module (`inventaireAjouter`, `tempsMettreAJour`, `collisionsDeplacer`) ou par l'objet manipulé (`mondeChercherChemin`, `sectionSol`, `decorBloque` dans `carte.h` ; `fouilleCommencer` dans `interactions.h` ; `journalObjectif` dans `quete.h` ; `objetInfo` dans `objets.h` ; `menuOuvrir` dans `menus.h`). Exceptions : les petits outils de `utilitaires.h` (`borner`, `bornerEntier`, `distancePoints`, `copierTexte`, `textesEgaux`), `directionOpposee` (`carte.h`), et `resoudre` et `choisirCoupPnj` (`duel.h`), gardés sous le nom que leur donne l'annexe 5.2 du document | le nom dit presque toujours dans quel en-tête chercher la fonction ; pour les exceptions, la partie de chaque module (partie 3) les nomme toutes |
| **Commentaires sans lettres accentuées**, sauf quand ils citent un texte affiché par le jeu (« "Gagné !" », « "Temps écoulé" ») ; les autres caractères non ASCII des commentaires sont quelques signes (« », ©). Les textes affichés, eux, sont accentués (UTF-8) | un commentaire sans accent reste lisible quel que soit l'encodage choisi par l'éditeur ; une citation garde l'orthographe exacte du texte affiché ; les textes du jeu sont en UTF-8 et la police d'Allegro les affiche |
| **Les règles citent leur source** : les constantes de `reglages.h` sont rangées par section du document et la plupart citent en plus leur phrase ou leur point P ; les exceptions sont des choix techniques (`SEUIL_STICK_MENU`, `DELAI_RECALCUL_ROUTE_S`), détaillés en partie 3.2 | à l'oral, on justifie chaque valeur |
| **Toute valeur de règle est une constante nommée** (`VITESSE_PIED`, `DUREE_PARTIE_S`, `PORTEE_INTERACTION`…) | changer une règle se fait en une ligne, à un seul endroit |
| **Jamais de débordement de texte** : toutes les copies de texte sont bornées : `copierTexte`, `snprintf` ou `vsnprintf` (`carteEcrireErreur`, `pnjEcrireErreur`) avec la taille du tampon, ou un `memcpy` dont la longueur est contrôlée juste avant (`carteLigneSuivante` refuse une ligne trop longue pour son tampon ; `pnjLireTexte` copie le texte dans un tampon alloué à sa taille exacte) ; jamais `strcpy` ni `sprintf` | `strcpy` et `sprintf` peuvent écrire hors du tableau |
| **Chaque allocation est vérifiée et libérée** (`mondeLiberer`, `pnjLiberer`, `jeuLiberer`) | pas de fuite de mémoire, pas de pointeur nul déréférencé |
| **Une fonction publique accepte les cas limites** (pointeur `NULL`, indice hors limites, durée négative) sans planter, et son `.h` dit ce qu'elle fait alors | le programme ne s'arrête jamais sur une donnée inattendue |

---

## 3. Les modules, un par un

Chaque partie suit le même plan : le **rôle** en une phrase, les **sections du document** appliquées, les
**types et fonctions** (toutes les fonctions publiques de l'en-tête sont nommées, les essentielles sont
expliquées), ce que le module **lit et modifie**, les **choix** faits là où le document ne tranche pas, et
**à montrer à l'oral**.

Ordre : du programme principal vers les modules qui ne dépendent de rien, puis vers ceux qui relient tout.

| Partie | Module | Fichiers |
|---|---|---|
| 3.1 | Programme principal | `main.c` |
| 3.2 | En-têtes communs | `constantes.h`, `reglages.h` |
| 3.3 | utilitaires | `utilitaires.h`, `utilitaires.c` |
| 3.4 | objets | `objets.h`, `objets.c` |
| 3.5 | temps | `temps.h`, `temps.c` |
| 3.6 | inventaire | `inventaire.h`, `inventaire.c` |
| 3.7 | quete | `quete.h`, `quete.c` |
| 3.8 | carte | `carte.h`, `carte_interne.h`, `carte.c`, `carte_fichiers.c`, `carte_chemin.c` |
| 3.9 | collisions | `collisions.h`, `collisions.c` |
| 3.10 | joueur | `joueur.h`, `joueur.c` |
| 3.11 | transports | `transports.h`, `transports.c` |
| 3.12 | camera | `camera.h`, `camera.c` |
| 3.13 | entrees | `entrees.h`, `entrees.c` |
| 3.14 | menus | `menus.h`, `menus.c` |
| 3.15 | duel | `duel.h`, `duel.c` |
| 3.16 | pnj | `pnj.h`, `pnj.c`, `pnj_fichiers.c` |
| 3.17 | dialogue | `dialogue.h`, `dialogue.c` |
| 3.18 | interactions | `interactions.h`, `interactions.c` |
| 3.19 | jeu | `jeu.h`, `jeu_interne.h`, `jeu.c`, `jeu_exploration.c`, `jeu_etats.c` |
| 3.20 | son | `son.h`, `son.c` |
| 3.21 | affichage | `affichage.h`, `affichage_interne.h`, `affichage_zones.h`, `affichage.c`, `affichage_monde.c`, `affichage_hud.c`, `affichage_ecrans.c` |

### 3.1 Programme principal : `main.c`

**Rôle.** Initialiser Allegro, ouvrir la fenêtre de 1280 × 720, faire tourner la boucle de jeu à 60 tours
par seconde et tout libérer à la fin.

**Document.** Glossaire (« boucle de jeu », « timer ») ; objectifs techniques (« affichage stable à
fréquence fixe ») ; P52 (dossier des données).

**Type.** `Programme` (privé à `main.c`) : fenêtre, minuteur, file d'événements, `Ressources` (images et
police), `Sons`, `EtatEntrees`, `Jeu`, et le drapeau `fenetreFermee`.

**Fonctions** (toutes `static`, sauf `main`) :

- `main` : met la structure `Programme` à zéro (ainsi `mainFermer` peut être appelée après n'importe quel
  échec), appelle `mainOuvrir`, puis `mainBoucle` si l'ouverture a réussi, puis `mainFermer` dans tous les
  cas, et enfin `al_uninstall_system()`. Rend 0 si tout s'est bien passé, 1 sinon.
  Pourquoi fermer Allegro à la main, alors qu'`al_init` l'a déjà inscrit auprès d'`atexit` ? Avec la
  bibliothèque C `msvcrt` (MinGW 32 bits, comme les binaires officiels d'Allegro 5.0.10), `exit()` garde
  un verrou pendant les fonctions inscrites par `atexit` ; quand la 5.0 lit les PNG par GDI+ (la
  bibliothèque d'images de Windows), le fil de fond de GDI+ attend ce verrou, pendant que la fermeture de
  GDI+ attend ce fil : le programme pouvait rester bloqué au lieu de se fermer. Fermer Allegro avant de
  quitter `main` évite ce blocage, et un second appel (celui d'`atexit`) ne fait plus rien.
- `mainOuvrir` : `mainInitialiserAllegro` (Allegro, clavier, souris, manette, polices, formes, images),
  `mainChoisirDossier`, `jeuInitialiser` (les données sont lues **avant** d'ouvrir la fenêtre),
  `entreesInitialiser`, puis `mainCreerFenetre` (fenêtre, minuteur de `PAS_DE_TEMPS`, file d'événements,
  `affichageCharger`, `sonCharger`, enregistrement des sources d'événements).
- `mainChoisirDossier` (P52) : si un dossier `donnees` contenant `monde.txt` existe à côté de l'exécutable,
  le programme se place dans le dossier de l'exécutable (`al_change_directory`) ; sinon il garde le
  dossier courant. Dans les deux cas, les données sont ensuite ouvertes par le chemin **relatif**
  `donnees` : sous Windows, `fopen` ne comprend pas les chemins UTF-8, et un nom d'utilisateur accentué
  dans le chemin rendrait les fichiers illisibles.
- `mainBoucle`, `mainTraiterEvenement`, `mainJouerTour` : la boucle décrite en partie 1.3. Sur
  `ALLEGRO_EVENT_DISPLAY_SWITCH_OUT` (la fenêtre perd le focus), `entreesRelacherTout` relâche toutes les
  touches, car une touche relâchée hors de la fenêtre ne serait jamais vue.
- `mainFermer` : libère dans l'ordre inverse (son, images et police avant la fenêtre, puis le jeu).
- `mainEchec` : écrit la cause d'un échec de démarrage sur la sortie d'erreur (`stderr`), par exemple
  « BackToSchool ne peut pas démarrer : données du jeu illisibles : … ». Sans carte son, le jeu démarre
  quand même (simple avertissement).

**Lit et modifie.** Il possède tout l'état du programme, mais ne contient aucune règle de jeu.

**À montrer à l'oral.** `mainBoucle` : en dix lignes, elle montre le minuteur à fréquence fixe, le
traitement de tous les événements, et le redessin seulement quand la file est vide.

### 3.2 En-têtes communs : `constantes.h` et `reglages.h`

**Rôle.** Rassembler en un seul endroit les valeurs fixes du programme (`constantes.h`) et toutes les
valeurs de règles proposées par le document (`reglages.h`).

- `constantes.h` : `LARGEUR_ECRAN` 1280 et `HAUTEUR_ECRAN` 720 (3.6.6), `FPS` 60, `PAS_DE_TEMPS`
  (1/60 s, durée d'un tour), `PI`, `MAX_NOM` 32 et `MAX_TEXTE` 200 (tailles des chaînes, `'\0'` compris).
- `reglages.h` : les valeurs sont rangées par thème, sous un titre qui donne la section du document (ou le
  point P) du thème, et beaucoup citent en plus leur phrase du document ou leur point P. Trois n'ont pas de source dans le
  document : `SEUIL_STICK_MENU` (0,5, inclinaison du stick qui fait bouger un menu) et
  `DELAI_RECALCUL_ROUTE_S` (1 s, rangée sous le titre « Duel » alors qu'elle règle la route du plan) sont des
  choix techniques ; `DUREE_AFFICHAGE_VARIATION_S` (2 s d'affichage du « -15 s ») est marquée « durée non
  précisée » sans citer de P. Temps (3.1.5) : `DUREE_PARTIE_S` 480, seuils d'alerte 60 s
  et 10 s. Déplacement (3.2.2, 3.6.3) : `VITESSE_PIED` 6, `VITESSE_VELO` 12 tuiles par seconde
  (3.2.2 disait 3 et 6 : doublées à la demande de l'équipe, P59),
  `ZONE_MORTE_STICK` 0,15. Vélo : `PRIX_VELO_DEFAUT` 15. Interactions (3.4.1) : `PORTEE_INTERACTION` 1,
  `COSINUS_REGARD` 0,5, `DUREE_FOUILLE_S` 2, `DUREE_FONDU_PORTE_S` 0,3. Inventaire (annexe 5.1) :
  `NB_CASES` 12, `NB_RAPIDES` 5, `LIMITE_PILE` 9. Boisson : +10 % pendant 30 s. PNJ et duel (3.4.3, 3.5) :
  `MAX_PHRASES_SANS_CHOIX` 3, `PORTEE_DEFI` 1,5, `RAYON_VISION_RIVAL` 4, `DUREE_NEUTRE_PNJ_S` 60,
  `MANCHES_POUR_GAGNER` 2, 5 s de choix, 1 s de révélation, 1 s de résultat (P18), 50 % pour le profil
  biaisé, 60 % pour le réactif, 3 égalités avant le coup imposé, malus de 15 s (P14) et de 5 s (fuite).
  Affichage : `TAILLE_TUILE` 16 pixels (P20, P55).

**Choix.** Le document dit « valeurs proposées » : elles sont toutes ici, pour être réglées en une ligne
pendant la phase de tests (3.4.4). Les règles sont exprimées **en tuiles**, pas en pixels : changer la
taille des tuiles ne change aucune règle (P20).

**À montrer à l'oral.** `reglages.h` en entier : c'est le résumé chiffré du document.

### 3.3 Module utilitaires

**Rôle.** Petites fonctions communes, sans état.

**Fonctions.** `borner` et `bornerEntier` (ramènent une valeur dans un intervalle ; `borner` rend le
minimum pour une valeur qui n'est pas un nombre), `distancePoints`, `copierTexte`, `textesEgaux` (comme
`strcmp(...) == 0`, mais `NULL` n'est égal à rien).

**L'essentielle : `copierTexte(destination, taille, source)`.** Elle copie au plus `taille - 1` octets et
termine toujours par `'\0'`. Les textes sont en UTF-8, où une lettre accentuée occupe plusieurs octets : si
la coupe tombe au milieu d'une lettre (octet de suite de la forme `10xxxxxx`), elle recule jusqu'au premier
octet de cette lettre. Un texte coupé reste donc toujours un texte valide.

**À montrer à l'oral.** `copierTexte` : la boucle
`while (longueur > 0 && ((unsigned char)source[longueur] & 0xC0) == 0x80)` explique en une ligne le codage UTF-8.

### 3.4 Module objets

**Rôle.** Le catalogue des sortes d'objets du jeu et leurs propriétés.

**Document.** 3.4.2, 3.4.3, annexe 5.1 (le type `TypeObjet` de la structure `Case`).

**Types.** `TypeObjet` : `OBJET_AUCUN` (case vide), `PIECE_OBJET`, `TICKET`, `INDICE`, `CARTE`, `PLAN`,
`BOISSON`, `COLIS`, `OBJET_PERDU`, `BABIOLE`. `InfoObjet` : identifiant de fichier (`"BOISSON"`), nom affiché
(`"Boisson énergisante"`), prix de revente, objet de mission (invendable), objet utilisable (rangé d'abord
dans la barre rapide).

**Fonctions.** `objetInfo` (la fiche d'un type ; jamais `NULL` : un type hors limites rend la fiche de
`OBJET_AUCUN`), `objetNom`, `objetDepuisIdentifiant` (sert aux lecteurs de fichiers : `"COLIS"` → `COLIS`).

**Lit et modifie.** Rien : un tableau `static const CATALOGUE` dans `objets.c`, dans l'ordre de
l'énumération.

**Choix.** P16 : `PIECE_OBJET` (cité sans définition par l'annexe) est lu comme « des pièces posées au
sol », qui s'ajoutent à l'argent. P4 : `TICKET` existe mais ne sert à rien tant que le tram n'est pas
construit. Seule la babiole a un prix de revente (2 pièces) ; les autres objets ne se revendent pas.

**À montrer à l'oral.** Le tableau `CATALOGUE` : une ligne par objet, une colonne par propriété ; ajouter un
objet, c'est ajouter une valeur à l'énumération et une ligne au tableau (et une case à `objets.png`).

### 3.5 Module temps

**Rôle.** Le compte à rebours de la partie : 8 minutes, alertes, malus.

**Document.** 3.1.5 (durée, format MM:SS, alertes, variations affichées), 3.6.5 (la pause fige tout),
3.5.6 ; P39.

**Type.** `CompteARebours` : `restant` (secondes, jamais négatif), `demarre`, `enPause`, `variation` et
`dureeVariation` (le « −15 s » affiché à côté de l'horloge), `derniereSecondeSonnee`.

**Fonctions.** `tempsInitialiser`, `tempsDemarrer`, `tempsMettreEnPause`, `tempsMettreAJour`,
`tempsAppliquerVariation`, `tempsEstEcoule`, `tempsSecondesAffichees`, `tempsFormater`, `tempsEnAlerte`,
`tempsHorlogeVisible`, `tempsSignalSonore`, `tempsFormaterVariation`.

- `tempsMettreAJour(c, dt)` : si le décompte est démarré et pas en pause, retire `dt` à `restant`. Un reste
  d'au plus un milliardième de seconde compte pour 0 (`temps.h` dit « inférieur », le code teste
  `!(restant > 1e-9)`) : 1/60 n'est pas exact en binaire, et 28 800 retraits de 1/60 à partir de 480
  laisseraient un résidu d'environ 1e-10 (1,08e-10 mesuré) ; sans ce seuil, la défaite tomberait un tour trop
  tard. Le seuil suffit jusqu'à 1 460 s (mesuré jusqu'à 1 460,85 s) ; à partir de 1 460,9 s, l'arrondi accumulé
  peut le dépasser, et la défaite tombe alors un tour (1/60 s) plus tard.
- `tempsSecondesAffichees` arrondit à l'entier **supérieur** : 479,2 s s'affiche 08:00, et 00:00 ne
  s'affiche qu'au moment de la défaite.
- `tempsSignalSonore` rend 1 une seule fois par seconde affichée sous 10 s (de 00:10 à 00:01, P39), et se
  réarme si un bonus fait remonter le temps au-dessus du seuil.

**Lit et modifie.** Uniquement sa structure. Il ne connaît ni Allegro ni les autres modules : il reçoit le
temps écoulé `dt` à chaque tour.

**Choix.** P39 : l'horloge clignote une fois par seconde (visible pendant la moitié haute de chaque
seconde) ; la variation reste affichée 2 s (`DUREE_AFFICHAGE_VARIATION_S`).

**À montrer à l'oral.** `tempsMettreAJour` : le temps du jeu est compté en tours (60 par seconde), pas
avec l'horloge de l'ordinateur. En pause et pendant l'écran de présentation, `jeuMettreAJour` ne l'appelle
même pas, et le compte à rebours est de toute façon marqué « en pause » ou « non démarré ».

### 3.6 Module inventaire

**Rôle.** Le sac du joueur : 12 cases, 5 emplacements rapides, l'argent et la carte étudiante, avec leurs
règles de protection.

**Document.** 3.4.2 (barre rapide, inventaire complet, piles, inventaire plein, jeter, objet de mission),
3.2.1 (protections de la carte), 3.5.5 (argent jamais négatif, objet perdu), annexe 5.1 ; P15, P16, P35,
P36, P50.

**Types.** `Case` et `Inventaire` sont **ceux de l'annexe 5.1, champ pour champ** : `Case` = `type`,
`quantite`, `verrouille` ; `Inventaire` = `cases[12]`, `rapide[5]`, `argent`, `aCarteEtudiante`.
`ZoneInventaire` (`ZONE_CASES` ou `ZONE_RAPIDE`) désigne la grille ou la barre. `ResultatAjout` :
`AJOUT_OK`, `AJOUT_INVENTAIRE_PLEIN`, `AJOUT_INVALIDE`.

**Fonctions.** `inventaireInitialiser`, `inventaireAjouter`, `inventairePeutAjouter`, `inventaireCompter`,
`inventaireRetirer`, `inventaireCase`, `inventaireJeter`, `inventaireVendre`, `inventaireAjouterArgent`,
`inventairePayer`, `inventaireEstVide`, `inventairePerdreObjetNonEssentiel`.

- `inventaireAjouter(inv, type, quantite)` est **tout ou rien** : `inventaireVerifierAjout` compte d'abord
  la place disponible ; si tout ne tient pas, rien n'est ajouté (3.4.2 : « l'objet n'est pas ramassé »).
  Sinon : les pièces vont à l'argent, la carte met `aCarteEtudiante` à 1, et les autres objets complètent
  d'abord les piles existantes (barre rapide puis grille) jusqu'à 9, puis ouvrent de nouvelles piles — dans
  la barre rapide d'abord pour un objet utilisable, dans la grille seulement pour les autres.
- `inventairePayer(inv, prix)` paie seulement si l'argent suffit, sinon ne change rien et rend 0 ;
  `inventaireAjouterArgent` ne laisse jamais l'argent descendre sous 0.
- `inventaireRetirer`, `inventaireJeter` et `inventaireVendre` refusent la carte, les cases verrouillées
  et, pour la vente, les objets de mission et les objets sans prix de revente.

**Lit et modifie.** Uniquement la structure `Inventaire` qu'on lui passe ; il consulte le catalogue
(`objetInfo`).

**Choix.** P15 : la carte n'occupe aucune des 12 cases (c'est le champ `aCarteEtudiante` qui vaut 1), et
le champ `verrouille` est respecté partout. P16 : ramasser des pièces ajoute à l'argent. P36 : un duel
perdu à enjeu « objet » fait perdre un exemplaire du premier objet éligible de la grille, puis de la
barre ; jamais la carte ni un objet de mission. P35 : un objet de mission peut être jeté (la mission ne
peut alors plus être terminée). P50 : la règle « inventaire plein » est construite et testée, mais le jeu
n'a que 7 sortes d'objets rangeables, donc elle ne se produit presque jamais en jouant.

**À montrer à l'oral.** `inventaireAjouter` : vérifier d'abord, modifier ensuite ; c'est ce qui garantit
qu'un ajout refusé ne laisse jamais l'inventaire à moitié modifié.

### 3.7 Module quete

**Rôle.** Le journal de quête : objectifs, indices obtenus, missions en cours (3.2 : « tous les objectifs
sont suivis dans un petit journal de quête »).

**Document.** 3.2, 3.4.2 (journal dans l'inventaire complet), 3.1.6 ; P49.

**Type.** `Journal` : jusqu'à 8 indices (`MAX_INDICES`), jusqu'à 8 missions (`MissionJournal` : texte, PNJ
donneur, terminée ou non), `sectionCarteRevelee` (−1 tant que l'objet « Indice sur la carte » n'a pas
servi), `planActif` (1 quand le plan a été utilisé : la route s'affiche).

**Fonctions.** `journalInitialiser`, `journalAjouterIndice` (refuse les doublons et les textes vides),
`journalAjouterMission` (une mission par PNJ), `journalTerminerMission`, `journalObjectif` (texte et état
des trois objectifs : « Retrouver la carte étudiante », « Louer un Vélo'v », « Rejoindre l'ECE »).

**Lit et modifie.** Sa structure seulement ; il est rempli par le dialogue (indices, missions) et par le
jeu (plan, indice sur la carte), et lu par l'affichage de l'inventaire.

**Choix.** P49 : plusieurs missions peuvent être en cours en même temps.

**À montrer à l'oral.** `journalObjectif` : l'état d'un objectif n'est pas stocké, il est **calculé** à
partir de l'inventaire et du joueur (`aCarte`, `aVelo`) ; il ne peut donc jamais être faux.

### 3.8 Module carte

**Rôle.** Le monde : des sections de tuiles lues dans des fichiers, la règle de circulation, le passage
d'une section à l'autre et la route la plus courte.

**Document.** 3.3 (sections, sous-sections, passage automatique au bord), 3.2.3 et 3.2.2 (circulation, vélo
interdit en intérieur), 3.4.1 (éléments interactifs, fouille définie dans les métadonnées), 3.2.1 (carte
cachée), 3.4.3 (raccourci) ; P5, P6, P19, P34, P45, P51, P56.

**Fichiers.**

- `carte.c` : construction et interrogation du monde. Il ne connaît **aucun caractère** du format des
  fichiers.
- `carte_fichiers.c` : le seul fichier qui connaît le format (P19) ; il lit `monde.txt`, `sol.txt`,
  `decor.txt` et `meta.txt` (format en partie 4).
- `carte_chemin.c` : la route la plus courte.
- `carte_interne.h` (en-tête privé) : `NB_DIRECTIONS`, et les fonctions partagées entre ces trois
  fichiers : `carteEcrireErreur`, `carteTuileDuPoint`, `carteNouvelElement` (définies dans `carte.c`),
  `carteMesurerGrille`, `carteLireGrille`, `carteLireMetaSection` (définies dans `carte_fichiers.c`).

**Types.** `Direction` (`DIR_BAS`, `DIR_HAUT`, `DIR_GAUCHE`, `DIR_DROITE`), `ModeDeplacement` (`MODE_PIED`,
`MODE_VELO`), `PositionTuile` (section, x, y), `TypeSol` (8 sols), `TypeDecor` (10 décors),
`TypeElement` (`ELEM_FOUILLE`, `ELEM_OBJET_AU_SOL`, `ELEM_PORTE`, `ELEM_STATION_VELO`), `Element` (un
élément interactif : position, contenu, destination d'une porte, prix d'une station), `Section` (nom,
titre affiché, dimensions, intérieur ou non, place sur la mini-carte, voisins dans les 4 directions,
grilles `sol` et `decor` allouées, éléments), `Monde` (les sections et le point de départ).

**Fonctions.**

- Construction (`carte.c`) : `mondeCreer`, `mondeLiberer`, `mondeAjouterSection`, `mondeLireMeta`,
  `mondeRelierVoisin`, `mondeDefinirDepart`, `mondeDefinirTitre`, `directionOpposee`, `mondeVerifier`.
- Fichiers (`carte_fichiers.c`) : `mondeCharger`.
- Requêtes (`carte.c`) : `mondeIndiceSection`, `mondeSection`, `sectionDansLimites`, `sectionSol`,
  `sectionDecor`, `decorEstFouillable`, `decorBloque`, `sectionTuileFranchissable`,
  `sectionIndiceElement`, `mondeTransition`, `mondeTrouverEcole`.
- Chemin (`carte_chemin.c`) : `mondeChercherChemin`.

Les trois essentielles :

- **`sectionTuileFranchissable(section, x, y, mode)`** est **la** règle de circulation, écrite à un seul
  endroit : hors de la grille, décor bloquant, vide ou eau → non ; à vélo dans une section intérieure → non
  ; trottoir, herbe, quai, passage piéton → oui ; route → non à pied, oui à vélo ; sol intérieur → oui à
  pied, non à vélo. Collisions, PNJ, route du plan : tout le programme passe par elle.
- **`mondeCharger(dossier, …)`** lit `monde.txt`, charge chaque section depuis `sections/<nom>/`, relie les
  voisins, place le départ, puis appelle `mondeVerifier` : départ sur une tuile franchissable à pied,
  chaque porte décrite et menant à une tuile franchissable, chaque lien de voisinage réciproque. Toute
  erreur rend `NULL` et une phrase qui la décrit.
- **`mondeChercherChemin(monde, depart, arrivee, mode, chemin, tailleMax)`** : **parcours en largeur**
  (voir la question du jury 6.3). Chaque tuile du monde reçoit un numéro (section 0 ligne par ligne, puis
  section 1…). Une file contient les tuiles à explorer ; on part du départ, on ajoute ses voisines
  franchissables pas encore atteintes en notant d'où l'on vient (`precedent`), et on s'arrête dès que
  l'arrivée est atteinte. Comme on explore par distance croissante, le premier chemin trouvé est le plus
  court (en nombre de tuiles, en 4 directions). On remonte ensuite les `precedent` depuis l'arrivée. Sortir
  par un bord mène à la section voisine (`mondeTransition`) ; à pied seulement, une porte mène à sa tuile
  d'arrivée.

**Lit et modifie.** Les fichiers de `donnees/` (seulement `carte_fichiers.c`), et la structure `Monde`. Les
grilles et les éléments sont alloués dynamiquement, à la taille lue dans les fichiers, et libérés par
`mondeLiberer`.

**Choix.** P19 : le format des fichiers. P5 : à pied, une route ne se traverse qu'au passage piéton ; à
vélo, route et trottoir sont ouverts. P6 : le vélo n'est interdit qu'en intérieur (autorisé dans les
parcs). P45 : les liens de voisinage doivent être réciproques (`mondeVerifier`). Quand la voisine est plus
petite le long du bord, `mondeTransition` ramène la coordonnée à son bord, et la route du plan
(`mondeChercherChemin`) s'en sert telle quelle : elle peut donc entrer dans la voisine depuis une rangée
où celle-ci n'existe pas. C'est sans effet tant que les sections voisines ont la même taille, ce qui est
le cas du contenu actuel : les sections reliées par un bord sont les sections du plan, toutes de 80 x 60
tuiles. C'est le module collisions qui fait respecter au
joueur la seconde moitié de P45 (partie 3.9). P34 : la
route du plan mène à l'entrée de l'ECE. P51 : elle ignore les PNJ. P56 : dans les données, la chaussée a
été rognée pour laisser au moins 2 tuiles de trottoir le long des bâtiments.

**À montrer à l'oral.** `sectionTuileFranchissable` (toute la règle de circulation en une fonction), puis
`mondeChercherChemin` (un algorithme classique, expliqué en partie 6).

### 3.9 Module collisions

**Rôle.** Dire où un corps peut se tenir et le déplacer sans traverser les obstacles, y compris d'une
section à sa voisine.

**Document.** Objectif technique (« gérer la carte par tuiles et les collisions pour définir les zones
accessibles »), 3.3 (passage au bord) ; P45, P46, P47.

**Type.** `PositionMonde` : section et position réelle (en tuiles, avec décimales).

**Fonctions.** `collisionsTuileLibre`, `collisionsPositionLibre`, `collisionsDeplacer`.

- Un corps est un **carré** centré sur sa position, de demi-côté `demi` (0,3 tuile pour le joueur).
  `collisionsPositionLibre` vérifie que toutes les tuiles que ce carré recouvre sont libres.
- `collisionsTuileLibre` regarde aussi **au-delà du bord** de la section, dans la voisine : le monde est
  continu. Une tuile occupée par un PNJ (liste `obstacles`) n'est jamais libre.
- **`collisionsDeplacer(monde, depart, dx, dy, demi, mode, obstacles, nbObstacles)`** traite les deux axes
  l'un après l'autre (x puis y) : si x est bloqué, y continue, ce qui fait **glisser le joueur le long des
  murs**. Un déplacement de plus de 0,25 tuile est découpé en pas de 0,25 au plus, pour ne jamais sauter
  par-dessus un obstacle. Quand le **centre** du corps franchit le bord d'une section qui a une voisine, le
  corps passe dans la voisine.

**Lit et modifie.** Lit la carte ; ne modifie rien (elle rend la nouvelle position).

**Choix.** P46 : on change de section quand le centre du joueur franchit le bord. P47 : le joueur est un
carré de 0,6 tuile. P45 : si la voisine est plus courte le long du bord, le joueur n'y entre que là où
elle existe (`collisionsDeplacer` et sa fonction interne `collisionsChangerSection` : une fois passé, le
corps ramené dans la voisine doit encore y tenir en entier, ce qui échoue face à une rangée absente). Un
lien de voisinage à sens unique est traité comme un bord sans voisine.

**À montrer à l'oral.** `collisionsDeplacer` : axe par axe, et pas de 0,25 tuile ; à pied (6 tuiles par
seconde), un tour fait avancer de 0,1 tuile, à vélo (12 tuiles par seconde) de 0,2 tuile, donc un seul pas
suffit en pratique (avec la boisson, +10 % : 0,22 tuile).

### 3.10 Module joueur

**Rôle.** Le personnage : sa position, sa vitesse, son mode (à pied ou à vélo) et la direction de son
regard.

**Document.** 3.2.2 (3 et 6 tuiles par seconde, doublées par P59 : 6 et 12), 3.6.3 (vitesse proportionnelle à l'inclinaison), 3.4.3
(boisson +10 %), 3.4.1 (le regard sert à viser) ; P47.

**Type.** `Joueur` : section, `x`, `y` (centre, en tuiles), `regard`, `mode`, `aLoueVelo`, `bonusVitesse` et
`dureeBonus`, `enMouvement`. `DEMI_COTE_JOUEUR` vaut 0,3.

**Fonctions.** `joueurInitialiser` (au départ du monde, à pied, regard vers le bas), `joueurVitesse`,
`joueurDeplacer`, `joueurPlacer` (passage d'une porte), `joueurTuile`, `joueurActiverBoisson`,
`joueurMettreAJourBonus`.

- **`joueurDeplacer(j, monde, axeX, axeY, dt, obstacles, nbObstacles)`** : le regard suit l'axe dominant
  (même si le joueur est bloqué) ; l'axe est ramené à une norme d'au plus 1 ; le déplacement voulu vaut
  `axe × joueurVitesse × dt` ; `collisionsDeplacer` l'applique.
- `joueurVitesse` : `VITESSE_PIED` ou `VITESSE_VELO`, multiplié par `1 + bonusVitesse`.

**Lit et modifie.** Sa structure ; lit la carte à travers les collisions.

**À montrer à l'oral.** `joueurDeplacer` : il ne sait pas d'où vient l'axe (clavier ou manette) ; il reçoit
un vecteur déjà préparé par le module entrées.

### 3.11 Module transports

**Rôle.** La location du Vélo'v aux stations.

**Document.** 3.2.2 (location, prix, vélo valable jusqu'à la fin de la partie, interdit en intérieur) ;
P4, P10, P53.

**Type.** `ResultatStation` : `STATION_VELO_LOUE`, `STATION_VELO_REPRIS`, `STATION_VELO_RENDU`,
`STATION_ARGENT_INSUFFISANT`, `STATION_RETOUR_IMPOSSIBLE`.

**Fonctions.**

- **`transportsUtiliserStation(j, monde, inv, prix, manque)`** : à vélo, le joueur repose le vélo (sauf
  s'il est sur la route, où un piéton ne peut pas se tenir : `STATION_RETOUR_IMPOSSIBLE`) ; à pied avec un
  vélo déjà payé, il le reprend gratuitement ; à pied sans vélo, il paie s'il a assez d'argent, sinon
  `*manque` reçoit le nombre de pièces qui manquent.
- `transportsPeutPasserPorte` : 1 si le joueur est à pied (pas de vélo en intérieur).

**Lit et modifie.** Le joueur (`mode`, `aLoueVelo`) et l'inventaire (paiement par `inventairePayer`).

**Choix.** P10 (réponse de l'équipe) : on ne descend de vélo **qu'à une station**, et le reprendre à une
station est gratuit une fois payé. P4 : le tram et le métro ne sont pas construits, le module ne gère que
le vélo. P53 : on peut entrer dans la zone d'entrée de l'ECE à vélo (ce n'est pas une porte).

**À montrer à l'oral.** `transportsUtiliserStation` : un seul `ResultatStation` décrit tout ce qui peut
arriver, et c'est `jeu` qui choisit le message à afficher.

### 3.12 Module camera

**Rôle.** Calculer quelle partie de la section est à l'écran, pour que la caméra suive le joueur.

**Document.** Objectif fonctionnel 1 (« une caméra qui le suit ») ; P55.

**Type.** `Camera` : coin haut-gauche de la vue, en pixels du monde. Constantes : `MARGE_HAUT_VUE` (64 px,
bande de l'horloge), `MARGE_BAS_VUE` (136 px, barre rapide), `HAUTEUR_ZONE_LIBRE` (ce qui reste, 520 px).

**Fonctions.** `cameraCalculer`, `cameraVersEcran`.

- **`cameraCalculer(joueurX, joueurY, largeurSection, hauteurSection)`** traite chaque axe à part : le
  joueur est centré (en hauteur, dans la zone libre entre les deux bandes), puis la vue est ramenée pour ne
  jamais sortir de la section ; une section plus petite que l'écran (l'épicerie, 14 × 9 tuiles) est
  centrée.
- `cameraVersEcran` : position à l'écran = position en tuiles × `TAILLE_TUILE` − caméra.

**Lit et modifie.** Rien d'autre que ses paramètres ; aucune fonction d'Allegro.

**Choix.** P55 : tuiles de 16 pixels, donc une section de 80 tuiles fait exactement la largeur de l'écran
(1280 pixels) : en largeur, la vue ne défile pas ; en hauteur (60 tuiles = 960 pixels), elle suit le joueur.

**À montrer à l'oral.** `cameraAxe` (fonction `static` de `camera.c`) : trois cas en quinze lignes.

### 3.13 Module entrees

**Rôle.** Traduire les événements Allegro (clavier, souris, manette) en **actions abstraites** rangées dans
un tableau d'états : les autres modules ne lisent que ce tableau.

**Document.** 3.6.4 (architecture des entrées : « les autres modules interrogent uniquement ce tableau »),
3.6.2 (tableau des contrôles), 3.6.3 (huit directions, normalisation, zone morte), 3.5.8 (contrôles du
duel), 3.6.1 (dernier périphérique utilisé), annexe 5.3 (énumération `Action`) ; P8, P9, P13, P22, P40,
P41.

**Types.**

- `Action` : les 9 actions de l'annexe 5.3 (`ACT_HAUT` … `ACT_PAUSE`), plus `ACT_RAPIDE_PRECEDENT`,
  `ACT_RAPIDE_SUIVANT`, `ACT_RAPIDE_1` à `ACT_RAPIDE_5` (sélection rapide) et `ACT_DUEL_PIERRE`,
  `ACT_DUEL_FEUILLE`, `ACT_DUEL_CISEAUX` (choix direct en duel) ; `NB_ACTIONS` en dernier.
- `Peripherique` : `PERIPH_CLAVIER` ou `PERIPH_MANETTE`.
- `EtatEntrees` : **le tableau d'états**. Partie lue par les autres modules : `maintenue[a]` (1 tant que
  l'action est tenue), `appuyee[a]` (1 si elle vient d'être déclenchée depuis la fin du tour précédent),
  `axeX`, `axeY` (le déplacement demandé), la souris (`sourisX`, `sourisY`, `sourisClic`, `sourisBougee`),
  `dernierPeripherique`. Partie interne : nombre de touches tenues par action, boutons tenus, valeurs brutes
  du stick gauche et de la croix.
- Constantes `MANETTE_STICK_*` et `MANETTE_BOUTON_*` : la disposition d'une manette Xbox, mesurée.

**Fonctions.** `entreesInitialiser`, `entreesTraiterEvenement`, `entreesPreparerTour`, `entreesFinTour`,
`entreesRelacherTout`, `entreesNomAide`.

- **`entreesTraiterEvenement(e, evenement)`** : appelée pour chaque événement. Une touche ou un bouton peut
  commander une ou deux actions (Échap commande `ACT_ANNULER` **et** `ACT_PAUSE` ; la touche 1 commande
  `ACT_RAPIDE_1` et `ACT_DUEL_PIERRE`). Le module compte les touches tenues par action : si Z et la flèche
  du haut sont tenues ensemble, `ACT_HAUT` reste tenue tant qu'il en reste une. `appuyee[a]` passe à 1 au
  moment où `maintenue[a]` passe de 0 à 1.
- **`entreesPreparerTour(e)`** : au début de chaque tour, calcule `axeX`, `axeY`. Au clavier, chaque axe
  vaut −1, 0 ou +1, et une diagonale est divisée par racine de 2 pour ne pas aller plus vite (3.6.3). Sinon
  le stick gauche : immobile sous 15 % d'inclinaison, sinon la valeur du stick, ramenée à une norme de 1
  au plus.
- `entreesFinTour` : remet `appuyee[]`, `sourisClic` et `sourisBougee` à 0.
- `entreesNomAide(e, action)` : le nom de la touche à afficher selon le dernier périphérique (« E » ou
  « A », « TAB » ou « Y »…).

**Lit et modifie.** Les événements reçus ; sa structure. Seul `entrees.c` sait quelle touche fait quoi :
ajouter un périphérique ne demande de modifier que ce fichier (3.6.4).

**Choix.** P13 : préfixe `ACT_` de l'annexe gardé, actions ajoutées. P8 : Échap commande à la fois annuler
et pause, et c'est le jeu qui décide par priorité (voir la partie 3.19). P9 (réponse de l'équipe) : en duel, X =
Pierre, Y = Feuille, B = Ciseaux, A = valider. P22 : sous la zone morte, immobile ; au-delà, vitesse =
inclinaison. P40 : Entrée valide partout, et le pavé numérique compte. P41 : molette vers le haut = objet
précédent. La croix directionnelle navigue dans les menus mais ne déplace pas le joueur (seul le stick
gauche le fait).

**À montrer à l'oral.** `entreesPreparerTour` : la normalisation de la diagonale et la zone morte, deux
règles du document en vingt lignes.

### 3.14 Module menus

**Rôle.** La logique du menu principal, du menu pause, de l'écran des contrôles, des options de volume et
de la confirmation avant de quitter une partie.

**Document.** 3.6.5 (menu pause : Reprendre, Contrôles, Options, Quitter vers le menu principal, avec
confirmation), 3.6.6 (volumes séparés de la musique et des effets).

**Types.** `EcranMenu` (`ECRAN_PRINCIPAL`, `ECRAN_PAUSE`, `ECRAN_CONTROLES`, `ECRAN_OPTIONS`,
`ECRAN_CONFIRMATION`), `ResultatMenu` (`MENU_RIEN`, `MENU_JOUER`, `MENU_REPRENDRE`, `MENU_QUITTER_PARTIE`,
`MENU_QUITTER_JEU`), `RectanglePixels`, `Menu` (écran courant, écran racine, sélection, deux volumes de 0 à
`VOLUME_MAX` = 10).

**Fonctions.** `menuInitialiser`, `menuOuvrir`, `menuNbEntrees`, `menuTitre`, `menuTexteEntree`,
`menuRectangleEntree`, `menuMettreAJour`.

- **`menuMettreAJour(m, e)`** : flèches haut et bas (en boucle), survol et clic de la souris, validation,
  retour. Il **rend une décision** (`ResultatMenu`) au lieu d'agir : c'est `jeu` qui lance la partie ou
  ferme la pause.
- `menuRectangleEntree` : la zone cliquable d'une entrée (480 × 56 pixels, la première à y = 300, puis
  tous les 72 pixels). L'affichage dessine les entrées **dans ces mêmes rectangles** : le clic tombe
  toujours là où le joueur voit l'entrée.

**Lit et modifie.** Sa structure et le tableau d'états des entrées (souris comprise).

**Choix.** Quitter depuis le menu principal ne demande pas de confirmation (aucune partie à perdre).
`RectanglePixels` ne s'appelle pas `Rectangle` à cause de `windows.h` (voir la partie 1.9).

**À montrer à l'oral.** `menuMettreAJour` et `menuRectangleEntree` : le même rectangle sert au clic et au
dessin.

### 3.15 Module duel

**Rôle.** Le pierre-feuille-ciseaux, sous forme de machine à états appelée une fois par tour.

**Document.** 3.5 en entier (3.5.3 déroulement et règle, 3.5.4 profils, 3.5.7 fuite et coup imposé,
3.5.9 machine à états), annexe 5.2 ; P7, P11, P14, P18, P27, P37, P38.

**Types.** `Coup` (`PIERRE` = 0, `FEUILLE` = 1, `CISEAUX` = 2), `EtatDuel` (`D_MISE`, `D_CHOIX`,
`D_REVELATION`, `D_RESOLUTION`, `D_FIN`), `PnjProfil` (`ALEATOIRE`, `BIAISE`, `REACTIF`), `TypeEnjeu`
(`ENJEU_ARGENT`, `ENJEU_OBJET`, `ENJEU_PASSAGE`, `ENJEU_TEMPS`), `Enjeu`, `IssueDuel` (`DUEL_EN_COURS`,
`DUEL_VICTOIRE`, `DUEL_DEFAITE`, `DUEL_FUITE`), et `Duel` : **la structure de l'annexe 5.2 champ pour
champ**, suivie des champs qui lui manquaient (`coupFavori`, `aDernierCoupJoueur`, `selection`,
`resultatManche`, `timerResultat`, `issue`). Les minuteurs sont comptés en tours (5 s × 60 = 300).

**Fonctions.** `resoudre`, `choisirCoupPnj`, `duelDemarrer`, `duelMettreAJour`, `duelMisePossible`,
`duelNomCoup`.

- **`resoudre(joueur, pnj)`** rend 0 (égalité), 1 (victoire du PNJ) ou 2 (victoire du joueur) avec
  `(pnj - joueur + 3) % 3`. Exemple : Feuille (1) contre Pierre (0) donne (0 − 1 + 3) % 3 = 2, victoire du
  joueur, comme dans le tableau du 3.5.3.
- **`choisirCoupPnj(d)`** tire le coup du PNJ avec `rand()` selon son profil : aléatoire (1/3 chacun) ;
  biaisé (le coup favori 50 % du temps, sinon l'un des deux autres à chances égales, donc 25 % chacun) ;
  réactif (60 % du temps le coup qui bat le dernier coup du joueur, `(dernier + 1) % 3`, sinon au hasard).
- **`duelMettreAJour(d, e)`** suit la figure 2 du document : `D_MISE` (accepter ou fuir) → `D_CHOIX` (5 s ;
  touches 1, 2, 3 ou X, Y, B pour choisir directement, ou gauche/droite puis valider ; à la fin du temps,
  un coup au hasard) → `D_REVELATION` (1 s) → `D_RESOLUTION` (1 s d'affichage du résultat, puis nouvelle
  manche ou fin) → `D_FIN`. Le coup du PNJ est tiré **au début de la manche** (passage en `D_CHOIX`), avant
  que le joueur ne choisisse : le PNJ ne lit pas le choix du joueur (3.5.3), sauf pour le coup imposé
  après 3 égalités (P11, `duelImposerCoupPnj`), qui sert seulement à éviter une nouvelle égalité.
- `duelMisePossible` : un duel d'argent n'est proposé que si le joueur a au moins la mise (3.5.5).

**Lit et modifie.** Sa structure et le tableau d'états des entrées. Il ne touche **ni à l'inventaire ni au
compte à rebours** : il expose son `issue`, et `jeu` applique les gains et les malus.

**Choix.** P27 : le document se contredit (la formule de l'annexe donne l'inverse du tableau) ; le tableau
fait foi, d'où `pnj - joueur` au lieu de `joueur - pnj`, et la convention de retour de l'annexe est gardée.
P7 : profil biaisé à 50 / 25 / 25 comme le tableau (l'annexe donnait environ 67 / 17 / 17), d'où le champ
`coupFavori` ajouté. P37 : réactif lu à la lettre (les 40 % de hasard peuvent retomber sur le coup gagnant,
soit environ 73 % au total). P11 : après 3 égalités de suite, au moment où le joueur joue, le coup du PNJ
est remplacé par l'un des deux coups **différents** du sien, à chances égales : la manche ne peut plus être
nulle. P18 : résultat affiché 1 s. P38 : un duel joué vite dure environ 4 s (les durées n'ont pas été
allongées). P14 : le malus de 15 s est un quatrième type d'enjeu, pas une règle de toutes les défaites.

**À montrer à l'oral.** `resoudre` (une formule au lieu de neuf `if`, et la contradiction du document qu'on
a repérée), puis `choisirCoupPnj`.

### 3.16 Module pnj

**Rôle.** Les personnages non joueurs : leurs données (lues dans `pnj.txt`) et leur état pendant la partie
(qui bloque, qui défie, qui est « neutre »).

**Document.** 3.4.3 (types de PNJ, au plus 3 phrases d'affilée, stock à prix fixes), 3.5.2 (défi
volontaire et imposé, rayon de 4 tuiles, neutre 60 s), 3.5.5 (enjeux), 3.2.1 (carte confiée à un PNJ) ;
P12, P19, P23, P42, P43, P44.

**Fichiers.** `pnj.c` (l'état), `pnj_fichiers.c` (le seul fichier qui connaît le format de `pnj.txt`).

**Types.** `TypePnj` (`PNJ_PASSANT`, `PNJ_COMMERCANT`, `PNJ_INFORMATEUR`, `PNJ_DONNEUR_MISSION`,
`PNJ_DUELLISTE`, `PNJ_RIVAL`), `Condition` (`CONDITION_AUCUNE`, `CONDITION_PAYER`, `CONDITION_MISSION`,
`CONDITION_DUEL`), `TypeMission` (`MISSION_AUCUNE`, `MISSION_LIVRER`, `MISSION_RETROUVER`), `EtatMission`,
`Article` (objet, prix, stock), et `Pnj` : identité et tuile, jusqu'à 3 phrases, articles (6 au plus),
indice et sa condition, mission, duel (profil, coup favori, enjeu, `bourse`, `tempsNeutre`, `aEteVaincu`,
`passageLibere`, `joueurDansRayon`), carte confiée et sa condition. Un PNJ ne se déplace pas : il occupe une
tuile.

**Fonctions.**

- Chargement (`pnj_fichiers.c`) : `pnjLireTexte`, `pnjCharger`, `pnjLiberer`.
- État (`pnj.c`) : `pnjIndice`, `pnjMettreAJour` (fait vieillir le délai neutre), `pnjEstNeutre`,
  `pnjBloque`, `pnjObstacles`, `pnjMarquerVaincu`, `pnjPeutMiser`, `pnjRivalQuiDefie`.

Les essentielles :

- **`pnjLireTexte(texte, monde, nbPnj, …)`** lit les blocs `pnj … fin` (format en partie 4.3) et vérifie tout :
  identifiant unique, nom, type et position obligatoires, tuile franchissable à pied et libre, au plus
  3 phrases, « vend » réservé aux commerçants, destinataire d'une livraison existant, etc. La première
  erreur arrête la lecture avec « ligne N : cause ».
- **`pnjRivalQuiDefie(pnjs, nbPnj, section, x, y)`** (défi imposé, 3.5.2) : un rival non neutre et qui a
  encore de quoi miser défie le joueur **à l'instant où il entre** dans son rayon de 4 tuiles (il n'y était
  pas au tour précédent : champ `joueurDansRayon`).
- `pnjMarquerVaincu` : neutre 60 s ; enjeu passage → le rival ne bloque plus ; enjeu argent → la bourse
  diminue de la mise ; enjeu objet → l'objet ne se gagne plus.

**Lit et modifie.** `pnj.txt` (seulement `pnj_fichiers.c`), le tableau des PNJ ; il lit la carte pour
vérifier les positions.

**Choix.** P19 : le format du fichier. P12 (réponse de l'équipe) : chaque PNJ a une **bourse** limitée ;
quand elle ne couvre plus la mise, il ne mise plus (`pnjPeutMiser`), ce qui borne l'argent du niveau
(3.4.4). P23 : après une fuite ou une défaite, un rival ne redéfie que si le joueur sort de son rayon puis
y revient, sinon le défi recommencerait à chaque tour. P42 : un indice peut être donné sans contrepartie.
P43 : « Défier » est proposé à tout PNJ qui a un profil de duel (pas seulement le duelliste),
s'il peut miser, n'est pas neutre et si le joueur peut suivre la mise (voir la partie 3.17). P44 : la portée
de 1,5 tuile vaut pour tout PNJ qui peut dueller.

**À montrer à l'oral.** `pnjRivalQuiDefie` : le défi au « front montant » (entrée dans le rayon), même idée
que `appuyee[]` pour les touches.

### 3.17 Module dialogue

**Rôle.** La conversation avec un PNJ, sous forme de machine à états : phrases, choix, achats, ventes,
indices, missions et remise de la carte.

**Document.** 3.4.3 (boîte de texte, choix au clavier ou à la croix, au plus 3 phrases sans choix, achats
impossibles sans argent ou inventaire plein), 3.2.1 (indices et carte contre argent, mission ou duel),
3.2.2 (missions) ; P17, P42, P43.

**Types.** `EtatDialogue` (`DLG_FERME`, `DLG_PHRASES`, `DLG_CHOIX`, `DLG_ACHAT`, `DLG_VENTE`, `DLG_MESSAGE`),
`ChoixDialogue` (`CHOIX_ACHETER`, `CHOIX_VENDRE`, `CHOIX_INDICE`, `CHOIX_MISSION`, `CHOIX_RENDRE`,
`CHOIX_LIVRER`, `CHOIX_CARTE`, `CHOIX_DEFIER`, `CHOIX_PARTIR`), `EvenementDialogue` (`DLG_RIEN`,
`DLG_TERMINE`, `DLG_DUEL`), `Dialogue` (état, PNJ, phrase affichée, choix proposés, sélections, message).

**Fonctions.** `dialogueInitialiser`, `dialogueMessageEstRefus`, `dialogueOuvrir`, `dialogueMettreAJour`,
`dialogueTexteChoix`, `dialogueNbLignes`, `dialogueTexteLigne`.

- **`dialogueMettreAJour(d, pnjs, nbPnj, inv, journal, e)`** : un tour de la machine. La touche
  d'interaction fait avancer les phrases ; après la dernière, les choix sont calculés
  (`dialogueCalculerChoix`, fonction `static`) d'après l'état du PNJ et du sac (« Demander un indice »
  seulement si l'indice n'a pas encore été donné ; la mission seulement si elle n'est pas commencée ;
  « Rendre l'objet » seulement si la mission est en cours et l'objet dans le sac ; « Défier » seulement si
  le PNJ peut miser, n'est pas neutre et si le joueur peut suivre la mise), et « Partir » toujours en
  dernier. Certains choix restent proposés même s'ils finiront sur un refus : « Acheter » apparaît dès que
  le commerçant a au moins un article, même épuisé (« Rupture de stock. ») ; « Vendre » apparaît toujours
  chez un commerçant, même si le sac n'a rien à vendre (la liste n'a alors que « Retour ») ; l'indice ou la
  carte payants sont proposés même sans l'argent (« Il te manque 3 pièces. »). Le choix appliqué modifie
  l'inventaire, le journal et le PNJ, puis un message s'affiche (`DLG_MESSAGE`).
- Le dialogue **ne lance pas le duel** : il se ferme et rend `DLG_DUEL`, et c'est `jeu` qui démarre le duel.
- `dialogueTexteLigne` : le texte d'une ligne d'achat (« Plan - 6 pièces (reste 2) ») ou de vente.

**Lit et modifie.** Le dialogue, le PNJ (stock, indice donné, mission, carte), l'inventaire et le journal.
Il ne connaît pas le compte à rebours, qui continue pendant la conversation (3.4.3).

**Choix.** P17 : un choix « Vendre » chez les commerçants (la revente est une source d'argent en 3.2.2).
Les messages accordent « pièce » au singulier et au pluriel ; le PNJ tutoie (« Il te manque 3 pièces. »).

**À montrer à l'oral.** `dialogueCalculerChoix` : la liste des choix n'est jamais écrite à l'avance, elle se
recalcule après chaque action (`dialogueRevenirAuxChoix`) ; une mission rendue ou un indice donné disparaît
donc de la liste, et s'il ne reste que « Partir », le dialogue se ferme. Les choix commerciaux et payants,
eux, sont proposés sans regarder le stock ni l'argent : c'est l'action elle-même qui refuse, avec un
message (`dialogueMessageEstRefus` reconnaît ces refus).

### 3.18 Module interactions

**Rôle.** La touche d'interaction unique : trouver ce que le joueur vise, écrire la bulle d'invite, et
appliquer la fouille et le ramassage.

**Document.** 3.4.1 (à moins de 1 tuile et dans la direction du regard, le plus proche est choisi, bulle
« E : Fouiller », fouille de 2 s, élément marqué vide), 3.5.2 (1,5 tuile pour défier), 3.6.1 ; P24, P25,
P44, P48.

**Types.** `TypeCible` (`CIBLE_AUCUNE`, `CIBLE_ELEMENT`, `CIBLE_PNJ`), `Verbe` (`VERBE_AUCUN`,
`VERBE_FOUILLER`, `VERBE_RAMASSER`, `VERBE_LOUER`, `VERBE_ENTRER`, `VERBE_PARLER`), `Cible`, `Fouille`,
`CodeRecolte` (`RECOLTE_RIEN`, `RECOLTE_OK`, `RECOLTE_INVENTAIRE_PLEIN`), `Recolte`.

**Fonctions.** `interactionsChercherCible`, `interactionsTexteVerbe`, `interactionsTexteInvite`,
`fouilleInitialiser`, `fouilleCommencer`, `fouilleMettreAJour`, `interactionsRecolter`,
`interactionsTexteRecolte`.

- **`interactionsChercherCible(j, section, pnjs, nbPnj)`** : parmi les éléments actifs et les PNJ de la
  section, garde ceux qui sont à portée (distance du centre du joueur au **point le plus proche** de la
  tuile : moins de 1 tuile, ou 1,5 pour un PNJ qui peut dueller) et **regardés** (produit scalaire entre la
  direction du regard et le vecteur vers la tuile, une fois normé, d'au moins 0,5, c'est-à-dire un angle
  d'au plus 60° de chaque côté). Le plus proche gagne ; à égalité, le mieux en face, puis un élément avant
  un PNJ, puis le plus petit indice.
- `interactionsRecolter(element, inv)` : donne le contenu d'une fouille ou d'un objet au sol. Les pièces
  vont à l'argent ; un objet passe par `inventaireAjouter` ; s'il ne tient pas, il reste dans l'élément,
  qui reste à fouiller.
- `interactionsTexteInvite` : « E : Fouiller » au clavier, « A : Fouiller » à la manette.

**Lit et modifie.** Il lit les champs du joueur et des PNJ (sans appeler `joueur.c` ni `pnj.c`) ; il modifie
l'élément récolté et l'inventaire.

**Choix.** P25 et P48 : « le regarde » = un cône de 60° de part et d'autre du regard (`COSINUS_REGARD` =
0,5 = cos 60°). P24 : pendant les 2 s de fouille, le joueur est immobile et la fouille ne s'annule pas. P44 :
la portée de 1,5 tuile s'applique à tout PNJ qui peut dueller, même neutre.

**À montrer à l'oral.** `interactionsChercherCible` : distance, produit scalaire et critères de
départage, une application directe de la géométrie du lycée.

### 3.19 Module jeu

**Rôle.** L'état complet d'une partie et la machine à états qui relie tous les modules ; c'est la seule
porte d'entrée de la logique (`jeuMettreAJour`).

**Document.** 3.1.4 (victoire, accès refusé, défaite), 3.1.5 (le temps continue partout sauf en pause),
3.1.6, 3.4.1, 3.4.2 (barre rapide, inventaire complet), 3.4.3 (objets utilisés), 3.5.5 à 3.5.7 (issue d'un
duel, fuite, pause pendant le duel), 3.5.6 (manche terminée avant la défaite), 3.6.5 (pause) ; P8, P28,
P29, P30, P31, P32, P33, P34.

**Fichiers.**

- `jeu.c` : chargement des données, le tour (temps, défaite, aiguillage) et les sons déduits.
- `jeu_exploration.c` : l'état `JEU_EXPLORATION`, étape par étape.
- `jeu_etats.c` : tous les autres états (menu, présentation, pause, fin de partie, porte, inventaire,
  dialogue, duel).
- `jeu_interne.h` (en-tête privé) : les fonctions partagées entre ces trois fichiers et
  `JEU_TOLERANCE_DUREE_S` (une durée restante d'au plus un milliardième de seconde compte pour écoulée).

**Types.** `EtatJeu` (voir la partie 1.4), `Son` (les 18 sons que le jeu peut demander, de `SON_ALERTE` à
`SON_DEFAITE`), `Jeu` : état et état avant la pause, dossier des données, monde et PNJ, joueur,
inventaire, emplacement rapide actif, compte à rebours, journal, menu, dialogue, duel et PNJ affronté,
fouille, cible, mini-carte, route du plan (`chemin`, `MAX_CHEMIN` = 4 096 tuiles), fondu de porte, message,
curseur et confirmation de l'inventaire, `dansZoneEcole`, et le tableau `sons`.

**Fonctions publiques** (`jeu.h`) : `jeuInitialiser`, `jeuLiberer`, `jeuNouvellePartie`,
`jeuAfficherMessage`, `jeuDoitQuitter`, `jeuMettreAJour`.
**Fonctions privées partagées** (`jeu_interne.h`) : `jeuPartieEnCours`, `jeuOuvrirPause`,
`jeuAccordPieces` (dans `jeu.c`) ; `jeuMajExploration` (dans `jeu_exploration.c`) ; `jeuLancerDuel`,
`jeuMajMenu`, `jeuMajPresentation`, `jeuMajInventaire`, `jeuMajDialogue`, `jeuMajDuel`, `jeuMajPorte`,
`jeuMajPause`, `jeuMajFinDePartie` (dans `jeu_etats.c`).

**`jeuMettreAJour(jeu, e)`** : voir la partie 1.4. Son contrat, dans `jeu.h`, décrit tout ce que fait un tour ; c'est
le meilleur résumé des règles du jeu.

**`jeuMajExploration(jeu, e)`**, dans l'ordre :

1. la pause d'abord (`ACT_PAUSE`), même pendant une fouille ;
2. fouille en cours : on ne fait qu'avancer la fouille (`jeuExplorerFouille`), le joueur ne bouge pas ;
3. barre rapide (touches 1 à 5, molette, LB/RB) ;
4. mini-carte (M) ; inventaire (TAB) — l'ouvrir arrête le tour ;
5. déplacement (`jeuExplorerDeplacer` : `joueurDeplacer` avec les PNJ de la section comme obstacles) ;
6. entrée de l'ECE (`jeuExplorerEcole`) : seulement au tour où le joueur **entre** dans la zone ; avec la
   carte, victoire ; sans, « Accès refusé, il vous faut votre carte » et la partie continue (3.1.4) ;
7. défi imposé d'un rival (`jeuExplorerDefi`) ;
8. cible (`interactionsChercherCible`) et, si la touche d'interaction vient d'être appuyée,
   `jeuExplorerInteragir` : fouiller, ramasser, louer (`jeuLouer`), entrer (`jeuEntrerPorte`), parler ; sans
   cible, utiliser l'objet actif de la barre rapide (`jeuUtiliserObjetActif` : boisson, plan, indice) ;
9. route du plan (`jeuExplorerRoute`) : raccourcie sans calcul quand le joueur avance sur la tuile
   suivante, recalculée au plus une fois par seconde quand il s'en écarte, et tout de suite quand le plan
   vient d'être utilisé ou quand il monte à vélo ou en descend (la route n'est pas la même).

**Les autres états** (`jeu_etats.c`) : `jeuMajPorte` (fondu de 0,3 s ; le joueur est déplacé à la moitié) ;
`jeuMajInventaire` (curseur dans la grille puis la barre, confirmation avant de jeter, P28) ;
`jeuMajDialogue` (appelle `dialogueMettreAJour` ; `DLG_DUEL` → `jeuLancerDuel`) ; `jeuMajDuel` (appelle
`duelMettreAJour`, puis à `D_FIN` applique l'issue : `jeuDuelGagne`, `jeuDuelPerdu`, ou 5 s perdues pour une
fuite) ; `jeuMajMenu`, `jeuMajPause`, `jeuMajPresentation`, `jeuMajFinDePartie`.

**Lit et modifie.** Toute la structure `Jeu`, par les fonctions des autres modules. Il n'appelle jamais
Allegro et ne dessine rien.

**Choix.** P8 (Échap) : Échap commande à la fois `ACT_ANNULER` et `ACT_PAUSE`. Chaque état traite d'abord
l'annulation : dans l'inventaire et le dialogue, Échap ferme ou revient en arrière (il annule la
confirmation « Jeter ? », il quitte la liste d'achat pour revenir aux choix) ; à l'étape de la mise d'un
duel, Échap fait fuir. La pause ne s'ouvre que s'il n'y avait rien à annuler (exploration, ou duel après la mise), ou par le
bouton Start ; Retour arrière et le bouton B n'ouvrent jamais la pause. P30 : un objet gagné en duel qui ne
tient pas dans l'inventaire n'est pas reçu, et le message le dit. P29 et P33 : sans cible, la touche
d'interaction utilise l'objet actif s'il est utilisable (boisson, plan, indice). P31 : la mini-carte est une
incrustation qu'on affiche ou masque, le jeu continue. P32 : l'écran de présentation se ferme avec la touche
d'interaction, et c'est là que le décompte démarre (`tempsDemarrer`). P34 : la route du plan va de la tuile
du joueur à l'entrée de l'ECE.

**À montrer à l'oral.** `jeuMettreAJour` et la photo du tour (`jeuPhotographier` puis `jeuDeduireSons`) :
les sons sont déduits de ce qui a changé, au lieu d'être demandés à vingt endroits du code.

### 3.20 Module son

**Rôle.** Jouer les effets sonores et la musique de fond que le jeu demande, au volume des options.

**Document.** 3.1.5 (signal sonore chaque seconde sous 10 s), 3.6.6 (volumes de la musique et des effets
réglés séparément).

**Type.** `Sons` : `disponible` (0 si l'audio n'a pas pu s'installer), un `ALLEGRO_SAMPLE` par son, la
musique, la voix qui la joue en boucle, et la position où reprendre la musique après une pause.

**Fonctions.** `sonNomFichier`, `sonCharger`, `sonJouerTour`, `sonLiberer`.

- `sonCharger(s, dossier)` : installe l'audio d'Allegro, **fabrique en mémoire** le signal d'alerte (une
  sinusoïde de 880 Hz pendant 0,12 s dont le volume décroît jusqu'à 0, pour éviter un claquement), puis lit
  `sons/<nom>.wav` pour chaque son et `sons/musique.wav`.
- **`sonJouerTour(s, jeu)`** : joue une fois chaque son dont `jeu->sons[k]` vaut 1, au volume
  `volumeEffets / VOLUME_MAX` ; fait jouer la musique en boucle pendant la partie, la suspend en pause (en
  mémorisant sa position, car Allegro remet une voix arrêtée au début) et l'arrête dans les menus et les
  écrans de fin.

**Lit et modifie.** Il lit `jeu` (en `const`) et ne décide de rien. Sans carte son ou sans fichier, le jeu
reste jouable : un fichier absent rend seulement ce son muet.

**À montrer à l'oral.** `sonJouerTour` : la séparation « la logique demande, le son joue » en pratique.

### 3.21 Module affichage

**Rôle.** Dessiner une image complète du jeu à partir de la structure `Jeu`, sans jamais la modifier.

**Document.** 3.4.1 (bulle d'invite, fondu de porte), 3.4.2 (barre rapide en bas, emplacement actif entouré,
compteur de pièces permanent, inventaire complet), 3.4.3 (boîte de dialogue en bas avec le nom du PNJ),
3.5.10 (affichage du duel : carte assombrie, portraits, icônes, score en pastilles, jauge), 3.1.5 (horloge
MM:SS rouge et clignotante), 3.6.1 et 3.6.6 (aides selon le périphérique, textes lisibles à 1280 × 720) ;
P3, P31, P55.

**Fichiers.**

- `affichage.c` : chargement des planches et de la police, outils de texte, formes communes, et
  `affichageDessiner` qui choisit quoi dessiner selon l'état.
- `affichage_monde.c` : la ville (sols, toits, décors, objets, PNJ, joueur), la bulle d'invite et les places
  à l'écran du joueur et de la mini-carte.
- `affichage_hud.c` : l'habillage (horloge, pièces, barre rapide, message, ligne d'aide) et la mini-carte.
- `affichage_ecrans.c` : les écrans propres à un état (inventaire et sa grille, dialogue, duel, menus,
  présentation, victoire et défaite, fondu).
- `affichage_interne.h` et `affichage_zones.h` (en-têtes privés) : constantes de mise en page, palette de
  couleurs, et les fonctions partagées entre ces quatre fichiers.

**Types.** `Ressources` (la police et les cinq planches : `tuiles`, `decors`, `personnages`, `objets`,
`duel`) ; privés : `ZoneTexte` (une zone où écrire un texte sur plusieurs lignes), `AideTouche` (une touche et
son libellé dans une ligne d'aide), `RectangleEcran`, `BoiteMessage`.

**Fonctions publiques** (`affichage.h`) : `affichageCharger`, `affichageLiberer`, `affichageDessiner`.

**Fonctions privées** (`affichage_interne.h` et `affichage_zones.h`) :

- dans `affichage.c` : `affichageDessinerCase`, `affichageDessinerIcone`, `affichageDessinerPnj` (planches) ;
  `affichageEchelle`, `affichageTexte`, `affichageLargeurTexte`, `affichageHauteurLigne`, `affichagePasLigne`,
  `affichageTexteZone`, `affichageNbLignes`, `affichageLigneAide`, `affichageChampTexte` (texte) ;
  `affichageVoile`, `affichageCadre`, `affichagePlaceLibre` (formes) ;
- dans `affichage_monde.c` : `affichageCouleurSol`, `affichageDessinerVille`, `affichageDessinerInvite`,
  `affichagePlaceJoueur`, `affichageSeRecouvrent`, `affichageRectangleMiniCarte` ;
- dans `affichage_hud.c` : `affichageDessinerHabillage`, `affichageDessinerMiniCarte`,
  `affichageCaseRapide`, `affichageDessinerObjet`, `affichageBoiteMessage` ;
- dans `affichage_ecrans.c` : `affichageCaseGrille`, `affichageDessinerInventaire`,
  `affichageDessinerCurseurRapide`, `affichageDessinerDialogue`, `affichageDessinerDuel`,
  `affichageDessinerMenu`, `affichageDessinerPresentation`, `affichageDessinerFin`, `affichageDessinerFondu`.

**`affichageDessiner(r, jeu, e)`**, dans l'ordre : fond ; la ville (dans tous les états de partie, la pause
et les fins, mais pas au menu ni à la présentation) ; l'écran propre à l'état (inventaire, dialogue, duel,
fondu, menu, présentation, fin) ; l'habillage et la mini-carte (pendant la partie et la pause) ; enfin la
bulle d'invite et la jauge de fouille en exploration, pour que rien ne les cache. La ville se dessine ligne
de tuiles par ligne de tuiles, de haut en bas : ce qui est plus bas à l'écran passe devant (un PNJ devant un
arbre placé au-dessus de lui).

**`affichageTexteZone(r, zone, couleur, texte)`** : écrit un texte sur plusieurs lignes dans une zone. Les
lignes sont coupées aux espaces ; un mot plus large que la zone est coupé entre deux caractères UTF-8 ; si
le texte ne tient pas en hauteur, la dernière ligne se termine par « ... ». C'est ce qui garantit qu'un
texte ne déborde jamais de sa boîte.

**Lit et modifie.** Il lit `jeu` (`const Jeu *`) et les entrées (pour les aides) ; il ne modifie que l'écran.
Il lit les planches PNG de `donnees/images/` au démarrage.

**Choix.** P3 : les images sont du pixel art fabriqué par un script (un point de dessin = 2 × 2 pixels).
P55 : tuiles de 16 pixels, personnages de 32. La police est celle intégrée à Allegro (8 × 8 pixels),
agrandie au moins deux fois par une transformation (`ECHELLE_TEXTE_MIN` = 2, soit des caractères de 16
pixels, 3.6.6). Elle contient les lettres accentuées mais pas l'apostrophe courbe ni les points de
suspension en un caractère : les textes n'utilisent que `'` et trois points. En exploration, la mini-carte
passe à gauche quand le joueur est dans la moitié droite de l'écran, pour ne pas le cacher
(`affichageRectangleMiniCarte`) ; dans les autres états (dialogue, inventaire, duel, porte, pause), elle
reste à droite, même si elle recouvre alors le joueur.

**À montrer à l'oral.** `affichageDessiner` (l'ordre des couches) et `affichageTexteZone` (aucun texte ne
déborde).

---

## 4. Les fichiers de données

Tous les fichiers texte sont en UTF-8. Dans `monde.txt`, `meta.txt` et `pnj.txt` : une instruction par
ligne, les lignes vides et celles qui commencent par `#` sont ignorées, les mots sont séparés par des
espaces. Les coordonnées sont **en tuiles** : `x` est la colonne (0 = première colonne à gauche), `y` la
ligne (0 = première ligne en haut) des grilles `sol.txt` et `decor.txt`. Dans un éditeur qui numérote à
partir de 1, la tuile (x, y) est donc à la ligne y + 1, colonne x + 1.

### 4.1 D'où vient le plan

Le plan est celui du vrai quartier de l'ECE Lyon (rue Bonnefoi, Lyon 3ᵉ), tiré des données
**OpenStreetMap**, sous **licence ODbL** (Open Database License), qui demande de citer la source. Il a été
converti une fois en fichiers texte par un script Python de préparation,
qui ne fait pas partie du programme C et n'est pas dans ce dossier. Le jeu n'utilise OpenStreetMap ni en ligne ni
à l'exécution. Le crédit « Plan : © les contributeurs d'OpenStreetMap » est affiché en bas de l'écran des
contrôles, depuis le menu principal (`CREDIT_PLAN`, dans `affichage_ecrans.c`).

Chiffres : une tuile représente 0,8 m ; à la demande de l'équipe (P58), le plan est le quart du quartier
autour de l'ECE : 320 × 480 tuiles (256 × 384 m), découpé en 4 × 8 = 32 sections de 80 × 60 tuiles nommées
`L<ligne>C<colonne>` (de `L00C00` à `L07C03`), plus une sous-section intérieure, l'épicerie (14 × 9 tuiles).
Le départ est dans `L00C03` (« Rue Chaponnay », à l'est de l'avenue Maréchal-de-Saxe), l'entrée de l'ECE
dans `L06C01` (« Rue Bonnefoi »).

### 4.2 Le plan : `monde.txt` et `sections/`

**`donnees/monde.txt`** déclare les sections et le départ :

```text
section L00C03 colonne=3 ligne=0 sud=L01C03 ouest=L00C02
titre L00C03 Rue Chaponnay
depart L00C03 70.5 15.5
section epicerie interieur
titre epicerie L'épicerie d'Hélène
```

- `section <nom> [interieur] [colonne=<n>] [ligne=<n>] [nord=<nom>] [sud=<nom>] [est=<nom>] [ouest=<nom>]` :
  le nom est aussi celui du dossier `sections/<nom>/` (sans espace ni accent, 31 octets au plus) ;
  `interieur` en fait une sous-section (vélo interdit) ; `colonne` et `ligne` la placent sur la
  mini-carte ; les voisins doivent être **réciproques** (si B est l'`est` de A, A doit être l'`ouest` de B).
- `titre <nom> <texte jusqu'au bout de la ligne>` : le nom affiché au joueur (mini-carte, indice).
- `depart <section> <x> <y>` : où apparaît le joueur (en tuiles, décimales permises ; 70.5 = centre de la
  tuile 70).
- Les voisins, un titre ou un départ peuvent citer une section déclarée plus bas. Une ligne ne dépasse
  pas 255 octets.

**`donnees/sections/<nom>/sol.txt`** : une grille, un caractère par tuile.

| Caractère | Sol | À pied | À vélo |
|---|---|---|---|
| espace | vide | non | non |
| `.` | trottoir | oui | oui (sauf en intérieur) |
| `,` | herbe (parc) | oui | oui (sauf en intérieur) |
| `=` | route | **non** | oui |
| `#` | passage piéton | oui | oui (sauf en intérieur) |
| `~` | eau (le quart du plan n'en a pas) | non | non |
| `_` | quai (le quart du plan n'en a pas) | oui | oui (sauf en intérieur) |
| `:` | sol intérieur | oui | non |

**`donnees/sections/<nom>/decor.txt`** : une grille **de mêmes dimensions**, un caractère par tuile.

| Caractère | Décor | Bloque ? | Remarque |
|---|---|---|---|
| `.` | rien | non | |
| `B` | bâtiment | oui | dessiné comme un toit |
| `A` | arbre | oui | |
| `O` | obstacle | oui | |
| `P` | poubelle | oui | fouillable |
| `N` | banc | oui | fouillable |
| `U` | buisson | oui | fouillable |
| `V` | station Vélo'v | oui | au prix par défaut (15) si `meta.txt` ne dit rien |
| `D` | porte | oui | exige une ligne `porte` dans `meta.txt` |
| `E` | entrée de l'ECE | **non** | y entrer avec la carte = victoire |

Toutes les lignes d'une grille ont la même longueur ; un caractère inconnu ou des lignes inégales
empêchent le chargement, avec un message qui dit où.

**Modifier `decor.txt` à la main : garder chaque image lisible.** Les images des décors débordent de leur
tuile vers le haut (arbre et station 32 pixels ; porte, entrée de l'ECE, banc, poubelle et buisson
16 pixels, point jaune des fouillables compris ; obstacle 12) et sur les côtés (station 16, arbre 12,
porte et entrée 8, banc 6, obstacle et buisson 4 ; poubelle 3, à droite seulement). Comme pour un PNJ
(partie 4.4), la caméra ne défile pas en largeur dans une section de 80 tuiles, et sa ligne 0 touche la
bande de l'horloge. Le plan livré suit donc ces règles, que le jeu ne vérifie pas (il charge tout ce qui
est bien formé) et qu'aucun banc de tests livré ne contrôle :

- **pas sur les lignes du haut** d'une section : lignes 0 à 2 pour un arbre ou une station, 0 et 1 pour
  une porte, l'entrée de l'ECE, un banc, une poubelle ou un buisson, ligne 0 pour un obstacle (il faut au
  moins 1 pixel vide entre l'image et la bande) ;
- **pas sur la colonne 0 ni sur la colonne 79** (sauf la poubelle, interdite seulement en colonne 79) :
  l'image sortirait de l'écran sur le côté ;
- **pas contre une station ou l'entrée de l'ECE** : au moins 1 pixel vide entre le rectangle qui englobe
  l'image et celui de la station ou de l'entrée, dans la même section ;
- **un arbre pas contre le point jaune d'un fouillable** (poubelle, banc, buisson) : même écart d'au
  moins 1 pixel ; c'est l'arbre qu'on déplace, le fouillable garde sa place (son contenu est dans
  `meta.txt`, à ses coordonnées).

Le 26/11, ces règles ont décalé 15 arbres et 2 bancs d'une ou deux tuiles par rapport au plan d'origine
(P58). Après une modification, lancer le jeu et regarder la section suffit pour voir une image coupée.

**`donnees/sections/<nom>/meta.txt`** (facultatif) : le contenu des éléments interactifs (3.4.1 : « le
contenu de chaque élément fouillable est défini dans le fichier de métadonnées de la section »).

```text
fouille <x> <y> pieces <n>                     la poubelle, le banc ou le buisson en (x, y) contient n pièces
fouille <x> <y> objet <IDENTIFIANT> <quantite>  ... contient un objet
fouille <x> <y> carte                          ... contient la carte étudiante
objet <x> <y> <IDENTIFIANT> <quantite>         un objet posé au sol (tuile franchissable à pied, sans élément)
porte <x> <y> <section> <xArrivee> <yArrivee>  la porte en (x, y) mène à cette section, à cette position
station <x> <y> <prix>                         prix de location de cette station
```

Exemple réel (`sections/L00C03/meta.txt`) : `fouille 19 6 pieces 2`. Les identifiants d'objets sont ceux
de `objets.c` : `PIECE_OBJET`, `TICKET`, `INDICE`, `CARTE`, `PLAN`, `BOISSON`, `COLIS`, `OBJET_PERDU`,
`BABIOLE`. Un élément fouillable sans ligne `fouille` est vide (« Il n'y a rien. »).

### 4.3 Les PNJ : `pnj.txt`

Un PNJ est un bloc qui commence par `pnj <identifiant>` et finit par `fin`. Les espaces en début de ligne
sont ignorés (on indente pour la lisibilité). Exemple réel :

```text
pnj dede
  nom Dédé
  type informateur
  position L00C03 40 9
  phrase Je vois tout passer, dans cette rue. Une carte d'étudiant ? Ah...
  phrase Pour 3 pièces, je te dis de quel côté elle est partie.
  indice Quelqu'un l'a ramassée hier, au sud, côté avenue Maréchal de Saxe.
  indice_condition payer 3
fin
```

| Instruction | Sens | Règle |
|---|---|---|
| `pnj <identifiant>` | ouvre le bloc | identifiant unique, sans espace, 31 octets au plus |
| `nom <texte>` | nom affiché dans la boîte de dialogue | **obligatoire**, 31 octets au plus |
| `type <passant\|commercant\|informateur\|mission\|duelliste\|rival>` | sorte de PNJ (3.4.3) | **obligatoire** |
| `position <section> <x> <y>` | sa tuile | **obligatoire** ; tuile franchissable à pied, pas déjà occupée par un autre PNJ ; dans une section aussi large que l'écran, ni sur la colonne 0, ni sur la dernière colonne, ni sur la ligne 0 (exigé par `test_lyon`, pas par le jeu : voir 4.4) |
| `phrase <texte>` | ce qu'il dit, dans l'ordre | 0 à 3 fois (3.4.3), 199 octets au plus chacune |
| `vend <OBJET> <prix> <stock>` | un article | commerçant seulement, 6 au plus |
| `indice <texte>` | l'indice qu'il donne | |
| `indice_condition <aucune \| payer <prix> \| mission \| duel>` | ce qu'il faut pour l'avoir | défaut : `aucune` ; `mission` exige une mission sur ce PNJ ; `duel` exige `duel` |
| `mission <livrer\|retrouver> <OBJET> <recompense> [<destinataire>]` | sa mission | l'objet doit être un objet de mission (`COLIS`, `OBJET_PERDU`) ; `livrer` exige l'identifiant d'un autre PNJ existant |
| `mission_texte <texte>` | la ligne écrite dans le journal | |
| `duel <aleatoire \| biaise <pierre\|feuille\|ciseaux> \| reactif>` | son profil de duel | **obligatoire** pour `duelliste` et `rival` |
| `enjeu <argent <n> \| objet <OBJET> \| passage \| temps>` | ce qui est en jeu | exige `duel` ; sans `enjeu`, l'enjeu est le temps |
| `bourse <n>` | total qu'il peut perdre en duels d'argent | exige un enjeu d'argent, au moins la mise ; défaut : la mise |
| `carte <payer <prix> \| duel>` | il détient la carte étudiante | `duel` exige `duel` |
| `fin` | ferme le bloc | |

Les nombres (prix, stock, récompense, mise) sont des entiers positifs ou nuls ; le banc `test_lyon` est
plus strict sur le nombre de PNJ, les récompenses, les mises et l'argent total (voir la partie 4.4). La
première erreur arrête le chargement et le message dit « ligne N : cause » (par exemple « ligne 12 : plus de 3 phrases
d'affilee »).

### 4.4 Ajouter un PNJ ou changer une phrase, pas à pas

**Où le jeu lit-il ?** Au lancement, le programme cherche d'abord un dossier `donnees` à côté de
l'exécutable, puis dans le dossier courant (`mainChoisirDossier`). Le `CMakeLists.txt` **recopie**
`donnees/` à côté de l'exécutable à chaque construction du jeu (cible `bts_donnees`, dont dépend
`backtoschool`), même si rien n'est à recompiler : tout fichier qui manque dans la copie, ou dont la date
ou la taille y diffère, est recopié. C'est cette copie qui est lue. Après avoir modifié `pnj.txt`, il
suffit donc de relancer la construction (Build) avant de lancer le jeu.

**Changer une phrase.** Dans `donnees/pnj.txt`, modifiez le texte après le mot `phrase` (tout ce qui suit,
jusqu'au bout de la ligne, est la phrase). Restez sur une seule ligne, gardez au plus 3 phrases par PNJ et
199 octets par phrase (une lettre accentuée compte pour 2 octets). Le jeu accepte ces textes ; la boîte de
dialogue les coupe en lignes et termine par « ... » ce qui ne tiendrait pas. Le banc `test_lyon` est plus
exigeant que le jeu ; sur les textes des PNJ, il vérifie :

- qu'un PNJ dit **au moins 1 phrase** et **au plus 3 textes, l'indice compris** (un PNJ qui a un indice a
  donc au plus 2 phrases) ;
- que chaque texte (phrase, indice, ligne de mission) tient en **70 caractères** ;
- qu'il n'utilise que des **caractères de la police** : lettres accentuées françaises, apostrophe droite
  `'`, trois points `...` ; ni apostrophe courbe, ni tiret long, ni points de suspension en un seul
  caractère ;
- que les phrases de **Lucette** gardent son conseil pour trouver un vélo : les 6 expressions de
  `CONSEIL_VELO` (« à l'ouest rue Chaponnay », « au sud avenue Maréchal de Saxe », « plus bas, à l'ouest de
  l'avenue », « passages piétons », « Maxime », « rue Bonnefoi ») ; chaque direction y est collée à sa rue,
  pour qu'une direction fausse ne passe pas grâce à une autre phrase. Cette route est
  vérifiée sur le vrai plan (les titres de mini-carte que traverse `mondeChercherChemin` du départ à la
  station Saxe / Moncey). Lucette ne nomme pas la section de la station (« Rue Pierre Corneille » sur la
  mini-carte) : la vraie rue Pierre Corneille est à une cinquantaine de mètres de la station.

La phrase est relue à chaque clic sur « Jouer ». Après un changement, relancez les tests (voir LISEZMOI.md,
partie « Les tests »).

**Ajouter un PNJ.**

1. Choisissez une tuile : ouvrez `donnees/sections/<section>/sol.txt` et `decor.txt`, et prenez une tuile
   dont le sol est `.`, `,`, `_`, `#` (ou `:` dans l'épicerie) et dont le décor est `.`. Notez sa colonne x
   et sa ligne y, comptées à partir de 0. Évitez une rue étroite : le PNJ bloque sa tuile. Dans une
   section aussi large que l'écran (les 32 sections du plan font 80 tuiles de 16 pixels, soit 1280 pixels,
   la largeur de la fenêtre), ne prenez ni la colonne 0, ni la dernière colonne (79), ni la ligne 0 : la
   caméra ne sort jamais d'une telle section (`camera.h`), si bien que ses colonnes extrêmes touchent les
   bords de l'écran, et sa ligne 0 la bande de l'horloge en haut de l'écran (`MARGE_HAUT_VUE`, partie 3.12) ;
   or l'image d'un PNJ déborde de sa tuile de 2 à 4 pixels sur les côtés et de 14 pixels vers le haut :
   elle y serait coupée, ou passerait sous la bande.
   Le jeu accepte une telle tuile, mais `test_lyon` la refuse (`testPnjLoinDesBords`) ; la dernière ligne
   est permise (l'image ne déborde pas vers le bas). L'épicerie, plus étroite que l'écran, n'est pas
   concernée.
2. Ajoutez un bloc à la fin de `donnees/pnj.txt`, par exemple :

   ```text
   pnj gaston
     nom Gaston
     type passant
     position L00C03 76 13
     phrase Belle journée pour aller en cours, non ?
   fin
   ```

   (La tuile (76, 13) de `L00C03` est un trottoir de la rue Chaponnay, à six tuiles à l'est du départ, à
   l'opposé du chemin de l'ECE : ce bloc exact a été essayé à la fin du vrai `pnj.txt` ; le chargement
   l'accepte, et `test_lyon` comme `test_robot` passent encore avec ce PNJ en plus.)
3. Lancez le jeu. Si le bloc est faux (tuile infranchissable, identifiant déjà pris, mot inconnu), le jeu
   ne démarre pas et écrit sur la sortie d'erreur la ligne fautive et la cause, par exemple « ligne 131 :
   la tuile (60, 5) de L00C03 n'est pas franchissable a pied ». Le numéro compte les lignes depuis le début
   de `pnj.txt` (qui en a 126 aujourd'hui), pas depuis le début du bloc : 131 est la ligne `position` du bloc
   ci-dessus s'il suit une ligne vide après la dernière ligne du fichier. Sinon, cliquez sur « Jouer » : le PNJ est là.
4. Relancez les tests (voir LISEZMOI.md, partie « Les tests ») : `test_lyon` et `test_robot` jouent sur le vrai
   contenu ; un PNJ posé sur le trajet du robot ou une nouvelle carte étudiante (la carte doit être chez un
   seul PNJ) les fera échouer. `test_lyon` impose aussi des bornes que le jeu, lui, n'impose pas
   (`testEcoleEtTypes` et `testArgent`) :
   - **au plus 12 PNJ** : `pnj.txt` en compte déjà 11, on ne peut donc en ajouter **qu'un** sans modifier
     ce banc ;
   - une **récompense de mission de 5 à 8 pièces** (`mission livrer COLIS 10 ...` le fait échouer) ;
   - une **mise de 3 à 5 pièces** pour un `duelliste` dont l'enjeu est de l'argent ;
   - un **argent total gagnable de 35 à 40 pièces** (fouilles, reventes, pièces au sol, récompenses de
     mission et bourses des duels d'argent), et assez d'argent sans aucun duel pour payer le vélo, la
     carte et l'indice payant le plus cher ;
   - au moins 2 passants, 1 commerçant, 2 informateurs, 2 donneurs de mission, 2 duellistes et 1 rival
     (à garder en tête si l'on retire un PNJ).

   Un passant comme Gaston respecte toutes ces bornes : il est le douzième et dernier PNJ permis.

**Attention.** L'en-tête de `pnj.txt` et les blocs encadrés par « # >>> bloc ecrit par le script de
preparation du contenu (non livre) » et « # <<< fin du bloc du script de preparation » dans `monde.txt` et
les `meta.txt` disent que ces fichiers ont été écrits par un script de préparation, qui n'est pas dans ce
dossier. On peut les modifier à la main sans crainte ; si ce script était relancé un jour, il réécrirait
ces fichiers et effacerait les modifications faites à la main.

### 4.5 Les images : `images/` et `planches.txt`

Cinq planches PNG, découpées en cases carrées : `tuiles.png` (cases de 16 pixels : une colonne par
`TypeSol`, 4 variantes, toits et bords de toit, tapis de l'ECE), `decors.png` (cases de 48 pixels : une
colonne par `TypeDecor`, une ligne pour les décors déjà fouillés), `personnages.png` (cases de 32 pixels : le
joueur à pied et à vélo, une colonne par direction et par pose ; les PNJ, une colonne par `TypePnj`),
`objets.png` (une case par `TypeObjet`), `duel.png` (pierre, feuille, ciseaux).

`images/planches.txt` **décrit** cette disposition pour un humain : le programme ne le lit pas. Ce sont les
constantes d'`affichage.h` et d'`affichage_interne.h` qui disent où est chaque dessin. `affichageCharger`
refuse une planche absente ou plus petite que prévu, et le jeu ne démarre pas. Les planches ont été
fabriquées par un script de préparation, qui n'est pas dans ce dossier : pour changer un dessin, on modifie
directement la planche PNG, sans changer la taille des cases.

### 4.6 Les sons : `sons/`

Dix-huit fichiers WAV (mono, 16 bits, 22 050 Hz) : `musique.wav` (la boucle de fond) et un fichier par son
de l'énumération `Son`, sauf `SON_ALERTE` qui est fabriqué en mémoire : `curseur`, `valider`, `annuler`,
`piece`, `objet`, `achat`, `refus`, `fouille`, `velo`, `porte`, `dialogue`, `duel_debut`, `duel_gagne`,
`duel_perdu`, `duel_egalite`, `victoire`, `defaite`. Les noms sont dans le tableau `NOMS_FICHIERS` de
`son.c`, dans l'ordre de l'énumération ; `sons/sons.txt` les décrit, mais le programme ne le lit pas. Un
fichier absent rend seulement ce son muet.

---

## 5. Les tests

**Pour les commandes qui compilent et lancent les tests : voir LISEZMOI.md, partie « Les tests ».**

### 5.1 Organisation

- **`tests/mini_test.h`** est un mini cadre de tests écrit pour le projet (aucune bibliothèque externe).
  Il fournit `VERIFIER(condition)`, `VERIFIER_ENTIER(obtenu, attendu)`, `VERIFIER_PROCHE(obtenu, attendu,
  tolerance)` (pour les nombres à virgule), `VERIFIER_TEXTE(obtenu, attendu)` et `BILAN_TESTS()`. Chaque
  vérification qui échoue affiche le fichier, la ligne et la condition ; `BILAN_TESTS()` affiche le nombre
  de vérifications et d'échecs et rend 0 si tout est passé, 1 sinon (le code de retour du programme de
  test).
- **Un banc par module** : `tests/test_<module>.c` est un petit programme avec son propre `main`. Il y a
  22 bancs, et plus de 9 000 vérifications au total.
- **`tests/modules.txt`** dit, pour chaque banc, quels fichiers de `src/` compiler avec lui (une ligne
  `<module>: <fichiers sans .c>`). Cette liste montre l'indépendance des modules : `temps` se teste avec
  `temps.c` seul ; `interactions` se compile sans `pnj.c` ni `joueur.c` ; `affichage` se compile sans
  `jeu.c` (la structure `Jeu` est remplie à la main). La ligne `main: main` n'a pas de banc à elle :
  `main.c` est vérifié à l'intérieur de `test_partie.c`.
- **Deux définitions obligatoires** à la compilation d'un test : `RACINE_PROJET` (le dossier du projet,
  où les tests lisent les sources et les données) et `DOSSIER_SORTIES_TESTS` (le dossier où ils écrivent :
  captures d'écran, fichiers d'essai). Si l'une manque, `mini_test.h` arrête la compilation par un
  `#error`. Aucun chemin n'est écrit en dur dans les tests : le projet peut changer de place d'un poste à
  l'autre. `CMakeLists.txt` les donne quand on construit les tests avec l'option `BTS_TESTS` (voir
  LISEZMOI.md, partie « Les tests »).
- **`tests/donnees/`** contient de petits mondes d'essai : `essai/` (un monde qui contient de quoi faire
  jouer chaque règle), `jeu/`, `carte/`, `pnj/`, et des mondes volontairement faux
  (`carte_fautive_grille/`, `carte_fautive_porte/`…) pour vérifier que chaque erreur de données est bien
  refusée avec un message.

Les bancs des modules de logique n'ouvrent aucune fenêtre : c'est possible parce que la logique n'appelle
pas Allegro. Le banc `test_affichage` dessine chaque état dans une image en mémoire (sans fenêtre), avec les
vraies planches, vérifie des pixels et enregistre des captures.

### 5.2 `test_partie.c` : des parties entières sur le monde d'essai

Un « robot » joue des parties sur `tests/donnees/essai/` **en ne passant que par `jeuMettreAJour`**, avec
un `EtatEntrees` rempli à la main, un tour = 1/60 s. Il prouve qu'une partie peut être gagnée (argent, carte
rachetée au PNJ qui la détient, vélo, ECE, avec du temps restant), qu'à ne rien faire on perd quand le temps
atteint 0, qu'arriver à l'ECE sans la carte ne termine pas la partie, qu'un piéton ne traverse une route
qu'aux passages piétons alors qu'un vélo la traverse n'importe où, qu'on ne descend de vélo qu'à une station
et qu'on l'y reprend sans payer, et que l'argent gagnable en duel est borné par la bourse du PNJ. Il joue
aussi l'inventaire plein après l'avoir rempli à la main (P50).

Il inclut `main.c` (sa fonction `main` renommée) pour vérifier la boucle sans fenêtre : un tic du minuteur
= un tour, dans l'ordre ; redessin seulement quand la file est vide ; fermeture de la fenêtre et
`JEU_QUITTER` ; perte du focus ; choix du dossier des données (P52) ; échec d'initialisation. Les fonctions
de l'affichage et du son que `main.c` appelle y sont remplacées par des « bouchons », sans fenêtre ni carte
son (le banc ne compile ni `affichage.c` ni `son.c`) : `affichageCharger` et `affichageLiberer` mettent la
police à `NULL`, `sonCharger` vide la structure `Sons` (aucun son disponible, tous les pointeurs à `NULL`), `sonJouerTour` vérifie seulement ses paramètres, et le bouchon d'`affichageDessiner`
vérifie à chaque appel que la file d'événements est vide : c'est lui qui prouve « redessin seulement quand
la file est vide ». Le hasard est fixé par `srand` : le test
donne toujours le même résultat.

### 5.3 `test_robot.c` : le robot sur le vrai quartier

Le robot joue des parties complètes sur le **vrai** contenu de `donnees/`, toujours par `jeuMettreAJour`,
avec le stick gauche et les touches remplis à la main (le stick passe par `entreesPreparerTour` et sa zone
morte, comme dans le jeu). Il **lit** la structure `Jeu` pour savoir où il est, comme un joueur regarde
l'écran, mais ne la modifie jamais et ne lit jamais le coup tiré par un PNJ. Il suit les routes de
`mondeChercherChemin` et coupe en diagonale quand c'est possible. Trois parties : l'**expert** (vélo, sans
duel), le **piéton** (sans vélo, le plus court parcours à pied qui réunit les 6 pièces
de la carte ; trois variantes sont jouées, la meilleure compte) et le **récit** (chaque PNJ dans l'ordre de la
découverte, les missions, l'indice, le duel, le vélo, la carte), ce dernier rejoué avec une graine où le duel
est perdu deux fois. Il vérifie notamment qu'à pied le joueur n'empiète jamais sur une route, que les trois
parties gagnent avant la fin du chrono et que l'expert finit avant le piéton (le vélo vaut la peine). Il
n'impose **aucune marge** en secondes : elles dépendent de `DUREE_PARTIE_S`, que l'équipe peut changer ; il
les affiche. Mesures inscrites dans le fichier (quart du plan de P58, vitesses de P59, chrono de 480 s) :
l'expert à vélo met 90,97 s, le meilleur piéton 123,75 s, le récit complet 133,85 s (170,20 s avec deux
duels perdus, malus compris).

### 5.4 Les autres bancs

`test_lyon.c` vérifie le contenu du vrai quartier : chargement sans erreur, entrée de l'ECE, un PNJ de
chaque type, au plus 12 PNJ, des récompenses de mission et des mises bornées (détail en partie 4.4), la
carte chez un seul PNJ, tout le contenu atteignable à pied depuis le départ, l'argent gagnable, le rival
contournable, le budget de temps, les textes des PNJ (au plus 3 textes par PNJ en comptant l'indice,
70 caractères au plus, seulement des caractères de la police), le conseil de Lucette (la route du vélo
qu'elle décrit est la vraie, du départ à la station Saxe / Moncey) et la place des PNJ (aucun sur la
colonne 0, la dernière colonne ou la ligne 0 d'une section aussi large que l'écran, partie 4.4). Le
budget de temps y est chiffré sans borne de marge : l'expert à vélo, le piéton parfait et le récit
complet finissent avant `DUREE_PARTIE_S`, le vélo fait gagner du temps à l'expert, et l'expert bat le
piéton parfait.

Les autres bancs (`test_utilitaires`, `test_objets`, `test_temps`, `test_inventaire`, `test_duel`,
`test_entrees`, `test_carte`, `test_collisions`, `test_joueur`, `test_transports`, `test_pnj`,
`test_quete`, `test_dialogue`, `test_interactions`, `test_menus`, `test_camera`, `test_son`, `test_jeu`,
`test_affichage`) vérifient le contrat de l'en-tête de leur module, cas limites compris.

---

## 6. Questions probables du jury

Chaque réponse cite la fonction à ouvrir pour la montrer.

**6.1 Pourquoi la logique du jeu n'appelle-t-elle jamais Allegro ?**
Pour séparer les règles de l'affichage et pouvoir les tester. `jeuMettreAJour` reçoit un `EtatEntrees`
(une structure C ordinaire) et modifie la structure `Jeu` ; seuls `main.c`, `entrees.c`, `son.c` et les
fichiers `affichage*.c` appellent des fonctions `al_…`. On peut donc jouer des parties entières sans
fenêtre, tour par tour, en remplissant les entrées à la main : c'est ce que font `test_partie.c` et
`test_robot.c`. Et l'affichage reçoit un `const Jeu *` : il ne peut rien changer aux règles.

**6.2 Comment le temps est-il compté ?**
En tours, pas avec l'horloge de l'ordinateur. Le minuteur Allegro (`al_create_timer(PAS_DE_TEMPS)` dans
`mainCreerFenetre`) déclenche 60 tours par seconde ; à chaque tour où la partie est en cours,
`jeuFaireVieillir` appelle `tempsMettreAJour(&jeu->chrono, PAS_DE_TEMPS)`, qui retire 1/60 s à `restant`.
8 minutes = 28 800 tours. Comme 1/60 n'est pas exact en binaire, un reste inférieur à 1e-9 s compte pour 0.
L'horloge affiche `tempsSecondesAffichees`, l'arrondi à l'entier supérieur, au format MM:SS
(`tempsFormater`).

**6.3 Comment la route la plus courte est-elle calculée ?**
Par un parcours en largeur dans `mondeChercherChemin` (`carte_chemin.c`). On numérote toutes les tuiles
du monde, on met le départ dans une file, et tant que l'arrivée n'est pas atteinte, on retire la première
tuile de la file et on y ajoute ses voisines franchissables pas encore vues, en notant dans `precedent`
d'où l'on vient. Les tuiles sortent de la file par distance croissante, donc la première fois qu'on atteint
l'arrivée, c'est par un plus court chemin. On le reconstruit en remontant `precedent`. Un parcours en
largeur suffit (pas besoin de Dijkstra) parce que chaque pas coûte la même chose : une tuile.

**6.4 Le calcul de route n'est-il pas trop lent sur un plan de plus de 150 000 tuiles ?**
Un calcul parcourt au pire toutes les tuiles une fois (153 726 depuis que le plan a été divisé par 4, P58). Pour ne pas le refaire à chaque tuile,
`jeuExplorerRoute` raccourcit simplement la route quand le joueur avance sur la tuile suivante
(`jeuRaccourcirRoute`, sans calcul), et ne la recalcule qu'au plus une fois par seconde
(`DELAI_RECALCUL_ROUTE_S`) quand il s'en écarte.

**6.5 Comment le duel tire-t-il au hasard, et le PNJ triche-t-il ?**
`choisirCoupPnj` utilise `rand()` : `rand() % 3` pour un coup uniforme, `rand() % 100 < 50` pour « 50 % du
temps ». Le profil biaisé joue son coup favori 50 % du temps, sinon `(favori + 1 + rand() % 2) % 3`, l'un
des deux autres. Le PNJ ne triche pas : son coup est tiré au passage en `D_CHOIX`, au début de la manche,
avant que le joueur ne choisisse (`duelMettreAJour`). Il n'est remplacé qu'après trois égalités de suite,
par un coup différent de celui du joueur (P11), pour que le duel ne s'éternise pas.

**6.6 Comment savez-vous qui gagne une manche ?**
`resoudre(joueur, pnj)` calcule `(pnj - joueur + 3) % 3` : 0 égalité, 1 victoire du PNJ, 2 victoire du
joueur. Le `+ 3` évite un reste négatif. Le document donnait `joueur - pnj`, mais cette formule contredit son
propre tableau (Feuille contre Pierre doit être une victoire) : on a gardé le tableau (P27).

**6.7 Pourquoi aucune variable globale ?**
Tout l'état est dans `Programme` (déclaré dans `main`) et dans `Jeu` ; chaque fonction reçoit ce qu'elle lit
et modifie en paramètre. On sait donc, en lisant une signature, ce qu'une fonction peut toucher, et on peut
tester une fonction seule avec une structure préparée à la main. Les seules données au niveau d'un fichier
sont des tableaux `static const` (le catalogue des objets, les noms des touches) qui ne changent jamais.

**6.8 Comment un plan de 320 × 480 tuiles tient-il en mémoire ?**
Le monde compte 153 726 tuiles (32 sections de 80 × 60, plus l'épicerie de 14 × 9). Chaque section a deux
tableaux alloués à sa taille, `sol` et `decor`, d'un `TypeSol` et d'un `TypeDecor` par tuile (4 octets
chacun avec gcc) : environ 1,2 Mo en tout, ce qui est peu. Le calcul de route alloue deux tableaux d'entiers
de la même taille (`precedent` et `file`, environ 1,2 Mo) et les libère aussitôt. À l'écran, `affichageDessinerVille`
ne dessine que les tuiles visibles de la section du joueur.

**6.9 Comment un texte ne déborde-t-il jamais ?**
En mémoire : toutes les copies de texte sont bornées : `copierTexte`, `snprintf` ou `vsnprintf` avec la
taille du tampon, ou un `memcpy` dont la longueur est contrôlée juste avant (`carteLigneSuivante` refuse une
ligne plus longue que son tampon, `pnjLireTexte` copie le texte dans un tampon alloué à sa taille exacte) ;
jamais `strcpy` ni `sprintf`. `copierTexte` ne coupe jamais une lettre accentuée en deux. À la lecture de `pnj.txt`, un texte trop long
est refusé avec un message plutôt que tronqué en silence (`pnjCopierEntier` dans `pnj_fichiers.c`). À
l'écran, `affichageTexteZone` coupe les lignes aux espaces pour tenir dans la largeur, et termine par « ... »
ce qui ne tient pas en hauteur.

**6.10 Comment le même code marche-t-il avec Allegro 5.0 et 5.2 ?**
En n'utilisant que des fonctions présentes dans les deux versions, et en traitant les différences connues,
une par ligne du tableau de la partie 1.9 : le type `RectanglePixels` au lieu de `Rectangle` (conflit avec
`windows.h` en 5.0, `menus.h`) ; les valeurs de retour d'`al_init_font_addon` et d'`al_fclose`, qui
n'existent pas en 5.0, ne sont jamais testées ; la macro `PREMUL_RGBA` (`affichage_interne.h`) à la place
d'`al_premul_rgba` et un bord dessiné en bandes au lieu d'`al_draw_polygon` (`affichage_ecrans.c`) ; les
numéros de sticks de la manette choisis dans `entrees.h` selon `ALLEGRO_VERSION` et `ALLEGRO_SUB_VERSION`.
S'y ajoute un contournement pour les binaires officiels de la 5.0.10 (bibliothèque C `msvcrt`) : `main`
appelle `al_uninstall_system()` après `mainFermer`, sans attendre `atexit`, sinon la fermeture pouvait
rester bloquée (partie 3.1).

**6.11 Comment empêchez-vous le piéton de traverser une route ?**
Une seule fonction décide : `sectionTuileFranchissable` (`carte.c`). Une tuile `SOL_ROUTE` est
infranchissable à pied et franchissable à vélo ; `SOL_PASSAGE_PIETON` est franchissable dans les deux
modes. Les collisions, le placement des PNJ et la route du plan l'appellent tous.

**6.12 Comment le joueur ne traverse-t-il pas les murs, et glisse-t-il le long ?**
`collisionsDeplacer` déplace le carré du joueur d'abord en x, puis en y : si un axe est bloqué, l'autre
continue, d'où le glissement. Un déplacement de plus de 0,25 tuile est découpé en petits pas, et quand un
pas est bloqué, le joueur avance jusqu'au contact. `collisionsPositionLibre` vérifie toutes les tuiles que
le carré recouvre.

**6.13 Comment passe-t-on d'une section à la suivante ?**
Quand le centre du joueur franchit le bord d'une section qui a une voisine (P46), `collisionsDeplacer` le
place dans la voisine, de l'autre côté. Pendant le déplacement, `collisionsTuileLibre` regarde déjà les
tuiles de la voisine : le monde est continu, on ne se cogne pas à un bord invisible.

**6.14 Comment le même jeu marche-t-il au clavier et à la manette ?**
`entreesTraiterEvenement` traduit chaque touche ou bouton en actions abstraites (`ACT_INTERAGIR`,
`ACT_ANNULER`…) dans le tableau `EtatEntrees` ; aucun autre module ne sait quel périphérique est utilisé
(3.6.4). `entreesPreparerTour` transforme les touches de direction ou le stick en un seul vecteur
`axeX`, `axeY`. `entreesNomAide` donne le nom de la touche à afficher selon `dernierPeripherique`.

**6.15 Pourquoi le joueur ne va-t-il pas plus vite en diagonale ?**
Au clavier, `entreesPreparerTour` divise les deux axes par racine de 2 quand deux directions sont tenues :
le vecteur garde une longueur de 1 (3.6.3). À la manette, le vecteur du stick est ramené à une longueur
d'au plus 1, et `joueurDeplacer` le borne encore (`joueurBornerAxe`).

**6.16 Quelle différence entre « maintenue » et « appuyée » ?**
`maintenue[a]` vaut 1 tant que la touche est enfoncée ; `appuyee[a]` vaut 1 seulement pendant le tour où
elle vient d'être enfoncée (`entreesActualiserActions` détecte le passage de 0 à 1, `entreesFinTour` le
remet à 0). Le déplacement utilise l'état tenu ; une action ponctuelle (fouiller, valider) utilise
`appuyee`, sinon elle se répéterait 60 fois par seconde.

**6.17 Comment fonctionne la pause ?**
`jeuOuvrirPause` mémorise l'état courant dans `etatAvantPause`, fige le compte à rebours
(`tempsMettreEnPause`), ouvre le menu pause et passe en `JEU_PAUSE`. Comme `jeuPartieEnCours` est faux pour
`JEU_PAUSE`, `jeuJouerTour` ne fait plus vieillir le temps. « Reprendre » (`jeuMajPause`) remet
`etatAvantPause` : le dialogue ou le duel reprend exactement où il était.

**6.18 Que se passe-t-il si le temps tombe à zéro en plein duel ?**
Le document dit que la défaite est prononcée à la fin de la manche en cours (3.5.6). `jeuVerifierDefaite`
ne prononce donc pas la défaite tant que le duel est en `D_CHOIX` ou en `D_REVELATION` ; dès qu'il quitte ces
deux états, l'état passe à `JEU_DEFAITE`.

**6.19 Comment la carte étudiante est-elle protégée ?**
Elle n'est dans aucune case : c'est le champ `aCarteEtudiante` (P15). `inventaireRetirer`,
`inventaireJeter` et `inventaireVendre` refusent le type `CARTE`, et `inventairePerdreObjetNonEssentiel` ne
la prend jamais lors d'un duel perdu. Une erreur du joueur ne peut donc pas rendre la partie impossible
(3.2.1).

**6.20 Que se passe-t-il quand l'inventaire est plein ?**
`inventaireAjouter` vérifie d'abord la place (`inventaireVerifierAjout`) et n'ajoute rien si tout ne tient
pas : c'est tout ou rien. Pour une fouille, `interactionsRecolter` laisse alors l'objet dans l'élément, qui
reste à fouiller, et le message « Inventaire plein. » s'affiche ; au commerce, l'achat est refusé avant le
paiement.

**6.21 Comment les sons sont-ils déclenchés ?**
Au début du tour, `jeuPhotographier` note l'état, l'argent, le nombre d'objets, le mode de déplacement,
les sélections ; à la fin, `jeuDeduireSons` compare et remplit `jeu->sons` (argent en hausse → pièce, état
devenu `JEU_DUEL` → début de duel…). `sonJouerTour` joue ensuite ce qui est demandé. Seul le module jeu
écrit dans `jeu->sons`, et presque tout se fait dans `jeuDeduireSons` ; trois cas sont demandés là où ils
arrivent : le signal d'alerte (`jeuFaireVieillir`), le début d'une fouille (`jeuExplorerInteragir`) et les
refus affichés pendant l'exploration (`jeuAfficherRefus`).

**6.22 Comment un rival vous défie-t-il, et pourquoi ne vous défie-t-il pas en boucle ?**
`pnjRivalQuiDefie` compare la distance du joueur au rayon de 4 tuiles ; le rival défie à l'instant où le
joueur **entre** dans le rayon, grâce au champ `joueurDansRayon` qui garde la réponse du tour précédent.
Après une fuite, le joueur est encore dans le rayon : il n'est pas redéfié tant qu'il n'en est pas ressorti
(P23). Un rival vaincu est neutre 60 s (`pnjMarquerVaincu`), et un rival sans plus rien à miser ne défie plus
(`pnjPeutMiser`).

**6.23 Comment les fichiers de données sont-ils vérifiés ?**
`mondeCharger` lit chaque grille et refuse un caractère inconnu ou des lignes inégales, puis `mondeVerifier`
contrôle l'ensemble (départ franchissable, portes décrites et menant quelque part, voisins réciproques).
`pnjLireTexte` contrôle chaque PNJ. Ces contrôles tournent au lancement (`jeuInitialiser`), avant même
l'ouverture de la fenêtre, et donnent la cause de l'erreur.

**6.24 Que se passe-t-il si l'ordinateur est trop lent pour 60 images par seconde ?**
Le minuteur continue d'envoyer ses tics dans la file. `mainBoucle` joue un tour par tic, mais ne redessine
que quand la file est vide : les tours en retard sont rattrapés d'abord. Le jeu garde donc sa vitesse (le
compte à rebours reste juste), seule l'image est moins fluide.

**6.25 Comment évitez-vous les fuites de mémoire ?**
Chaque allocation a sa fonction de libération (`mondeLiberer`, `pnjLiberer`, `jeuLiberer`,
`affichageLiberer`, `sonLiberer`). `main` met d'abord toute la structure `Programme` à zéro, si bien que
`mainFermer` peut tout libérer dans l'ordre inverse, même après un échec au milieu de l'initialisation (un
pointeur encore nul est ignoré).

**6.26 Comment avez-vous vérifié que le jeu est gagnable ?**
`test_robot.c` joue de vraies parties sur le vrai quartier, uniquement par `jeuMettreAJour` : l'expert à
vélo, le meilleur piéton et le joueur qui suit tout le récit gagnent, et l'expert finit avant le piéton
(mesures du 26/11 sur le quart du plan, chrono de 480 s : l'expert met environ 91 s, le piéton environ 124 s,
le récit environ 134 s). Depuis que le plan a été divisé par 4 (P58) et les vitesses doublées (P59), les
marges sont larges : sans vélo, ce n'est plus « très juste » comme le voulait P57, et le choix d'un chrono
plus court revient à l'équipe. `test_lyon.c` vérifie que tout le contenu est atteignable à pied depuis le
départ.

**6.27 Comment le dialogue décide-t-il quels choix proposer ?**
Le dialogue est une machine à états (`DLG_PHRASES`, `DLG_CHOIX`, `DLG_ACHAT`, `DLG_VENTE`, `DLG_MESSAGE`)
qu'avance `dialogueMettreAJour`. La liste des choix n'est jamais écrite à l'avance : `dialogueCalculerChoix`
(fonction `static` de `dialogue.c`) la reconstruit d'après l'état du PNJ et de l'inventaire, et elle est
recalculée chaque fois qu'on revient aux choix après une action (`dialogueRevenirAuxChoix`). « Acheter »
apparaît chez tout commerçant qui a au moins un article dans `pnj.txt`, même épuisé (l'achat répond alors
« Rupture de stock. ») ; « Vendre » apparaît toujours chez un commerçant ; « Rendre l'objet » n'apparaît que
si la mission est en cours et l'objet dans le sac,
« Défier » que si le PNJ peut miser, n'est pas neutre et que le joueur peut suivre la mise
(`duelMisePossible`) ; « Partir » est toujours ajouté en dernier, et s'il ne reste que lui, le dialogue se
ferme. Choisir « Défier » ne lance pas le duel : `dialogueMettreAJour` ferme le dialogue et rend
`DLG_DUEL`, et c'est `jeuMajDialogue` (`jeu_etats.c`) qui appelle `jeuLancerDuel`.

**6.28 Comment le jeu sait-il ce que vous visez ?**
`interactionsChercherCible` propose chaque élément actif de la section, puis chaque PNJ de la section. Un
candidat est gardé s'il est **à portée** : la distance du centre du joueur au point le plus proche du carré
de la tuile est inférieure à `PORTEE_INTERACTION` (1 tuile), ou à `PORTEE_DEFI` (1,5) pour un PNJ qui peut
dueller ; et s'il est **regardé** : le produit scalaire entre la direction du regard et le vecteur normé
vers le centre de la tuile vaut au moins `COSINUS_REGARD` (0,5 = cos 60°), sauf pour la tuile sous le
joueur, toujours acceptée. Le plus proche gagne ; à distance égale, le mieux en face (produit le plus
grand) ; à égalité parfaite, le premier proposé reste, c'est-à-dire un élément avant un PNJ, puis le plus
petit indice (`interactionsProposerCandidat`).

---

## 7. Limites connues

La liste complète des points que le document ne tranchait pas, avec ce que le code fait en attendant, est
dans `specification/points-en-attente.md` ; elle n'est pas recopiée ici. En résumé, honnêtement :

**Ce qui n'est pas construit.**

- Le tram et le métro (P4) : le module transports ne gère que le vélo, et l'objet `TICKET` existe sans
  usage.
- Les PNJ ne se déplacent pas : chacun occupe une tuile fixe.
- Il n'y a qu'une sous-section intérieure (l'épicerie, dans `L00C02`, à l'angle de la rue Chaponnay et
  de l'avenue Maréchal de Saxe), avec une porte pour entrer et une pour ressortir.
- Aucune sauvegarde : ni partie, ni options (les volumes repartent au maximum à chaque lancement).

**Ce qui n'est pas validé.** Les réponses de l'équipe sont en tête de `points-en-attente.md`. Les points
qui n'y ont pas de réponse, notamment les « questions de second rang » (P35 à P52), sont des choix faits en
attendant, codés à un seul endroit pour être changés facilement. La lecture du « coup imposé » (P11) reste
à confirmer.

**Ce qu'il faut savoir avant l'oral.**

- **Le hasard est le même à chaque lancement.** Le programme n'appelle jamais `srand` : d'après la norme
  C, `rand()` se comporte alors comme après `srand(1)`, et la suite des tirages est la même à chaque
  lancement du programme (les coups d'un PNJ ne dépendent plus que du nombre de tirages déjà faits). Les
  tests, eux, appellent `srand` avec une graine fixe pour être reproductibles. Un appel
  `srand((unsigned)time(NULL))` au démarrage rendrait les parties différentes ; il n'a pas été ajouté.
- **Les erreurs de démarrage ne s'affichent que sur la sortie d'erreur** (la console de l'outil de
  développement), pas dans une fenêtre : `mainEchec` écrit sur `stderr`.
- **La manette** : la disposition des boutons et des sticks (`MANETTE_*` dans `entrees.h`) a été mesurée
  avec une manette Xbox 360 sous Windows ; une autre manette peut numéroter ses boutons autrement, et il
  suffirait alors de changer ces constantes.
- **L'équilibrage n'est plus serré sans vélo** : P57 (gagnable à pied seulement par un trajet presque
  parfait) visait l'ancien plan entier ; avec le quart du plan (P58), les vitesses doublées (P59) et le
  chrono gardé à 480 s, le meilleur piéton joué par le robot gagne avec 356,25 s d'avance. Raccourcir le
  chrono (`DUREE_PARTIE_S`, dans `reglages.h`) est un choix posé à l'équipe le 26/11 (P60, avec, dans
  « P60 en détail », ce que chaque chrono change pour le joueur). Pour le jeu, c'est une ligne, et toute
  durée convient, écrite avec ou sans virgule (`130` ou `130.0`). Pour les tests (mesuré sur une copie du
  jeu où seul le chrono change) : avec un chrono plus court (essayés de 120 à 198 s), les dix attentes de
  `test_temps.c` qui supposent 8 minutes échouent (lignes 38 et 73 : 480,0 s ; 77 : 479,0 s ; 79, 82, 84 et
  86 : 479,0 s moins `PAS_DE_TEMPS` ; 96 : 420,0 s ; 252 : « 08:00 » ; 268 : « 08 ») et sont à changer avec
  tout autre chrono ; `test_jeu.c` reste vert pour plus de 1 801 tours (30,0167 s) et `test_partie.c` pour tout
  chrono plus long que sa partie gagnée (2 779 tours, soit 46,3167 s), y compris une durée qui ne fait pas un
  nombre entier de tours de 1/60 s (130,01 ou 130,02 s : ces bancs et `test_temps.c` comptent les tours du
  chrono en arrondissant au-dessus, comme le jeu ; compte exact jusqu'à 1 460 s) ; `test_lyon.c` échoue
  jusqu'à 175,3 s compris (ligne 1124 : le récit calculé prend 175,376 s) ; `test_robot.c` échoue jusqu'à
  139,6 s compris (ligne 1123 : le récit avec deux duels perdus doit avoir fini ses deux missions ; et,
  jusqu'à 133,85 s compris, ligne 1194 : le récit complet, joué en 133,85 s, doit gagner), puis de 170,19 à
  170,20 s (ligne 1125 : le chrono s'épuise au tour même où le récit à deux duels perdus entre à l'ECE, une
  défaite sans retard que le banc ne sait pas mesurer ; même cas à 133,84 et 133,85 s pour le récit complet ; à
  133,83, 170,18 et 170,21 s, elle passe). Plus court encore échouent la ligne 1119 de `test_lyon.c` jusqu'à
  128,0 s (le piéton calculé, 128,006 s), la ligne 1125 de `test_robot.c` jusqu'à 126,7 s (le récit à deux duels
  perdus, coupé avant la fin commune ; elle passe à 127 s) et ses lignes 1190 et 1191 jusqu'à 123,75 s (le
  piéton joué). Avec 181 ou 198 s, seules les dix attentes de `test_temps.c` sont à changer ; vers 130 s, il faut
  aussi revoir ces lignes de `test_lyon.c` et de `test_robot.c` (liste complète des lignes et des chronos
  essayés : « P60 en détail »).
- **La règle « inventaire plein »** existe et est testée, mais elle ne se produit presque jamais en jouant
  (P50).
- **La route du plan** se calcule en 4 directions et ignore les PNJ (P51), alors que le joueur se déplace
  en 8 directions et que les PNJ bloquent leur tuile.
- **Le crédit OpenStreetMap** n'apparaît que sur l'écran des contrôles ouvert depuis le menu principal.
- **La livraison** (DLL d'Allegro, compilation sur les postes de l'équipe, P26) est traitée à part : voir
  LISEZMOI.md.

