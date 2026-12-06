# BackToSchool

Jeu d'aventure en 2D vu de dessus, écrit en C11 avec Allegro 5, d'après votre document de conception. Vous êtes un étudiant de l'ECE en retard, sans carte étudiante et sans un centime : il faut retrouver la carte, se déplacer (à pied ou à vélo), parler, marchander et jouer à pierre-feuille-ciseaux avec les Lyonnais croisés en chemin. La partie se gagne en entrant à l'ECE (rue Bonnefoi) avec la carte avant la fin du compte à rebours de 8 minutes, sur le vrai plan du quartier tiré d'OpenStreetMap.

Depuis votre mail du 25/11 (P58 et P59 dans `specification/points-en-attente.md`) :

- **le plan est divisé par 4** : il ne garde que le quart du quartier autour de l'ECE, 256 × 384 m (32 sections de 80 × 60 tuiles de 0,8 m, de `L00C00` à `L07C03`). On part rue Chaponnay, à l'est de l'avenue Maréchal-de-Saxe, dans le coin nord-est, à l'opposé de l'ECE ; le plus court chemin à pied jusqu'à l'entrée de l'ECE fait 600 tuiles (480 m). Les 11 PNJ sont tous dans ce quart : 10 dans ses vraies rues, et Hélène dans son épicerie (porte rue Chaponnay) ;
- **une seule station Vélo'v** s'y trouve, la vraie station Saxe / Moncey, sur l'avenue de Saxe, sur le chemin de l'ECE (177 tuiles à pied depuis le départ). On ne descend du vélo qu'à une station (P10), et on peut entrer dans l'ECE à vélo (P53) ;
- **le personnage va deux fois plus vite** : 6 tuiles par seconde à pied et 12 à vélo (le document disait 3 et 6) ;
- **le compte à rebours est resté à 8 minutes** : vous ne l'avez pas demandé, mais les parties sont devenues bien plus courtes (point P60). Le garder ou le raccourcir est la question que nous vous avons posée le 26/11. Le changer tient en une ligne du jeu : `DUREE_PARTIE_S` dans `src/reglages.h` (`130` ou `130.0`, au choix). Côté tests (mesuré sur une copie du jeu où seul le chrono change) : `tests/test_temps.c` suppose 8 minutes et est à adapter avec tout autre chrono ; sous environ 175 s, `tests/test_lyon.c` aussi (le récit calculé doit finir avant le chrono), et sous environ 140 s `tests/test_robot.c` (le récit joué avec deux duels perdus doit avoir fini ses deux missions), ainsi qu'à 170,19 et 170,2 s (un cas limite au tour près). Ce que chaque chrono change pour le joueur, et les lignes et seuils exacts des tests : « P60 en détail » dans `specification/points-en-attente.md`.

## Ouvrir et lancer le jeu dans CLion

Il faut CLion avec sa chaîne MinGW (celle livrée avec CLion convient) et Allegro 5.0.10 (ou 5.2) **pour MinGW, du même nombre de bits que le compilateur** (64 bits pour la chaîne livrée avec CLion). Un dossier d'Allegro contient `include/allegro5/allegro.h`, `lib/` et en général `bin/` (les DLL).

1. **File > Open**, choisir le dossier `BackToSchool` (celui qui contient `CMakeLists.txt`), puis **Open as Project** si CLion le demande.
2. Si Allegro n'est pas installé dans le compilateur lui-même, donner son dossier : dans la fenêtre de profil CMake qui s'ouvre (ou plus tard dans **Settings > Build, Execution, Deployment > CMake**), champ **CMake options**, écrire
   ```
   -DALLEGRO_DIR=C:/chemin/vers/allegro-5.0.10
   ```
   avec des barres obliques `/`, puis **OK**. CLion recharge CMake (sinon : **Tools > CMake > Reload CMake Project**). Une variable d'environnement `ALLEGRO_DIR` marche aussi.
3. Regarder l'onglet **CMake** en bas. Quand Allegro est trouvé, CMake dit d'où, et ce qu'il a pris :
   ```
   -- Allegro 5.0.10 trouve par ALLEGRO_DIR (C:/chemin/vers/allegro-5.0.10)
   --   en-tetes      : C:/chemin/vers/allegro-5.0.10/include
   --   bibliotheques : liballegro_acodec.dll.a, liballegro_audio.dll.a, ... (dans C:/chemin/vers/allegro-5.0.10/lib)
   --   forme         : une bibliotheque par module (allegro, allegro_font...)
   --   DLL           : 6 copiee(s) a cote des executables (depuis C:/chemin/vers/allegro-5.0.10/bin)
   ```
4. Choisir la configuration **backtoschool** en haut à droite, puis **Run** (Maj+F10). La fenêtre du jeu s'ouvre ; la console de CLion affiche les messages d'erreur du jeu, s'il y en a.

`donnees/` et les DLL d'Allegro sont copiées à côté de `backtoschool.exe` (dans `cmake-build-debug/`) : le jeu se lance depuis CLion même si le dossier `bin/` d'Allegro n'est pas dans le `PATH`, et il trouve ses données quel que soit le dossier de travail. Le jeu lit d'abord cette copie, et elle suit les sources :

- à chaque construction (celle que lance **Run**), même s'il n'y a rien à recompiler, tout fichier de `donnees/` qui manque dans la copie, ou dont la date ou la taille y diffère, est recopié : une donnée modifiée ou ajoutée est prise en compte au **Run** suivant. La date compte qu'elle soit plus récente ou plus ancienne : un fichier remplacé par une version antérieure (l'Explorateur de Windows et les archives `.zip` gardent la date d'origine) est recopié aussi. La construction l'annonce par `-- Copie des donnees du jeu : N fichier(s) copie(s)...` ;
- les DLL d'Allegro suivent la même règle, et celles d'un autre Allegro donné par `ALLEGRO_DIR` sont copiées à leur tour ;
- un fichier supprimé de `donnees/` n'est pas retiré de la copie ; une copie supprimée ou modifiée à la main est refaite par la construction suivante.

### Où CMake cherche Allegro

Dans cet ordre, et il s'arrête au premier qui trouve Allegro (ce qui est trouvé est ensuite vérifié, voir plus bas) :

1. `ALLEGRO_DIR` (option de CMake, sinon variable d'environnement) ;
2. pkg-config, s'il est installé : modules `allegro-5` (Allegro 5.2) ou `allegro-5.0` (Allegro 5.0) ;
3. les dossiers habituels et ceux du compilateur, sous tous les noms connus : une bibliothèque par module (`liballegro.dll.a`, `liballegro_font.dll.a`...), les noms des binaires officiels de la 5.0.10 pour MinGW (`liballegro-5.0.10-md.a`, `-mt`), le monolithe (`allegro_monolith`, `liballegro-5.0.10-monolith-md.a`...), avec ou sans `-debug`, puis les mêmes en bibliothèques statiques (`-static` : le jeu est alors lié avec `ALLEGRO_STATICLINK` et les bibliothèques de Windows qu'il faut) ;
4. en dernier recours, un essai de lien avec les noms nus (`-lallegro`, `-lallegro_font`...) : c'est le cas d'un Allegro copié dans les dossiers du compilateur, que le compilateur trouve mais pas CMake. Les DLL ne sont alors pas copiées : leur dossier doit être dans le `PATH`.

Ce qui est trouvé est toujours vérifié par un petit programme qui appelle les six modules du jeu (cœur, font, primitives, image, audio, acodec). Si l'Allegro donné par `ALLEGRO_DIR` ou par pkg-config ne se lie pas (fait pour un autre compilateur ou un autre nombre de bits, par exemple), CMake s'arrête avec un message qui donne les causes possibles et renvoie à l'erreur exacte de l'éditeur de liens : `cmake-build-debug/CMakeFiles/CMakeConfigureLog.yaml` (`cmake-build-debug/CMakeFiles/CMakeError.log` avec un CMake plus ancien que 3.26). Si c'est celui de l'étape 3 qui ne se lie pas, CMake passe à l'étape 4 (si elle échoue aussi, le message d'échec le cite parmi ce qui a été essayé).

**Allegro rangé dans un dossier dont le chemin a un accent** (un prénom dans `C:/Users/...`, par exemple) : l'éditeur de liens de MinGW n'ouvre pas un tel chemin. CMake prend alors la forme courte du dossier, écrite sans accent, et l'annonce : `-- Allegro : le chemin donne par ALLEGRO_DIR a un accent ; CMake prend sa forme courte...`. Si Windows n'a pas de forme courte pour ce dossier, CMake s'arrête et dit de déplacer Allegro dans un dossier sans accent (par exemple `C:/allegro-5.0.10`).

### Si CMake ne trouve pas Allegro

La configuration s'arrête avec un message en français, `Allegro 5 introuvable.`, qui liste ce qui a été essayé et dit quoi faire : ajouter `-DALLEGRO_DIR=C:/chemin/vers/allegro` dans **CMake options** (étape 2), puis recharger. Inutile de vider le cache ni d'effacer `cmake-build-debug` : CMake refait la recherche à chaque configuration, et rien de ce que la recherche ratée laisse dans le cache n'empêche la suivante. Si `ALLEGRO_DIR` ne contient pas `include/allegro5/allegro.h`, ou pas de bibliothèque dans `lib/`, le message le dit aussi. S'il manque seulement un module (un Allegro compilé sans `allegro_acodec`, par exemple, ou copié à moitié), le message nomme les bibliothèques trouvées et celle qui manque : le jeu a besoin des six modules `allegro`, `allegro_font`, `allegro_primitives`, `allegro_image`, `allegro_audio` et `allegro_acodec`.

### Les options

| Option (CMake options) | Par défaut | Effet |
|---|---|---|
| `-DALLEGRO_DIR=C:/chemin/vers/allegro` | vide | Dossier d'Allegro (`include/`, `lib/`, `bin/`) |
| `-DBTS_TESTS=ON` | `OFF` | Construit aussi les bancs de tests de `tests/` et les enregistre pour ctest |
| `-DBTS_COPIER_DLL=OFF` | `ON` | Ne copie pas les DLL d'Allegro à côté des exécutables |
| `-DBTS_STRICT=ON` | `OFF` | Tout avertissement de GCC ou de Clang devient une erreur (`-Werror`) |

Le code se compile en C11 strict (`-std=c11`, sans extensions GNU), avec `-Wall -Wextra -pedantic -Wshadow -Wstrict-prototypes -Wmissing-prototypes` : il ne donne aucun avertissement. (`-pedantic` a le même effet que `-Wpedantic`, mais un GCC plus ancien que 4.8 le connaît aussi.)

### Les mêmes étapes en ligne de commande

Depuis le dossier `BackToSchool`, avec le compilateur MinGW et Ninja dans le `PATH` (le générateur `-G "MinGW Makefiles"` marche aussi) :

```
cmake -S . -B cmake-build-debug -G Ninja -DCMAKE_BUILD_TYPE=Debug -DALLEGRO_DIR=C:/chemin/vers/allegro-5.0.10
cmake --build cmake-build-debug
cmake-build-debug\backtoschool.exe
```

## Les commandes

Le jeu se joue au clavier (et à la souris dans les menus) ou à la manette type Xbox ; les aides à l'écran suivent le dernier appareil utilisé. L'entrée **Contrôles** du menu résume ce tableau dans le jeu.

| Action | Clavier et souris | Manette |
|---|---|---|
| Se déplacer | Z, Q, S, D ou flèches | Stick gauche |
| Interagir, valider | E, Entrée (ou Entrée du pavé numérique) | A |
| Annuler, retour | Échap ou Retour arrière | B |
| Inventaire | TAB | Y |
| Choisir un objet rapide | 1 à 5 (rangée du haut ou pavé numérique), molette | LB (précédent), RB (suivant) |
| Mini-carte | M | Back (Select) |
| Pause | Échap | Start |
| Duel : jouer pierre, feuille ou ciseaux tout de suite | 1, 2, 3 | X, Y, B |
| Se déplacer dans les menus | Flèches (ou Z, Q, S, D), clic de souris | Croix directionnelle ou stick gauche |

La croix directionnelle de la manette sert aux menus ; elle ne déplace pas le personnage. Échap commande à la fois « annuler » et « pause », et c'est l'écran en cours qui choisit : il ferme d'abord l'inventaire ou le dialogue ouvert, et sinon met en pause. En duel, on peut aussi choisir son coup avec gauche et droite puis le valider (E, Entrée ou A) ; au moment de la mise, Annuler fait fuir.

## Où sont les choses

| Dossier ou fichier | Contenu |
|---|---|
| `src/` | Le jeu : 28 fichiers `.c` et leurs `.h`, un module par partie du document (carte, joueur, collisions, transports, inventaire, temps, menus, entrées, duel, PNJ, dialogue, interactions, quête, jeu, affichage, son, programme principal dans `main.c`) |
| `donnees/` | Ce que le jeu lit au démarrage : `monde.txt` (le plan), `sections/` (les morceaux du quartier), `pnj.txt` (les personnages), `images/` et `sons/` |
| `tests/` | Un banc de tests par module (`test_<module>.c`), le mini banc `mini_test.h`, la liste `modules.txt` (quels fichiers de `src/` chaque banc compile) et des données d'essai dans `tests/donnees/` |
| `specification/document-conception.txt` | Transcription des règles de votre document de conception |
| `specification/points-en-attente.md` | Ce que le document ne tranche pas, vos réponses, et ce que le code fait en attendant |
| `GUIDE-DU-CODE.md` | Le guide du code : comment il est organisé et comment le lire (voir ce fichier) |

## Les tests

Chaque module a son banc de tests : un petit programme `test_<module>` qui compile `tests/test_<module>.c` avec les fichiers de `src/` que nomme sa ligne de `tests/modules.txt`, puis affiche `BILAN ... : <n> verifications, <e> echecs` et rend 0 si tout passe. Il y a 22 bancs (la ligne `main` de `modules.txt` n'en a pas : le programme principal se vérifie en construisant le jeu).

Pour les construire, ajouter `-DBTS_TESTS=ON` dans **CMake options** (à la suite de `-DALLEGRO_DIR=...`, séparé par une espace), puis **OK**. CMake affiche `-- Tests : 22 bancs (tests/modules.txt) ; les lancer par ctest dans ...`.

- **Dans CLion** : chaque banc (`test_carte`, `test_duel`...) a sa configuration de lancement en haut à droite, comme `backtoschool`. Pour les lancer tous d'un coup avec ctest, prendre la configuration **All CTest** que CLion propose quand le projet a des tests ; si elle n'est pas dans la liste, la créer par **Run > Edit Configurations > + > CTest Application**.
- **En ligne de commande** : `cmake -S . -B cmake-build-debug -G Ninja -DCMAKE_BUILD_TYPE=Debug -DBTS_TESTS=ON -DALLEGRO_DIR=C:/chemin/vers/allegro-5.0.10`, puis `cmake --build cmake-build-debug`, puis `ctest --test-dir cmake-build-debug` (CMake 3.20 ou plus récent ; sinon `ctest` lancé depuis `cmake-build-debug`).

Les deux dossiers dont les tests ont besoin viennent de CMake, jamais écrits en dur : `RACINE_PROJET`, le dossier du projet (les tests y lisent `src/`, `donnees/` et `tests/donnees/`), et `DOSSIER_SORTIES_TESTS`, le dossier `sorties-tests/` de la construction, le seul où ils écrivent. Le jeu et les tests n'écrivent rien hors du dossier de construction.

**Projet dans un dossier dont le chemin a un accent** (un prénom dans `C:/Users/...`, un dossier « Année 1 »...) : les tests ouvrent leurs fichiers avec `fopen`, qui sous Windows ne comprend pas un tel chemin. CMake leur donne alors la forme courte du dossier, écrite sans accent (par exemple `PROJET~1` pour un dossier « Projet Clément »), et l'annonce par `-- Tests : chemin avec un accent, les tests recoivent sa forme courte :`, suivi de la forme courte de ce qui a un accent : `--   sources (RACINE_PROJET) : ...` pour le dossier du projet, `--   sorties (DOSSIER_SORTIES_TESTS) : ...` pour celui où les tests écrivent (dans le dossier de construction). Si Windows n'a pas de forme courte pour ce dossier (c'est réglable disque par disque), CMake s'arrête avec un message qui le dit : déplacer alors le projet dans un dossier sans accent (par exemple `C:/projets/BackToSchool`), ou laisser `BTS_TESTS` à `OFF`. Le jeu, lui, marche dans tous les cas : il n'ouvre que des chemins relatifs à son dossier.

## Allegro 5.0 et Allegro 5.2

Le code compile et marche avec les deux, sans option à changer : le même code a été construit et essayé avec Allegro 5.0.10 et avec Allegro 5.2.11. Les différences rencontrées, et ce que fait le code :

| Différence | Ce que fait le code |
|---|---|
| Sous Windows, `allegro.h` de la 5.0 inclut `windows.h`, qui déclare déjà une fonction `Rectangle()` | Le type des rectangles de l'écran s'appelle `RectanglePixels` (`src/menus.h`) |
| `al_init_font_addon` ne rend rien en 5.0 (un booléen en 5.2) | `main.c` l'appelle sans lire de résultat |
| `al_fclose` ne rend rien en 5.0 (un booléen en 5.2) | `tests/test_partie.c` ne lit pas son résultat |
| `al_premul_rgba` n'existe pas en 5.0 | Macro `PREMUL_RGBA`, même calcul (`src/affichage_interne.h`) |
| `al_draw_polygon` n'existe pas en 5.0 | Le bord du panneau en L est fait de rectangles pleins (`affichageBordEnL`, `src/affichage_ecrans.c`) |
| Manette : la 5.0 la lit par DirectInput (stick 0 = stick gauche, stick 2 = croix), la 5.2 par XInput (stick 0 = croix, stick 1 = stick gauche) ; les boutons ont les mêmes numéros | `MANETTE_STICK_CROIX` et `MANETTE_STICK_GAUCHE` (`src/entrees.h`) suivent `ALLEGRO_SUB_VERSION` |
| Avec la bibliothèque C msvcrt (MinGW 32 bits) et une 5.0 qui lit les PNG par GDI+, fermer Allegro par `atexit` pouvait bloquer le programme à la sortie | `main()` appelle `al_uninstall_system()` avant de rendre la main (`src/main.c`), et `tests/test_partie.c` aussi |
| Les modules pkg-config s'appellent `allegro-5` en 5.2 et `allegro-5.0` en 5.0 | `CMakeLists.txt` essaie les deux |

## Ce qui a été vérifié

Le 24/11/2026, puis de nouveau le 26/11 après le plan divisé par 4 et les vitesses doublées (tout ce qui suit, sauf le jeu en 32 bits, daté plus bas), sur un PC Windows 11 avec GCC 16.2 (MinGW-w64, 64 bits) et CMake 4.5. `CMakeLists.txt` demande CMake 3.16 au moins (le CMake livré avec CLion 2022 et suivants, plus récent, convient). Seul CMake 4.5 a été lancé ; la compatibilité avec un CMake ancien a été vérifiée en ramenant `cmake_minimum_required` à 3.16, 3.18 puis 3.19 dans des copies du projet (CMake 4.5 applique alors les règles de ces versions) : chaque copie se configure, se construit et passe les 22 bancs.

- **Allegro 5.2.11** trouvé par pkg-config : configuration et construction sans aucun avertissement (Ninja, Debug ; et Release avec `BTS_STRICT=ON`).
- **Allegro 5.0.10** donné par `ALLEGRO_DIR`, sans pkg-config : exécutable, `donnees/` et les 6 DLL d'Allegro à côté. Le jeu, lancé avec un `PATH` qui ne contient pas le dossier `bin/` d'Allegro et joué à la manette virtuelle (menu, présentation, déplacements, inventaire, mini-carte, pause, confirmation, retour au menu, Quitter), s'est fermé seul avec le code 0.
- **Autres installations d'Allegro 5.0.10**, chacune trouvée et annoncée par CMake : noms des binaires officiels (`liballegro-5.0.10-md.a`...), monolithe (une seule DLL), bibliothèques statiques — le jeu joué de la même façon s'est fermé avec le code 0 dans les trois cas ; Allegro trouvé par le compilateur seul, par la recherche (étape 3) puis par l'essai de lien (étape 4) ; Allegro rangé dans un dossier « Bibliothèques de Clément » et donné par `ALLEGRO_DIR` : pris sous sa forme courte, 6 DLL copiées, jeu joué jusqu'au code 0.
- **CLion et générateurs** : dossier de construction `cmake-build-debug` dans le projet, générateur « MinGW Makefiles » (mingw32-make), projet dans un dossier dont le nom a des espaces : tout se construit, et une deuxième configuration ne change rien. Dans ces trois cas, à la construction suivante et sans rien recompiler, ont été recopiés à côté de l'exécutable : un fichier de `donnees/` modifié, un fichier ajouté, un fichier ajouté avec une date de 2020, un fichier remplacé par une version datée de 2020 ; une copie supprimée, puis un fichier de la copie modifié à la main, ont été refaits. Une DLL d'Allegro remplacée par une version datée de 2020, puis remise, a été recopiée les deux fois. Avec mingw32-make, un autre Allegro (le monolithe) donné ensuite dans le même dossier de construction a vu sa DLL copiée. Projet rangé dans un dossier « Info & co » (le caractère `&`), `cmake-build-debug` dedans, générateur Ninja : construction, 6 DLL copiées, 22 bancs sur 22, jeu joué jusqu'au code 0. Projet rangé dans un dossier « Projet #2 [ING1] » (un `#` et des crochets), avec les tests : avec Ninja comme avec mingw32-make, construction et 22 bancs sur 22 ; avec Ninja, le jeu joué jusqu'au code 0. Avec le générateur multi-configuration « Ninja Multi-Config », Debug et Release se construisent aussi, chacune avec son exécutable, `donnees/` et les DLL dans son sous-dossier.
- **Allegro absent** : le message `Allegro 5 introuvable.` puis, dans le même dossier de construction, un `ALLEGRO_DIR` faux (message clair), puis le bon : la configuration réussit. **Allegro incomplet** (une copie sans `liballegro_acodec`) : par `ALLEGRO_DIR`, par les dossiers du compilateur ou par pkg-config, le message nomme les bibliothèques trouvées et `allegro_acodec` qui manque ; le bon `ALLEGRO_DIR` donné ensuite dans le même dossier, la configuration réussit.
- **Tests** : le 26/11, sur le quart du plan et avec les vitesses doublées, dans leur dernière version, les 22 bancs compilent sans avertissement et passent, soit 9 637 vérifications sans échec, avec Allegro 5.2.11 et 5.0.10 en 64 bits, et avec Allegro 5.0.10 en 32 bits (chaque banc compilé puis lancé seul, sans passer par CMake). Le même jour, `ctest` passe aussi les 22 bancs sur 22 dans le dossier dont le nom a des espaces et dans un dossier « Projet Clément » (forme courte donnée aux tests, puis le jeu joué à la manette depuis ce dossier : code 0) ; rien n'est écrit hors du dossier de construction. Le cas d'un disque sans formes courtes (CMake s'arrête avec son message) n'a pas pu être imité sur ce poste.
- **32 bits** : MinGW-w64 i686 avec la bibliothèque C msvcrt, comme les binaires officiels de la 5.0.10, et Allegro 5.0.10 compilé en 32 bits avec le chargeur PNG de Windows (GDI+). Les 22 bancs y passent, avec les mêmes vérifications qu'en 64 bits : le 24/11 sur le plan entier, de nouveau le 26/11 sur le quart du plan (9 637 vérifications sans échec). Le 24/11, le jeu joué à la manette virtuelle se ferme avec le code 0, et lancé sans ses données il affiche le fichier qui manque et se ferme avec le code 1. Un seul défaut est apparu (la fermeture d'Allegro décrite plus haut), il est corrigé. Par CMake, la construction 32 bits avec `ALLEGRO_DIR` marche aussi.

Pas vérifié : CLion lui-même (il n'est pas installé ici : son parcours a été suivi avec les commandes `cmake` et `ctest` qu'il lance, dossier `cmake-build-debug` compris), une manette physique (les essais utilisent une manette Xbox 360 virtuelle), un autre compilateur que GCC, et un vrai CMake plus ancien que la version 4.5 (seules ses règles ont été imitées, voir plus haut).

## Le plan et sa licence

Le plan du quartier autour de l'ECE (`donnees/monde.txt` et `donnees/sections/`) est tiré des données d'OpenStreetMap : © les contributeurs d'OpenStreetMap. Ces données sont sous licence ODbL 1.0 (Open Database License, https://www.openstreetmap.org/copyright), et les données du plan qui en sont tirées restent sous ODbL : si vous diffusez le jeu ou ses données, gardez la mention de la source et cette licence. Le jeu affiche le crédit « Plan : © les contributeurs d'OpenStreetMap » en bas de l'écran **Contrôles** du menu principal ; `monde.txt`, `pnj.txt` et les fichiers `meta.txt` des sections (les 32 sections du plan ; l'épicerie, qui n'en vient pas, ne le porte pas) le rappellent en commentaire. Le jeu n'utilise OpenStreetMap ni en ligne ni à l'exécution.

## Ce qui reste ouvert

Tout ce que le document de conception ne tranche pas, vos réponses, et ce que le code fait en attendant sont dans `specification/points-en-attente.md`.
