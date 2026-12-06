# Points en attente de Constantin

## Réponses de Constantin (mail du 22/11/2026, 10h54) — elles font foi

Quand une réponse contredit une ligne des tableaux plus bas, c'est la réponse qui s'applique.

| Question du mail | Réponse | Conséquence dans le code |
|---|---|---|
| 1. Périmètre, dépôt (P1) | Le jeu entier. Pas de dépôt GitHub. Le diagramme de Gantt du document n'est pas à prendre en compte. | Jeu complet livré par ce dossier. |
| 2. Sujet, grille (P2) | Ni sujet ni grille : l'équipe est très libre et sera interrogée seulement sur le code. | Le code doit rester lisible et défendable ligne par ligne. |
| 3. Sprites, carte, sons (P3) | Rien n'existe : tout est à faire. | Construit : le vrai quartier, les planches d'images en pixel art et les sons sont dans `donnees/` (voir P3 et P58). |
| 4. Tram, métro (P4) | Pas pour l'instant ; l'équipe le fera plus tard s'il le faut. | Toujours non construit. |
| 5. Compilation (P26) | Allegro 5 avec MinGW ; précisé le 22/11 à 16h57 : **CLion, Allegro 5.0.10**. | FAIT : le code est construit et testé avec Allegro 5.0.10 et avec Allegro 5.2.11 (voir `LISEZMOI.md`) ; les différences, manette comprise (DirectInput en 5.0, XInput en 5.2), sont traitées (`GUIDE-DU-CODE.md`, partie 1.9). |
| 6. Formule du duel (P27) | Noté. Le code du document n'est pas à prendre à la lettre s'il contient des erreurs. | Inchangé : le tableau fait foi. |
| 7. PNJ biaisé (P7) | Noté. | Inchangé. |
| 8. Passages piétons (P5) | Le piéton ne traverse qu'au passage piéton, **mais le vélo va où il veut sur la route et sur le trottoir**. | CHANGÉ : la route est ouverte aux vélos. |
| 9. Échap (P8) | Noté. | Inchangé. |
| 10. Manette en duel (P9) | X = Pierre, Y = Feuille, B = Ciseaux, A = valider. | CHANGÉ : choix direct construit. |
| 11. Énumération Action (P13) | Noté. | Inchangé (trois actions de duel ajoutées pour le point 10). |
| 12. Argent (P12) | Oui : limiter la bourse de chaque PNJ. | CHANGÉ : chaque PNJ a une bourse ; un objet mis en jeu ne se gagne qu'une fois. |
| 13. Vélo dans les parcs (P6) | Interdit seulement en intérieur, autorisé dans les parcs. | Inchangé. |
| 14. Reprise du vélo (P10) | Il faut **reposer le vélo à une station** ; reprise gratuite une fois payé. | CHANGÉ : on ne descend plus de vélo ailleurs qu'à une station. |
| 15. Coup imposé (P11) | « OK ». | CHANGÉ, selon ma proposition : après 3 égalités, le PNJ joue un coup différent de celui du joueur. Lecture à confirmer : son « OK » pouvait aussi valider l'absence de coup imposé. |
| 16 à 22 (P14 à P18, P23, P24) | OK. | Inchangé. |
| 23. Cachette de la carte | Chez un PNJ. | Construit : la carte est chez Odile, en bas de l'avenue Maréchal de Saxe (section L06C03), qui la rend contre 6 pièces (`carte payer 6` dans `donnees/pnj.txt`). |
| 24. PNJ, indices, missions, prix | Les PNJ sont des Lyonnais ; le reste est laissé à mon choix, sans que ce soit trop compliqué. | Construit : 11 PNJ lyonnais dans le quart du quartier (P58), dans `donnees/pnj.txt` : informateurs, deux missions (Bernard, Marcel), duellistes, un rival et l'épicerie d'Hélène ; argent gagnable : 38 pièces ; budget de temps : P57 et P60. |
| 25. Plan | Pas tout Lyon : un petit quartier, le départ à l'opposé de l'ECE ; plan à proposer. | Précision (22/11) : le vrai plan autour de l'ECE (6 rue Bonnefoi, Lyon 3ᵉ). |

## Demandes de l'équipe après son premier essai (mail du 25/11/2026, 17h23) — elles font foi

« On a testé c'est incroyable, la map est un peu trop grande, est-ce que c'est possible de la diviser par 4 et de condenser un peu tous les PNJ dans 1/4 de la map ? et si possible d'accélérer la vitesse du personnage principal. »

| N° | Demande | Conséquence dans le code |
|---|---|---|
| P58 | Plan divisé par 4, tous les PNJ dans ce quart | Le plan ne garde qu'un quart du quartier, toujours réel : 4 × 8 sections (320 × 480 tuiles, 256 × 384 m) au lieu de 9 × 14 (126 sections). Le quart est recadré autour de l'ECE : de l'avenue Maréchal-de-Saxe (départ, rue Chaponnay, à l'opposé de l'ECE) à la rue Bonnefoi (ECE). Ce sont les tuiles du plan entier, sauf 55 en tout (19 de sol et 36 de décor, sur 153 600 tuiles par grille, comparées une à une le 26/11) : un passage piéton ajouté rue Paul Bert (19 tuiles de route, section `L05C00`) ; la porte de l'épicerie d'Hélène, rue Chaponnay (`L00C02`) ; un arbre retiré en haut de `L00C03` ; 15 arbres et 2 bancs décalés d'une ou deux tuiles, pour que leur image ne passe ni sous la bande du haut de l'écran, ni hors de l'écran sur le côté, ni sur la station ou le point jaune d'une poubelle voisine (règle décrite dans le guide du code, partie 4.2). Plus court chemin à pied : 600 tuiles (480 m) au lieu de 1 250. Les 11 PNJ y sont tous replacés, dans les vraies rues de ce quart (Hélène, elle, dans son épicerie, dont la porte donne rue Chaponnay). Une seule station Vélo'v réelle s'y trouve (Saxe / Moncey, à 177 tuiles du départ). |
| P59 | Personnage principal plus rapide | Vitesses doublées : 6 tuiles par seconde à pied, 12 à vélo (3.2.2 disait 3 et 6) ; le vélo reste deux fois plus rapide qu'à pied (`VITESSE_PIED`, `VITESSE_VELO` dans `reglages.h`). |
| P60 | Durée de la partie — non demandée | 8 minutes gardées (3.1.5 ; `DUREE_PARTIE_S` 480 dans `reglages.h`), mais les parties sont devenues très courtes : le meilleur piéton gagne en 123,75 s. **Choix posé à l'équipe** (mail du 26/11), réponse attendue : garder 8 minutes, ou raccourcir le chrono (vers 130 s, on retrouve à peu près l'équilibre d'avant pour le piéton et le récit). Mesures et tests à adapter : « P60 en détail », juste sous ce tableau. |

### P60 en détail

**(a) Ce que change chaque chrono pour le joueur.** Temps mesurés le 26/11 par le robot de `tests/test_robot.c`, qui joue la vraie partie (uniquement par `jeuMettreAJour`) : expert à vélo 90,97 s ; meilleur piéton 123,75 s ; joueur qui suit tout le récit 133,85 s ; le même récit avec deux duels perdus contre Titouan 170,20 s, malus de 30 s compris. Le jeu n'est pas modifié pour cela : seul le chrono change (essais sur une copie du jeu).

| Chrono | Expert à vélo | Meilleur piéton | Récit complet | Récit, deux duels perdus |
|---|---|---|---|---|
| 8 minutes (480 s, aujourd'hui) | gagne, 389,03 s d'avance | gagne, 356,25 s d'avance | gagne, 346,15 s d'avance | gagne, 309,80 s d'avance |
| 181 s | gagne, 90,03 s d'avance | gagne, 57,25 s d'avance | gagne, 47,15 s d'avance | gagne, 10,80 s d'avance |
| 140 s | gagne, 49,03 s d'avance | gagne, 16,25 s d'avance | gagne, 6,15 s d'avance | perdu |
| 130 s | gagne, 39,03 s d'avance | gagne, 6,25 s d'avance | perdu, il manquait 3,85 s | perdu, sa seconde mission pas finie |
| Avant le 25/11 (plan entier, 8 minutes, P57) | 90 s d'avance | 7 s d'avance | perdu de 5 s | — |

Le calcul de `tests/test_lyon.c` (plus courts trajets en 8 directions, plus 5 s par dialogue et 20 s par duel) est plus prudent : expert 107,8 s, piéton parfait 128,0 s, récit complet 175,4 s (175,376 s). Avances : 372,2 / 352,0 / 304,6 s avec 480 s ; 73,2 / 53,0 / 5,6 s avec 181 s ; 22,2 / 2,0 s et récit perdu de 45,4 s avec 130 s.

Retrouver les avances d'avant (90 s, 7 s, récit perdu de 5 s) demanderait 181 s pour l'expert, 131 s pour le piéton et 129 s pour le récit d'après le robot (198, 135 et 170 s d'après le calcul) : aucun chrono ne retrouve les trois à la fois. Vers 130 s, on retrouve celles du piéton et du récit joués par le robot. À savoir pour trancher : l'écran de présentation reprend votre texte du 3.1, « la ville est trop grande pour être traversée à pied dans le temps imparti » (`affichage_ecrans.c`). Avec 8 minutes, ce n'est plus vrai (le meilleur piéton gagne avec près de 6 minutes d'avance) ; vers 130 s, ça le redevient en pratique : seul un trajet à pied presque parfait gagne, comme avant.

**(b) Les tests à adapter.** Pour le jeu, changer le chrono tient en une ligne (`DUREE_PARTIE_S`), et toute durée convient, écrite avec ou sans virgule (`130` ou `130.0`). Mesuré le 26/11 en compilant les bancs contre une copie du jeu où seule cette ligne change, notamment : `test_temps`, `test_partie`, `test_lyon` et `test_robot` à 120, 130, 135, 140, 170, 175,2, 175,3, 181 et 198 s ; `test_temps`, `test_jeu`, `test_partie`, `test_lyon` et `test_robot` aussi à `120` (écrit sans virgule) et à 130,02 s ; `test_partie` seul aussi à 10, 10,02, 46,0, 46,3, 46,31, 46,316, 46,317, 46,32, 46,35, 46,4, 130,01 et 130,05 s ; `test_robot` seul aussi à 133,8, 133,83, 133,84, 133,85, 133,9, 137, 139, 139,4, 139,5, 139,6, 139,7, 139,8, 150, 160, 170,15, 170,18, 170,19, 170,2, 170,21 et 170,25 s ; `test_lyon` et `test_robot` à 175,4 s ; `test_jeu` seul aussi à 30, 30,01, 30,02, 30,05, 31, 40, 59 et 60 s. Les 17 autres bancs, essayés à 130 et à 181 s, passent tous sans échec : rien n'y est à changer. Chaque banc qui compte les tours du chrono (`test_temps`, `test_jeu`, `test_partie`) le fait comme le jeu, en arrondissant au-dessus ; ce compte est exact jusqu'à 1 460 s (mesuré jusqu'à 1 460,85 s ; à partir de 1 460,9 s, l'arrondi accumulé des 1/60 s retirés peut faire tomber la défaite un tour plus tard que le calcul : un chrono de plus de 24 min 20 s (1 460 s) n'est pas couvert).

- `tests/test_temps.c` : 10 attentes supposent 8 minutes et échouent à chaque chrono essayé, de 120 à 198 s : lignes 38 et 73 (480,0 s), 77 (479,0 s, une seconde après le départ), 79, 82, 84 et 86 (479,0 s moins `PAS_DE_TEMPS`), 96 (420,0 s, une minute après le départ), 252 (« 08:00 ») et 268 (« 08 », texte tronqué). Elles sont à changer avec tout autre chrono. Un seul autre test dépend du chrono, `testDureeExacteEnTours` : il compte les tours du chrono (130,02 s : 7 802 tours) et passe avec tout chrono essayé jusqu'à 1 460,85 s (voir la borne ci-dessus).
- `tests/test_jeu.c` : rien à changer pour un chrono de plus de 1 801 tours (1 801 / 60 = 30,0167 s ; mesuré de 30,02 à 181 s). Il compte les tours de la partie, et ses attentes du délai neutre des PNJ rendent au chrono le temps qu'elles passent. À 30 et 30,01 s (des durées où même l'expert ne finirait pas), la ligne 1025 échoue : le test attend 30 s et un tour la fin du bonus de vitesse d'une boisson, et la défaite arrête le temps avant.
- `tests/test_partie.c` : rien à changer si le chrono dure plus que la partie gagnée de son monde d'essai, 2 779 tours (2 779 / 60 = 46,3167 s). Jusque-là, les lignes 906, 907 et 914 échouent (cette partie n'a plus le temps de finir) : mesuré à 46,0, 46,3, 46,31 et 46,316 s ; à 10 s, d'autres lignes de la partie gagnée échouent aussi, et la ligne 966 (le décompte doit sonner ses 10 dernières secondes). À 46,317, 46,32, 46,35, 46,4, 130,01, 130,02 et 130,05 s, et à chaque chrono de 120 à 198 s de la liste ci-dessus : 358 vérifications, 0 échec. La ligne 965 (`testDefaiteATempsZero`) compte les tours du décompte jusqu'à la défaite et attend la durée en tours arrondie au-dessus : elle vaut aussi pour une durée qui ne fait pas un nombre entier de tours de 1/60 s (130,01 s : 7 801 tours). Les autres tests de règles reçoivent une heure de réserve au chrono (`RESERVE_ESSAI_S`) et ne dépendent pas de sa durée.
- `tests/test_lyon.c` : échoue jusqu'à 175,3 s compris, ligne 1124 (le récit calculé doit finir avant le chrono ; il prend 175,376 s) ; passe à 175,4 s. Jusqu'à 128,0 s compris (mesuré à 120 et 128 s ; passe à 128,01 s), la ligne 1119 échoue aussi (le piéton parfait calculé, 128,006 s, doit finir avant le chrono).
- `tests/test_robot.c` : échoue jusqu'à 139,6 s compris et passe à partir de 139,7 s, sauf entre 170,19 et 170,20 s. Ligne par ligne :
  - ligne 1123, jusqu'à 139,6 s compris : le récit joué avec deux duels perdus doit avoir fini ses deux missions quand le temps s'écoule ;
  - ligne 1194, jusqu'à 133,85 s compris : le récit complet, joué en 133,85 s, doit gagner ;
  - lignes 1190 et 1191, jusqu'au temps du piéton joué, 123,75 s (mesuré à 120 s) : le piéton doit gagner ;
  - ligne 1125, quand le chrono s'épuise au tour même où un récit entre à l'ECE : le récit perd alors sans retard que le banc sache mesurer (il affiche « perdu, retard non mesurable »). C'est le cas du récit complet, qui entre à l'ECE au tour 8 031, pour un chrono de plus de 8 030 / 60 s jusqu'à 133,85 s compris (mesuré à 133,84 et 133,85 s), et du récit à deux duels perdus, qui entre au tour 8 412 (140,20 s de jeu plus 30 s de malus), à 170,19 et 170,2 s ; à 133,83, 133,9, 170,18 et 170,21 s, elle passe. Elle échoue aussi jusqu'à 126,7 s compris (mesuré à 120, 124,26 et 126,7 s ; passe à 127 s), où le récit à deux duels perdus est coupé avant la fin commune et ne peut plus être comparé à l'expert.

  De 139,7 à 170,18 s, le récit à deux duels perdus perd sur la dernière partie de son trajet, celle qu'il fait comme l'expert (louer le vélo, livrer le colis, payer la carte, entrer à l'ECE) : le banc l'accepte et affiche ce qui lui manquait (« perdu de 30.20 s » à 140 s, dans la ligne « Mesures »).

En résumé : avec 181 ou 198 s, seules les 10 attentes de `test_temps.c` sont à changer ; avec 140 s, il faut aussi revoir la ligne 1124 de `test_lyon.c` ; vers 130 s, aussi, dans `test_robot.c`, la ligne 1194 (victoire du récit complet) et la ligne 1123 (deux missions du récit à deux duels perdus), et la ligne 1125 à 133,84 et 133,85 s ; entre 170,19 et 170,20 s, la ligne 1125 de `test_robot.c`. Plus court encore : la ligne 1119 de `test_lyon.c` jusqu'à 128,0 s, la ligne 1125 de `test_robot.c` jusqu'à 126,7 s, ses lignes 1190 et 1191 jusqu'à 123,75 s. `test_partie.c` ne change qu'à 2 779 tours (46,3167 s) ou moins, `test_jeu.c` seulement à 1 801 tours (30,0167 s) ou moins.

Points ouverts depuis que le vrai plan est branché (22/11, après-midi) — ce que le code fait en attendant :

| N° | Sujet | Ce qui manque | En attendant |
|---|---|---|---|
| P53 | Entrer dans l'ECE à vélo | TRANCHÉ (mail du 22/11, 16h57 : « OK ») : on peut entrer dans l'ECE à vélo. | Inchangé. |
| P54 | Entrée réelle de l'ECE | TRANCHÉ (mail du 22/11, 16h57 : « OK ») : l'entrée reste rue Bonnefoi, au pied du bâtiment du point de l'adresse. | Inchangé. |
| P55 | Taille des tuiles à l'écran | Le document ne donne ni résolution ni taille de tuile. | Fenêtre de 1280 × 720 ; tuiles de 16 pixels (une section de 80 tuiles = la largeur de l'écran), personnages de 32 pixels. |
| P57 | Joueur sans vélo | 3.2.4 : « un joueur qui refuse d'en louer n'aura pas le temps de finir ». Le mail du 22/11 (16h12) a annoncé à Constantin : « Sans vélo, c'est très juste (moins de 30 s d'avance) » ; il a répondu « C'est parfait ». | Réglage gardé, MESURÉ par le robot (`tests/test_robot.c`, 24/11) : expert à vélo 90 s d'avance ; piéton parfait 7 s d'avance (aucun humain ne joue parfaitement : en pratique, sans vélo on perd, comme le dit 3.2.4) ; joueur qui suit tout le récit à sa première partie : perdu de 5 s. **Depuis le 26/11 (plan divisé par 4, P58 ; vitesses doublées, P59 ; chrono gardé à 480 s), ce n'est plus tenu**, MESURÉ par le robot : expert à vélo 90,97 s (389,03 s de marge), meilleur piéton 123,75 s (356,25 s de marge), récit complet 133,85 s (346,15 s de marge), le même récit avec deux duels perdus 170,20 s, malus de 30 s compris (309,80 s de marge). Voir P60. Les tests n'imposent plus de marge en secondes : ils exigent la victoire des trois profils avant la fin du chrono, l'expert avant le piéton, et que le récit à deux duels perdus finisse ses deux missions (voir « P60 en détail »). Raccourcir le chrono : question posée à l'équipe le 26/11 (P60), réponse attendue. |
| P56 | Largeur des petites rues | Règle de jouabilité, pas du document : au moins 2 tuiles de trottoir entre un bâtiment et la chaussée. | La chaussée est rognée partout où il le faut : certaines petites rues sont plus étroites qu'en vrai. |

Décision (22/11) : le plan vient des données OpenStreetMap, avec une ligne de crédit discrète dans le jeu, « Plan : © les contributeurs d'OpenStreetMap », en bas de l'écran des contrôles et dans le fichier d'explication. Le jeu n'utilise OpenStreetMap ni en ligne ni à l'exécution.

---

Tout ce qui n'est pas tranché par le document de conception. Pour chaque point : ce que dit le document, et ce que le code fait **en attendant**. Les points qui n'ont pas de réponse ci-dessus ne sont pas validés.

Règle pour le code : un point « non construit » ne doit pas être construit. Un point « lecture littérale » est codé au plus près du texte, à un seul endroit, pour être changé en une ligne.

## Ce qui manque (hors code)

| N° | Sujet | État |
|---|---|---|
| P1 | Périmètre : jeu entier ou seulement la part de Constantin ; dépôt GitHub existant | Jeu entier construit à part, dans ce dossier. Aucune intégration à un dépôt. |
| P2 | Sujet du prof et grille de notation | Inconnus. Précautions prises : C11 strict, modules `.h`/`.c`, aucune variable globale, aucun avertissement. |
| P3 | Sprites, carte et sons de l'équipe | TRANCHÉ (réponse n° 3 : tout est à faire). Carte : le vrai quartier, tiré d'OpenStreetMap par un script de préparation (non livré). Images : pixel art fabriqué par un script de préparation (non livré), branché dans l'affichage. Sons : fabriqués de même, branchés (module son). |
| P4 | Tram et métro (module « transports », TCL au glossaire, objet ticket) | Non construit. `TICKET` existe comme objet, sans usage. Le module `transports` ne gère que le vélo. |
| P26 | Livraison : DLL d'Allegro, compilation sur les postes CLion | Fait pour la construction et les tests (Allegro 5.0.10 et 5.2.11, DLL d'Allegro copiées par CMake à côté des exécutables ; voir `LISEZMOI.md`). Pas vérifié dans CLion lui-même ni sur les postes de l'équipe. |

## Contradictions du document

| N° | Sujet | Ce que dit le document | En attendant |
|---|---|---|---|
| P27 | Formule du duel | 3.5.3 et annexe 5.2 : `(joueur - pnj + 3) % 3` vaut 1 pour une défaite du joueur, 2 pour sa victoire. Or Feuille (1) contre Pierre (0) donne 1, et le tableau du 3.5.3 dit « Victoire ». Le 3.5.9 confirme le tableau : `(c + 1) % 3` bat `c`. | Le tableau fait foi. `resoudre` garde la convention de retour annoncée (0 égalité, 1 victoire PNJ, 2 victoire joueur) et la formule devient `(pnj - joueur + 3) % 3`. |
| P7 | PNJ « biaisé » | Tableau 3.5.4 : coup favori 50 %, les deux autres 25 % chacun. Code de l'annexe 5.2 : environ 67 % / 17 % / 17 %, et le champ `coupFavori` n'existe pas dans la structure `Duel`. | Le tableau fait foi. Champ `coupFavori` ajouté à `Duel`. |
| P8 | Touche Échap | 3.6.2 : Échap = annuler et Échap = pause. 3.5.8 : Échap = fuir. 3.5.7 : pause accessible pendant le duel. | Lecture littérale par priorité : Échap ferme d'abord ce qui est ouvert (ou fuit, à l'étape de la mise) ; s'il n'y a rien à annuler, il met en pause. |
| P9 | Manette, choix direct en duel | 3.5.8 : « X / A / Y (selon la manette) », alors que A valide. | TRANCHÉ (réponse n° 10) : X = Pierre, Y = Feuille, B = Ciseaux, A = valider. Au clavier, 1 / 2 / 3. La navigation gauche / droite puis valider reste possible. |
| P13 | Énumération `Action` | Annexe 5.3 : 9 actions, préfixe `ACT_`. Le 3.5.8 parle de `ACTION_GAUCHE`, `ACTION_VALIDER`, `ACTION_FUIR`. Il manque la sélection rapide. | Préfixe `ACT_` de l'annexe gardé. Ajouts : `ACT_RAPIDE_PRECEDENT`, `ACT_RAPIDE_SUIVANT`, `ACT_RAPIDE_1` à `ACT_RAPIDE_5`. Valider = `ACT_INTERAGIR`, fuir = `ACT_ANNULER`. |
| P12 | Argent total | 3.4.4 : environ 2,5 fois le prix du vélo. 3.5.2 : un PNJ vaincu redevient défiable après 60 s, donc l'argent n'est pas borné. | TRANCHÉ (réponse n° 12) : chaque PNJ a une bourse limitée (`bourse` dans `pnj.txt`) ; quand elle est vide, il ne mise plus. |

## Règles incomplètes

| N° | Sujet | Ce que dit le document | En attendant |
|---|---|---|---|
| P5 | Passages piétons | 3.2.3 renvoie à une section 3.3.5 qui n'existe pas. | TRANCHÉ (réponse n° 8) : à pied, une tuile de route est infranchissable, sauf la tuile « passage piéton » ; à vélo, la route et le trottoir sont ouverts. |
| P6 | Vélo dans les parcs | Tableau 3.2.2 : à pied « peut entrer dans les bâtiments et les parcs » ; à vélo « interdit en intérieur ». | Lecture littérale : le vélo n'est interdit qu'en intérieur. |
| P10 | Reprise du vélo | « Le vélo reste utilisable jusqu'à la fin de la partie », mais on en descend. | TRANCHÉ (réponse n° 14) : on ne descend de vélo qu'à une station ; une fois le vélo payé, le reprendre à n'importe quelle station est gratuit. |
| P11 | « Coup imposé » après 3 égalités | Non défini. | Construit selon ma proposition (réponse n° 15, « OK », lecture à confirmer) : après 3 égalités de suite, le PNJ joue un coup différent de celui du joueur, donc la manche est décidée. |
| P14 | Malus de 15 s | Ligne « Malus de temps » du tableau 3.5.5. | Lu comme un quatrième type d'enjeu. Il ne s'applique pas à toutes les défaites. |
| P15 | Emplacement de la carte étudiante | « Emplacement dédié et verrouillé », mais la structure n'a que 12 cases, 5 rapides et `aCarteEtudiante`. | La carte n'occupe aucune des 12 cases : `aCarteEtudiante` vaut 1. Le champ `verrouille` est respecté partout. |
| P16 | `PIECE_OBJET` | Cité en commentaire de l'annexe 5.1, sans définition. | Lu comme « pièces ramassables » : en ramasser ajoute à l'argent. |
| P17 | Vendre un objet | 3.2.2 : la revente est une source d'argent. 3.4.3 : les choix listés sont Acheter, Demander un indice, Défier, Partir. | Choix « Vendre » ajouté chez les commerçants. |
| P18 | Durée d'affichage du résultat d'une manche | Non précisée. | 1 s, en constante. |
| P22 | Zone morte du stick | « Vitesse proportionnelle à l'inclinaison, zone morte de 15 % ». | Sous 15 % : immobile. Au-delà : vitesse = inclinaison. |
| P23 | Rival après une fuite | « Le PNJ rival reste hostile ». | Il ne redéfie que lorsque le joueur est ressorti de son rayon puis y rentre, sinon le défi tourne en boucle. |
| P24 | Fouille | Durée 2 s. | Le joueur reste immobile 2 s, la fouille ne s'annule pas. |
| P25 | « Le regarde » | « Direction de son sprite ». | Cône de 60° autour de la direction du regard. |
| P28 | Jeter un objet | 3.4.2 : « un objet peut être jeté », sans dire avec quelle touche. | Dans l'inventaire complet : la touche d'interaction sur une case, puis une confirmation. |
| P29 | Touche d'interaction sans élément visé | Elle sert à utiliser l'objet actif (3.4.2) et à descendre du vélo (3.2.2). | Priorité à l'objet actif s'il est utilisable ; sinon, à vélo, le joueur descend. |
| P30 | Objet gagné en duel, inventaire plein | Non prévu. | L'objet n'est pas reçu, un message l'indique. |
| P31 | Mini-carte | « Mini-carte : M / Select », sans description. | Incrustation qu'on affiche ou masque ; le jeu continue. |
| P32 | Fin de l'écran de présentation | « Le décompte démarre à la fin de l'écran de présentation ». | L'écran se ferme avec la touche d'interaction. |
| P33 | Utilisation des objets | Effets donnés au 3.4.3, mais pas la façon de les utiliser. | Boisson, plan et indice se consomment depuis la barre rapide avec la touche d'interaction. |
| P34 | Route du plan | « La route la plus courte », sans dire vers où. | Route vers l'entrée de l'ECE, recalculée quand le joueur change de tuile. |

## Questions de second rang (relevées par les juges pendant la construction)

Elles ne sont pas dans le premier mail à Constantin.

| N° | Sujet | Ce que dit le document | En attendant |
|---|---|---|---|
| P35 | Jeter un objet de mission | 3.4.2 n'interdit de jeter que la carte. | Autorisé ; la mission ne peut alors plus être terminée. |
| P36 | Objet perdu en duel (enjeu « objet ») | « Un objet non essentiel », sans dire lequel. | Un exemplaire du premier objet de la grille. La carte et les objets de mission ne sont jamais perdus. |
| P37 | PNJ « réactif » | « 60 % du temps le coup qui bat, au hasard sinon ». | Lecture littérale, celle du code de l'annexe : le hasard des 40 % peut retomber sur le coup gagnant, soit 73 % au total. |
| P38 | Durée d'un duel | 10 à 30 s annoncées, 20 s en moyenne. | Avec 5 s de choix, 1 s de révélation et 1 s de résultat, un duel joué vite dure environ 4 s. Durées non allongées. |
| P39 | Horloge | Clignotement, signal sonore et durée d'affichage de « -15 s » non détaillés. | Un clignotement par seconde ; 10 signaux, de 00:10 à 00:01 ; variation affichée 2 s. |
| P40 | Touche Entrée et pavé numérique | 3.6.2 ne cite que E ; 3.5.8 ajoute Entrée pour le duel. | Entrée valide partout ; les chiffres du pavé numérique comptent aussi. |
| P41 | Sens de la molette | Non précisé. | Vers le haut : objet précédent. |
| P42 | Indice gratuit | 3.2.1 : chaque indice s'obtient contre argent, mission ou duel. | Le format des PNJ permet aussi un indice donné sans contrepartie. |
| P43 | Défier en parlant | 3.5.2 réserve le défi volontaire au « duelliste ». | « Défier » est proposé à tout PNJ qui a un profil de duel (rival et informateur compris). |
| P44 | Portée de 1,5 tuile | Donnée pour le défi d'un duelliste. | Appliquée à tout PNJ qui peut dueller, même pendant qu'il est neutre. |
| P45 | Sections voisines | Non précisé. | Les liens doivent être réciproques. Si la voisine est plus courte le long du bord, on n'y entre que là où elle existe. |
| P46 | Changement de section | « Atteint le bord ». | Quand le centre du joueur franchit le bord. |
| P47 | Taille du joueur pour les collisions | Non donnée. | Carré de 0,6 tuile, à caler sur le sprite de l'équipe. |
| P48 | Cône du regard (précision de P25) | — | 60° de part et d'autre du regard, soit 120° au total. |
| P49 | Plusieurs missions à la fois | Non précisé. | Autorisé. |
| P50 | Inventaire plein | 3.4.2 : 12 cases et 5 emplacements rapides, piles de 9. Le jeu ne compte que 7 sortes d'objets rangeables. | La règle est construite et testée, mais elle ne peut presque jamais se produire en jouant : il faudrait 17 piles. Le monde d'essai ne cherche pas à la provoquer. |
| P51 | Route du plan et PNJ | Non précisé. | La route ignore les PNJ : elle peut passer par la tuile d'un PNJ ou dans le rayon d'un rival. |
| P52 | Chemins de dossier accentués | — | Les fichiers de données sont ouverts par leur chemin relatif, après s'être placé dans le dossier de l'exécutable : un nom d'utilisateur accentué ne gêne pas. |

## Choix techniques provisoires

| N° | Sujet | En attendant |
|---|---|---|
| P19 | Format des fichiers de carte et de PNJ | Le mien, lu par un seul fichier pour chacun (`carte_fichiers.c`, `pnj_fichiers.c`). |
| P20 | Taille d'une tuile | 16 pixels depuis le 22/11 (voir P55), en constante (`TAILLE_TUILE`). Les règles sont en tuiles, donc indépendantes. |
| P21 | Contenu : cachette de la carte, indices, missions, PNJ, plan de Lyon, prix, équilibrage | Construit sur le quart du vrai quartier (P58) : 11 PNJ (`donnees/pnj.txt`), la carte chez Odile, deux missions, des indices, une épicerie, des fouilles ; argent gagnable : 38 pièces ; budget de temps : P57 et P60. Les petits mondes d'essai de `tests/donnees/` servent toujours à vérifier les règles une à une. |
