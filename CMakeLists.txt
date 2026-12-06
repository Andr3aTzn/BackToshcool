# BackToSchool : jeu 2D vu de dessus, en C11 avec Allegro 5 (5.0 ou 5.2).
# S'ouvre tel quel dans CLion (File > Open, choisir le dossier du projet). Voir LISEZMOI.md.
#
# Options (CLion : Settings > Build, Execution, Deployment > CMake > CMake options) :
#   -DALLEGRO_DIR=C:/chemin/vers/allegro   dossier d'Allegro : include/allegro5/allegro.h, lib/, souvent bin/
#                                           (une variable d'environnement ALLEGRO_DIR marche aussi)
#   -DBTS_TESTS=ON                          construit aussi les bancs de tests/ et les enregistre pour ctest
#   -DBTS_COPIER_DLL=OFF                    ne copie pas les DLL d'Allegro a cote des executables
#   -DBTS_STRICT=ON                         tout avertissement de GCC ou de Clang devient une erreur
#
# Allegro est cherche dans cet ordre ; CMake affiche ce qu'il a trouve (dossier, bibliotheques, version) :
# La recherche s'arrete a la premiere etape qui trouve Allegro, et ce qui est trouve est verifie par un essai
# de lien : s'il echoue, CMake s'arrete et dit pourquoi pour les etapes 1 et 2, et passe a l'etape 4 pour
# l'etape 3.
#   1. ALLEGRO_DIR ;
#   2. pkg-config, s'il existe : modules allegro-5 (Allegro 5.2) ou allegro-5.0 (Allegro 5.0) ;
#   3. les dossiers habituels et ceux du compilateur, sous tous les noms connus : une bibliotheque par module
#      (allegro, allegro_font...), noms des binaires officiels de la 5.0.10 pour MinGW (allegro-5.0.10-md,
#      -mt), monolithe (allegro_monolith, allegro-5.0.10-monolith-md...), avec ou sans -debug, puis les
#      memes en bibliotheques statiques ;
#   4. un essai de lien avec les noms nus (Allegro copie dans les dossiers du compilateur : le compilateur
#      le trouve, CMake non).
# Chaque configuration refait la recherche, et rien de ce qu'une recherche ratee laisse dans le cache
# (entrees internes de pkg-config, par exemple) n'empeche la suivante : apres un echec, donner ALLEGRO_DIR et
# recharger CMake suffit, sans vider le cache.

cmake_minimum_required(VERSION 3.16...4.0)
project(BackToSchool LANGUAGES C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

option(BTS_STRICT "Tout avertissement de GCC ou de Clang devient une erreur" OFF)
option(BTS_TESTS "Construire les bancs de tests de tests/ et les enregistrer pour ctest" OFF)
option(BTS_COPIER_DLL "Copier les DLL d'Allegro a cote des executables" ON)
set(ALLEGRO_DIR "" CACHE PATH "Dossier d'Allegro 5 : contient include/allegro5/allegro.h, lib/ et souvent bin/")

include(CheckCSourceCompiles)
include(CMakePushCheckState)

# Les six modules d'Allegro du jeu, dans l'ordre du lien (chacun avant ceux dont il depend).
set(BTS_MODULES allegro_acodec allegro_audio allegro_image allegro_primitives allegro_font allegro)
set(BTS_BESOIN "Le jeu a besoin des six modules : allegro (le coeur), allegro_font, allegro_primitives, \
allegro_image, allegro_audio et allegro_acodec")

# Bibliotheques de Windows a ajouter quand Allegro est statique (d'apres le CMakeLists d'Allegro 5.0 :
# systeme, Direct3D, DirectInput, DirectSound, OpenGL, GDI+ ; stdc++ pour ses fichiers C++).
set(BTS_SYSTEME_STATIQUE gdiplus uuid dsound d3d9 dinput8 dxguid opengl32 glu32 kernel32 user32 gdi32
    comdlg32 ole32 shell32 advapi32 winmm psapi shlwapi stdc++)

# Petit programme qui appelle les six modules : l'essai de lien verifie que ce qui a ete trouve marche
# vraiment avec ce compilateur (meme nombre de bits, memes conventions).
set(BTS_PROGRAMME_ESSAI [=[
#include <allegro5/allegro.h>
#include <allegro5/allegro_acodec.h>
#include <allegro5/allegro_audio.h>
#include <allegro5/allegro_font.h>
#include <allegro5/allegro_image.h>
#include <allegro5/allegro_primitives.h>
int main(void) {
    if (!al_init()) {
        return 1;
    }
    al_init_font_addon();
    al_init_primitives_addon();
    al_init_image_addon();
    al_install_audio();
    al_init_acodec_addon();
    return al_get_allegro_version() == 0;
}
]=])

# ---------------------------------------------------------------------------------------------------------
# Outils de recherche
# ---------------------------------------------------------------------------------------------------------

# find_library (genre LIBRARY) ou find_path (genre PATH) sans rien laisser dans le cache : une recherche
# ratee ne doit pas empecher la suivante. ARGN : les arguments de find_library ou de find_path.
function(bts_trouver genre resultat)
    unset(BTS_TROUVE CACHE)
    if(genre STREQUAL "LIBRARY")
        find_library(BTS_TROUVE ${ARGN})
    else()
        find_path(BTS_TROUVE ${ARGN})
    endif()
    if(BTS_TROUVE)
        set(${resultat} "${BTS_TROUVE}" PARENT_SCOPE)
    else()
        set(${resultat} "" PARENT_SCOPE)
    endif()
    unset(BTS_TROUVE CACHE)
endfunction()

# Version d'Allegro (ex. 5.0.10) lue dans <entetes>/allegro5/base.h ; vide si le fichier manque.
function(bts_lire_version entetes resultat)
    set(version "")
    if(EXISTS "${entetes}/allegro5/base.h")
        file(STRINGS "${entetes}/allegro5/base.h" lignes REGEX "^#define ALLEGRO_[A-Z_]*VERSION[ \t]+[0-9]+")
        set(nombres "")
        foreach(nom VERSION SUB_VERSION WIP_VERSION)
            if(lignes MATCHES "#define ALLEGRO_${nom}[ \t]+([0-9]+)")
                list(APPEND nombres "${CMAKE_MATCH_1}")
            endif()
        endforeach()
        list(LENGTH nombres n)
        if(n EQUAL 3)
            string(REPLACE ";" "." version "${nombres}")
        endif()
    endif()
    set(${resultat} "${version}" PARENT_SCOPE)
endfunction()

# Cherche les bibliotheques d'Allegro sous toutes les formes connues, d'abord en DLL puis en statique.
# version : celle des en-tetes (elle entre dans les noms des binaires officiels) ; ARGN : ou chercher
# (options de find_library). Resultats : BTS_LIBS (fichiers, dans l'ordre du lien, vide si rien),
# BTS_FORME (texte pour le message), BTS_STATIQUE (ON pour des bibliotheques statiques), BTS_PARTIEL (si
# rien de complet : la forme qui a le plus de modules, avec les fichiers trouves et les modules manquants ;
# vide si aucune bibliotheque d'Allegro n'existe sous aucun nom).
function(bts_chercher_bibliotheques version)
    set(v "${version}")
    set(suffixes_OFF "" "-debug")
    set(suffixes_ON "-static" "-debug-static")
    set(monolithes_OFF allegro_monolith allegro_monolith-debug)
    set(monolithes_ON allegro_monolith-static allegro_monolith-debug-static)
    foreach(crt md mt)
        list(APPEND suffixes_OFF "-${v}-${crt}" "-${v}-${crt}-debug" "-debug-${v}-${crt}")
        list(APPEND suffixes_ON "-${v}-static-${crt}" "-${v}-static-${crt}-debug" "-debug-${v}-static-${crt}")
        list(APPEND monolithes_OFF "allegro-${v}-monolith-${crt}" "allegro-${v}-monolith-${crt}-debug"
            "allegro-debug-${v}-monolith-${crt}")
        list(APPEND monolithes_ON "allegro-${v}-monolith-static-${crt}"
            "allegro-${v}-monolith-static-${crt}-debug" "allegro-debug-${v}-monolith-static-${crt}")
    endforeach()
    list(LENGTH BTS_MODULES attendus)
    set(BTS_PARTIEL "" PARENT_SCOPE)
    set(meilleur 0)
    set(partiel "")
    foreach(statique OFF ON)
        # une bibliotheque par module, toutes du meme nom de forme ; chaque module est cherche, meme apres un
        # absent, pour pouvoir dire lesquels manquent
        foreach(suffixe IN LISTS suffixes_${statique})
            set(fichiers "")
            set(noms "")
            set(manquants "")
            foreach(module IN LISTS BTS_MODULES)
                bts_trouver(LIBRARY fichier NAMES "${module}${suffixe}" ${ARGN})
                if(fichier)
                    list(APPEND fichiers "${fichier}")
                    get_filename_component(nom "${fichier}" NAME)
                    list(APPEND noms "${nom}")
                else()
                    set(m "${module}${suffixe}")
                    list(APPEND manquants "${m} (lib${m}.dll.a, lib${m}.a ou ${m}.lib)")
                endif()
            endforeach()
            list(LENGTH fichiers trouves)
            if(trouves EQUAL attendus)
                set(BTS_LIBS "${fichiers}" PARENT_SCOPE)
                set(BTS_FORME "une bibliotheque par module (allegro${suffixe}, allegro_font${suffixe}...)"
                    PARENT_SCOPE)
                set(BTS_STATIQUE ${statique} PARENT_SCOPE)
                return()
            endif()
            if(trouves GREATER meilleur)
                set(meilleur ${trouves})
                string(REPLACE ";" ", " noms "${noms}")
                string(REPLACE ";" ", " manquants "${manquants}")
                set(partiel "Bibliotheques trouvees : ${noms}. Manque : ${manquants}")
            endif()
        endforeach()
        # monolithe : tous les modules dans une seule bibliotheque
        bts_trouver(LIBRARY fichier NAMES ${monolithes_${statique}} ${ARGN})
        if(fichier)
            set(BTS_LIBS "${fichier}" PARENT_SCOPE)
            set(BTS_FORME "monolithe (tous les modules dans une seule bibliotheque)" PARENT_SCOPE)
            set(BTS_STATIQUE ${statique} PARENT_SCOPE)
            return()
        endif()
    endforeach()
    set(BTS_LIBS "" PARENT_SCOPE)
    set(BTS_PARTIEL "${partiel}" PARENT_SCOPE)
endfunction()

# Essai de lien de BTS_PROGRAMME_ESSAI avec les en-tetes BTS_INCLUDES, les options BTS_OPTIONS_C et
# BTS_OPTIONS_LIEN, et les bibliotheques ARGN (ALLEGRO_STATICLINK si BTS_STATIQUE). resultat : vrai ou faux.
function(bts_essai_de_lien resultat)
    cmake_push_check_state(RESET)
    set(CMAKE_REQUIRED_QUIET ON)
    set(CMAKE_REQUIRED_INCLUDES ${BTS_INCLUDES})
    string(REPLACE ";" " " CMAKE_REQUIRED_FLAGS "${BTS_OPTIONS_C}")
    set(CMAKE_REQUIRED_LINK_OPTIONS ${BTS_OPTIONS_LIEN})
    set(CMAKE_REQUIRED_LIBRARIES ${ARGN})
    if(BTS_STATIQUE)
        set(CMAKE_REQUIRED_DEFINITIONS -DALLEGRO_STATICLINK)
    endif()
    unset(BTS_LIEN_REUSSI CACHE)
    check_c_source_compiles("${BTS_PROGRAMME_ESSAI}" BTS_LIEN_REUSSI)
    if(BTS_LIEN_REUSSI)
        set(${resultat} TRUE PARENT_SCOPE)
    else()
        set(${resultat} FALSE PARENT_SCOPE)
    endif()
    unset(BTS_LIEN_REUSSI CACHE)
    cmake_pop_check_state()
endfunction()

# DLL d'Allegro qui vont avec les bibliotheques BTS_LIBS, cherchees dans les dossiers ARGN. Pour une
# bibliotheque lib<nom>.dll.a (ou <nom>.lib), on essaie <nom>.dll, <nom>-<serie>.dll (DLL compilees par
# Allegro lui-meme, ex. allegro_font-5.0.dll) et <module>-<serie>.dll. serie : ex. 5.0.
function(bts_trouver_dll resultat serie)
    set(dlls "")
    foreach(fichier IN LISTS BTS_LIBS)
        get_filename_component(nom "${fichier}" NAME)
        string(REGEX REPLACE "^lib" "" nom "${nom}")
        string(REGEX REPLACE "(\\.dll)?\\.a$|\\.lib$" "" nom "${nom}")
        string(REGEX MATCH "^[a-z_]+" module "${nom}")
        set(trouvee "")
        foreach(dossier IN LISTS ARGN)
            foreach(candidat "${nom}.dll" "${nom}-${serie}.dll" "${module}-${serie}.dll")
                if(NOT trouvee AND EXISTS "${dossier}/${candidat}")
                    set(trouvee "${dossier}/${candidat}")
                endif()
            endforeach()
        endforeach()
        if(trouvee)
            list(APPEND dlls "${trouvee}")
        endif()
    endforeach()
    set(${resultat} "${dlls}" PARENT_SCOPE)
endfunction()

# Noms des fichiers de BTS_LIBS, separes par des virgules (pour les messages).
function(bts_noms_bibliotheques resultat)
    set(noms "")
    foreach(fichier IN LISTS BTS_LIBS)
        get_filename_component(nom "${fichier}" NAME)
        list(APPEND noms "${nom}")
    endforeach()
    string(REPLACE ";" ", " noms "${noms}")
    set(${resultat} "${noms}" PARENT_SCOPE)
endfunction()

# bts_chemin_ascii(<variable> <dossier existant>) : le dossier lui-meme s'il est en ASCII ; sinon, sous
# Windows, sa forme courte 8.3 (en ASCII), demandee a cmd depuis ce dossier ; vide si elle n'existe pas
# (noms courts desactives sur ce disque). Sert pour le dossier d'Allegro (l'editeur de liens de MinGW
# n'ouvre pas un chemin avec un accent) et pour les chemins donnes aux tests (fopen non plus).
function(bts_chemin_ascii variable dossier)
    set(resultat "${dossier}")
    if(dossier MATCHES "[^ -~]")
        set(resultat "")
        if(CMAKE_HOST_WIN32)
            execute_process(COMMAND cmd /c for %I in "(.)" do @echo %~fsI
                WORKING_DIRECTORY "${dossier}" RESULT_VARIABLE code OUTPUT_VARIABLE court
                OUTPUT_STRIP_TRAILING_WHITESPACE ERROR_QUIET)
            file(TO_CMAKE_PATH "${court}" court)
            if(code EQUAL 0 AND NOT court MATCHES "[^ -~]" AND IS_DIRECTORY "${court}")
                set(resultat "${court}")
            endif()
        endif()
    endif()
    set(${variable} "${resultat}" PARENT_SCOPE)
endfunction()

# ---------------------------------------------------------------------------------------------------------
# Recherche d'Allegro (BTS_METHODE dit qui l'a trouve ; BTS_ESSAYE garde ce qui a echoue, pour le message)
# ---------------------------------------------------------------------------------------------------------
set(BTS_METHODE "")
set(BTS_ESSAYE "")
set(BTS_INCLUDES "")
set(BTS_OPTIONS_C "")
set(BTS_OPTIONS_LIEN "")
set(BTS_LIBS "")
set(BTS_LIBS_SYSTEME "")
set(BTS_STATIQUE OFF)
set(BTS_VERSION "")
set(BTS_DOSSIERS_DLL "")
set(BTS_NOMS_ESSAYES "allegro, allegro_font... / allegro-<version>-md et -mt / allegro_monolith / \
allegro-<version>-monolith-md et -mt / les memes avec -debug, puis en statique (-static, -<version>-static-md...)")
if(CMAKE_SIZEOF_VOID_P EQUAL 8)
    set(BTS_BITS 64)
else()
    set(BTS_BITS 32)
endif()

# 1. ALLEGRO_DIR : variable de CMake, sinon variable d'environnement.
set(BTS_DOSSIER "${ALLEGRO_DIR}")
set(BTS_ORIGINE "ALLEGRO_DIR")
if(NOT BTS_DOSSIER AND DEFINED ENV{ALLEGRO_DIR})
    set(BTS_DOSSIER "$ENV{ALLEGRO_DIR}")
    set(BTS_ORIGINE "la variable d'environnement ALLEGRO_DIR")
endif()
if(BTS_DOSSIER)
    file(TO_CMAKE_PATH "${BTS_DOSSIER}" BTS_DOSSIER)
    if(NOT EXISTS "${BTS_DOSSIER}/include/allegro5/allegro.h")
        message(FATAL_ERROR "Allegro : ${BTS_ORIGINE} vaut ${BTS_DOSSIER}, mais ce dossier ne contient pas "
            "include/allegro5/allegro.h.\nDonner le dossier d'Allegro lui-meme, celui qui contient include/, lib/ "
            "et bin/ (dans CLion : Settings > Build, Execution, Deployment > CMake > CMake options : "
            "-DALLEGRO_DIR=C:/chemin/vers/allegro), puis recharger CMake.")
    endif()
    # Un accent dans ce chemin (un prenom dans C:/Users/..., par exemple) : l'editeur de liens de MinGW ne
    # l'ouvre pas ; la forme courte 8.3 du meme dossier, en ASCII, marche.
    bts_chemin_ascii(dossier_ascii "${BTS_DOSSIER}")
    if(dossier_ascii STREQUAL "")
        message(FATAL_ERROR "Allegro : ${BTS_ORIGINE} vaut ${BTS_DOSSIER} ; ce chemin a un accent (ou une "
            "autre lettre hors ASCII) et Windows ne lui donne pas de nom court en ASCII. L'editeur de liens de "
            "MinGW ne sait pas ouvrir un tel chemin.\nDeplacer Allegro dans un dossier sans accent (par exemple "
            "C:/allegro-5.0.10), donner ce dossier par -DALLEGRO_DIR (dans CLion : Settings > Build, Execution, "
            "Deployment > CMake > CMake options), puis recharger CMake.")
    elseif(NOT dossier_ascii STREQUAL BTS_DOSSIER)
        message(STATUS "Allegro : le chemin donne par ${BTS_ORIGINE} a un accent ; CMake prend sa forme courte, "
            "que l'editeur de liens sait ouvrir : ${dossier_ascii}")
        set(BTS_DOSSIER "${dossier_ascii}")
    endif()
    bts_lire_version("${BTS_DOSSIER}/include" BTS_VERSION)
    bts_chercher_bibliotheques("${BTS_VERSION}" PATHS "${BTS_DOSSIER}/lib" "${BTS_DOSSIER}" NO_DEFAULT_PATH)
    if(NOT BTS_LIBS AND BTS_PARTIEL)
        message(FATAL_ERROR "Allegro : ${BTS_ORIGINE} vaut ${BTS_DOSSIER} ; les en-tetes y sont, mais des "
            "bibliotheques d'Allegro manquent dans ${BTS_DOSSIER}/lib.\n${BTS_PARTIEL}.\n${BTS_BESOIN}.\n"
            "Prendre un Allegro complet (compile avec tous ces modules) ou y ajouter les bibliotheques qui "
            "manquent, puis recharger CMake.")
    elseif(NOT BTS_LIBS)
        message(FATAL_ERROR "Allegro : ${BTS_ORIGINE} vaut ${BTS_DOSSIER} ; les en-tetes y sont, mais aucune "
            "bibliotheque d'Allegro dans ${BTS_DOSSIER}/lib (noms essayes : ${BTS_NOMS_ESSAYES}, avec les "
            "extensions .dll.a, .a et .lib).\nVerifier que ce dossier est celui d'Allegro pour MinGW, complet "
            "(include/, lib/, bin/).")
    endif()
    set(BTS_METHODE "${BTS_ORIGINE} (${BTS_DOSSIER})")
    set(BTS_INCLUDES "${BTS_DOSSIER}/include")
    set(BTS_DOSSIERS_DLL "${BTS_DOSSIER}/bin" "${BTS_DOSSIER}/lib" "${BTS_DOSSIER}")
else()
    list(APPEND BTS_ESSAYE "ALLEGRO_DIR : non donne (ni option de CMake, ni variable d'environnement)")
endif()

# 2. pkg-config : Allegro 5.2 (allegro-5...), sinon Allegro 5.0 (allegro-5.0...).
if(NOT BTS_METHODE)
    find_package(PkgConfig QUIET)
    if(PKG_CONFIG_FOUND)
        foreach(serie 5 5.0)
            set(modules_pc "")
            foreach(module IN LISTS BTS_MODULES)
                list(APPEND modules_pc "${module}-${serie}")
            endforeach()
            pkg_check_modules(BTS_PC QUIET ${modules_pc})
            if(BTS_PC_FOUND)
                set(BTS_METHODE "pkg-config (modules allegro-${serie}, allegro_font-${serie}...)")
                set(BTS_LIBS ${BTS_PC_LINK_LIBRARIES})
                set(BTS_INCLUDES ${BTS_PC_INCLUDE_DIRS})
                set(BTS_OPTIONS_C ${BTS_PC_CFLAGS_OTHER})
                set(BTS_OPTIONS_LIEN ${BTS_PC_LDFLAGS_OTHER})
                bts_trouver(PATH entetes allegro5/base.h
                    HINTS ${BTS_PC_INCLUDE_DIRS} ${CMAKE_C_IMPLICIT_INCLUDE_DIRECTORIES})
                bts_lire_version("${entetes}" BTS_VERSION)
                break()
            endif()
            # lesquels manquent (pkg-config --exists module par module ; rien n'entre dans le cache)
            set(presents "")
            set(absents "")
            foreach(module IN LISTS modules_pc)
                execute_process(COMMAND "${PKG_CONFIG_EXECUTABLE}" --exists "${module}"
                    RESULT_VARIABLE code OUTPUT_QUIET ERROR_QUIET)
                if(code EQUAL 0)
                    list(APPEND presents "${module}")
                else()
                    list(APPEND absents "${module}")
                endif()
            endforeach()
            if(presents)
                string(REPLACE ";" ", " presents "${presents}")
                string(REPLACE ";" ", " absents "${absents}")
                list(APPEND BTS_ESSAYE "pkg-config : modules allegro-${serie}... incomplets. Trouves : ${presents}. \
Manque : ${absents}. ${BTS_BESOIN}")
            else()
                list(APPEND BTS_ESSAYE "pkg-config : modules allegro-${serie}, allegro_font-${serie}... introuvables")
            endif()
        endforeach()
    else()
        list(APPEND BTS_ESSAYE "pkg-config : absent")
    endif()
endif()

# 3. Dossiers habituels de CMake et dossiers du compilateur, sous tous les noms connus.
set(BTS_METHODE_RECHERCHE "la recherche dans les dossiers habituels et ceux du compilateur")
if(NOT BTS_METHODE)
    bts_trouver(PATH entetes allegro5/allegro.h HINTS ${CMAKE_C_IMPLICIT_INCLUDE_DIRECTORIES})
    if(entetes)
        bts_lire_version("${entetes}" BTS_VERSION)
        bts_chercher_bibliotheques("${BTS_VERSION}" HINTS ${CMAKE_C_IMPLICIT_LINK_DIRECTORIES})
    endif()
    if(entetes AND BTS_LIBS)
        set(BTS_METHODE "${BTS_METHODE_RECHERCHE}")
        set(BTS_INCLUDES "${entetes}")
    elseif(NOT entetes)
        list(APPEND BTS_ESSAYE "${BTS_METHODE_RECHERCHE} : en-tete allegro5/allegro.h introuvable")
    elseif(BTS_PARTIEL)
        list(APPEND BTS_ESSAYE "${BTS_METHODE_RECHERCHE} : en-tetes dans ${entetes}, mais des bibliotheques \
manquent. ${BTS_PARTIEL}. ${BTS_BESOIN}")
    else()
        list(APPEND BTS_ESSAYE "${BTS_METHODE_RECHERCHE} : en-tetes dans ${entetes}, mais aucune bibliotheque \
d'Allegro (noms essayes : ${BTS_NOMS_ESSAYES})")
    endif()
endif()

# Pour 2 et 3 : les DLL sont d'habitude dans bin/, a cote de lib/.
if(BTS_LIBS AND NOT BTS_DOSSIERS_DLL)
    list(GET BTS_LIBS 0 premiere)
    get_filename_component(dossier_lib "${premiere}" DIRECTORY)
    get_filename_component(dossier_bin "${dossier_lib}/../bin" ABSOLUTE)
    set(BTS_DOSSIERS_DLL "${dossier_bin}" "${dossier_lib}")
endif()

# Essai de lien de ce qui a ete trouve. Allegro statique : bibliotheques de Windows, puis libpng et zlib
# si elles manquent encore (chargeur PNG d'Allegro compile avec libpng).
if(BTS_METHODE)
    if(WIN32 AND BTS_STATIQUE)
        set(BTS_LIBS_SYSTEME ${BTS_SYSTEME_STATIQUE})
    endif()
    bts_essai_de_lien(lien_ok ${BTS_LIBS} ${BTS_LIBS_SYSTEME})
    if(NOT lien_ok AND BTS_STATIQUE)
        bts_trouver(LIBRARY png NAMES png16 png libpng16 libpng
            HINTS ${BTS_DOSSIERS_DLL} ${CMAKE_C_IMPLICIT_LINK_DIRECTORIES})
        bts_trouver(LIBRARY zlib NAMES z zlib HINTS ${BTS_DOSSIERS_DLL} ${CMAKE_C_IMPLICIT_LINK_DIRECTORIES})
        if(png AND zlib)
            bts_essai_de_lien(lien_ok ${BTS_LIBS} ${png} ${zlib} ${BTS_LIBS_SYSTEME})
            if(lien_ok)
                set(BTS_LIBS_SYSTEME ${png} ${zlib} ${BTS_LIBS_SYSTEME})
            endif()
        endif()
    endif()
    if(NOT lien_ok)
        bts_noms_bibliotheques(liste)
        set(raison "Allegro trouve par ${BTS_METHODE} (${liste}), mais un petit programme ne se lie pas avec. \
Causes possibles : bibliotheques faites pour un autre compilateur ou un autre nombre de bits (ce compilateur : \
${BTS_BITS} bits, ${CMAKE_C_COMPILER_ID} ${CMAKE_C_COMPILER_VERSION}) ; chemin d'Allegro avec un accent ; \
Allegro statique auquel manquent des bibliotheques dont il depend. L'erreur exacte de l'editeur de liens est \
dans ${CMAKE_BINARY_DIR}/CMakeFiles/CMakeConfigureLog.yaml (CMakeFiles/CMakeError.log avant CMake 3.26)")
        if(NOT BTS_METHODE STREQUAL BTS_METHODE_RECHERCHE)
            message(FATAL_ERROR "${raison}.\nLire cette erreur, puis prendre l'Allegro qui va avec ce compilateur "
                "(MinGW ${BTS_BITS} bits), range dans un dossier sans accent, et donner son dossier par "
                "-DALLEGRO_DIR=C:/chemin/vers/allegro (dans CLion : Settings > Build, Execution, Deployment > "
                "CMake > CMake options), puis recharger CMake.")
        endif()
        list(APPEND BTS_ESSAYE "${raison}")
        set(BTS_METHODE "")
        set(BTS_LIBS "")
        set(BTS_LIBS_SYSTEME "")
        set(BTS_STATIQUE OFF)
        set(BTS_VERSION "")
        set(BTS_DOSSIERS_DLL "")
    endif()
endif()

# 4. Essai de lien avec les noms nus : Allegro copie dans les dossiers du compilateur.
if(NOT BTS_METHODE)
    set(BTS_INCLUDES "")
    bts_essai_de_lien(lien_ok ${BTS_MODULES})
    if(lien_ok)
        set(BTS_METHODE "le compilateur lui-meme (essai de lien avec -lallegro, -lallegro_font...)")
        set(BTS_LIBS ${BTS_MODULES})
        set(BTS_FORME "une bibliotheque par module, noms nus")
        bts_trouver(PATH entetes allegro5/base.h HINTS ${CMAKE_C_IMPLICIT_INCLUDE_DIRECTORIES})
        bts_lire_version("${entetes}" BTS_VERSION)
    else()
        list(APPEND BTS_ESSAYE "essai de lien avec les noms nus (-lallegro, -lallegro_font...) : echec")
    endif()
endif()

if(NOT BTS_METHODE)
    string(REPLACE ";" "\n  - " essaye "${BTS_ESSAYE}")
    message(FATAL_ERROR "Allegro 5 introuvable.\n"
        "Ce qui a ete essaye :\n  - ${essaye}\n"
        "Que faire : indiquer a CMake le dossier d'Allegro 5, celui qui contient include/allegro5/allegro.h, "
        "lib/ et bin/.\n"
        "  Dans CLion : Settings > Build, Execution, Deployment > CMake > CMake options, ajouter\n"
        "      -DALLEGRO_DIR=C:/chemin/vers/allegro\n"
        "  puis OK : CLion recharge CMake (sinon : Tools > CMake > Reload CMake Project). Inutile de vider "
        "le cache.\n"
        "  En ligne de commande : cmake -DALLEGRO_DIR=C:/chemin/vers/allegro <dossier de construction>")
endif()
if(BTS_VERSION AND NOT BTS_VERSION MATCHES "^5\\.")
    message(FATAL_ERROR "Allegro ${BTS_VERSION} trouve par ${BTS_METHODE} : le jeu demande Allegro 5 "
        "(5.0 ou 5.2). Donner le dossier d'un Allegro 5 par -DALLEGRO_DIR=C:/chemin/vers/allegro.")
endif()

# DLL a copier a cote des executables (rien a copier pour un Allegro statique).
set(BTS_DLL "")
if(NOT BTS_STATIQUE AND BTS_VERSION AND BTS_DOSSIERS_DLL)
    string(REGEX MATCH "^[0-9]+\\.[0-9]+" serie "${BTS_VERSION}")
    bts_trouver_dll(BTS_DLL "${serie}" ${BTS_DOSSIERS_DLL})
endif()

# Ce qui a ete trouve.
if(BTS_VERSION)
    message(STATUS "Allegro ${BTS_VERSION} trouve par ${BTS_METHODE}")
else()
    message(STATUS "Allegro trouve par ${BTS_METHODE} (version non lue : allegro5/base.h introuvable)")
endif()
if(BTS_INCLUDES)
    string(REPLACE ";" ", " liste "${BTS_INCLUDES}")
    message(STATUS "  en-tetes      : ${liste}")
endif()
bts_noms_bibliotheques(noms)
list(GET BTS_LIBS 0 premiere)
if(IS_ABSOLUTE "${premiere}")
    get_filename_component(dossier_lib "${premiere}" DIRECTORY)
    message(STATUS "  bibliotheques : ${noms} (dans ${dossier_lib})")
else()
    message(STATUS "  bibliotheques : ${noms}")
endif()
if(BTS_FORME)
    message(STATUS "  forme         : ${BTS_FORME}")
endif()
if(BTS_STATIQUE)
    string(REPLACE ";" ", " liste "${BTS_LIBS_SYSTEME}")
    message(STATUS "  statique      : ALLEGRO_STATICLINK, avec ${liste}")
elseif(NOT BTS_DLL)
    message(STATUS "  DLL           : aucune trouvee a cote des bibliotheques ; le dossier des DLL d'Allegro "
        "doit etre dans le PATH pour lancer le jeu")
elseif(BTS_COPIER_DLL)
    list(LENGTH BTS_DLL n)
    list(GET BTS_DLL 0 premiere)
    get_filename_component(dossier_dll "${premiere}" DIRECTORY)
    message(STATUS "  DLL           : ${n} copiee(s) a cote des executables (depuis ${dossier_dll})")
    list(LENGTH BTS_LIBS m)
    if(n LESS m)
        message(STATUS "  attention     : ${n} DLL trouvee(s) pour ${m} bibliotheques ; les autres doivent etre "
            "dans le PATH pour lancer le jeu")
    endif()
else()
    message(STATUS "  DLL           : non copiees (BTS_COPIER_DLL=OFF) ; leur dossier doit etre dans le PATH")
endif()

# Allegro tel que les cibles le voient. Les en-tetes d'Allegro sont SYSTEM : leurs avertissements eventuels
# (autre compilateur que le notre) ne sont pas ceux du jeu.
add_library(bts_allegro INTERFACE)
if(BTS_INCLUDES)
    target_include_directories(bts_allegro SYSTEM INTERFACE ${BTS_INCLUDES})
endif()
if(BTS_OPTIONS_C)
    target_compile_options(bts_allegro INTERFACE ${BTS_OPTIONS_C})
endif()
if(BTS_OPTIONS_LIEN)
    target_link_options(bts_allegro INTERFACE ${BTS_OPTIONS_LIEN})
endif()
if(BTS_STATIQUE)
    target_compile_definitions(bts_allegro INTERFACE ALLEGRO_STATICLINK)
endif()
target_link_libraries(bts_allegro INTERFACE ${BTS_LIBS} ${BTS_LIBS_SYSTEME})
if(MINGW OR UNIX)
    target_link_libraries(bts_allegro INTERFACE m)
endif()

# ---------------------------------------------------------------------------------------------------------
# Le jeu et les tests
# ---------------------------------------------------------------------------------------------------------

if(BTS_STRICT AND NOT CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    message(STATUS "BTS_STRICT sans effet : il ne vaut que pour GCC et Clang "
        "(compilateur : ${CMAKE_C_COMPILER_ID})")
endif()

# Tous les executables (le jeu et les bancs de tests) sont dans le dossier de construction, plus un
# sous-dossier par configuration avec un generateur multi-configuration (la disposition par defaut, fixee
# ici pour que les copies ci-dessous tombent a cote d'eux meme si CMAKE_RUNTIME_OUTPUT_DIRECTORY est regle).
# Les copies nomment ce dossier sans $<TARGET_FILE_DIR:...> : jusqu'a CMake 3.18 (politique CMP0112), cette
# expression rendrait la cible de copie dependante de l'executable, qui depend d'elle (cycle).
get_property(bts_multi_config GLOBAL PROPERTY GENERATOR_IS_MULTI_CONFIG)
if(bts_multi_config)
    set(bts_dossier_executables "${PROJECT_BINARY_DIR}/$<CONFIG>")
else()
    set(bts_dossier_executables "${PROJECT_BINARY_DIR}")
endif()
# Les copies a cote des executables : donnees/ (main.c lit d'abord cette copie) et, avec BTS_COPIER_DLL, les
# DLL d'Allegro (le jeu se lance alors depuis CLion meme si leur dossier n'est pas dans le PATH).
# Chaque copie est une cible lancee a CHAQUE construction (bts_donnees, bts_dll), sans recompiler ni relier :
# elle execute un petit script ecrit ici dans CMakeFiles/, qui recopie tout fichier absent de la copie ou
# dont la date ou la taille y differe. La date compte qu'elle soit plus recente OU plus ancienne : un fichier
# remplace par une version anterieure (l'Explorateur de Windows et les archives .zip gardent les dates) est
# recopie aussi, comme un autre Allegro donne par ALLEGRO_DIR ; un fichier ajoute a donnees/ est vu sans
# reconfigurer. La copie garde la date du fichier. Un fichier supprime des sources reste dans la copie.
# Pas de commande POST_BUILD : avec Ninja, elle est imbriquee dans la commande de lien (un cmd.exe dans un
# autre), et le caractere & dans le chemin du dossier de construction (un dossier "Info & co", par exemple)
# la couperait.
set(BTS_SCRIPT_COPIE [==[
# Ecrit par CMakeLists.txt (BackToSchool) et lance a chaque construction par cmake -P : copie dans
# DESTINATION chaque fichier de BTS_SOURCES (des fichiers, ou des dossiers copies avec leur contenu) qui y
# manque ou dont la date ou la taille y differe, puis dit combien de fichiers il a copies.
cmake_minimum_required(VERSION 3.16...4.0)
set(copies 0)
foreach(source IN LISTS BTS_SOURCES)
    get_filename_component(nom "${source}" NAME)
    if(IS_DIRECTORY "${source}")
        # file(GLOB) lit le chemin comme un motif : ses crochets sont echappes
        string(REPLACE "[" "[[]" motif "${source}")
        file(GLOB_RECURSE fichiers RELATIVE "${source}" "${motif}/*")
        set(origine "${source}")
        set(cible "${DESTINATION}/${nom}")
    else()
        set(fichiers "${nom}")
        get_filename_component(origine "${source}" DIRECTORY)
        set(cible "${DESTINATION}")
    endif()
    foreach(fichier IN LISTS fichiers)
        set(de "${origine}/${fichier}")
        set(vers "${cible}/${fichier}")
        set(differe TRUE)
        if(EXISTS "${vers}" AND NOT IS_DIRECTORY "${vers}")
            file(TIMESTAMP "${de}" date_de "%Y-%m-%dT%H:%M:%S" UTC)
            file(TIMESTAMP "${vers}" date_vers "%Y-%m-%dT%H:%M:%S" UTC)
            file(SIZE "${de}" taille_de)
            file(SIZE "${vers}" taille_vers)
            if(date_de STREQUAL date_vers AND taille_de EQUAL taille_vers)
                set(differe FALSE)
            endif()
        endif()
        if(differe)
            # supprime d'abord : file(COPY) saute un fichier qui a deja la meme date
            file(REMOVE "${vers}")
            get_filename_component(dossier "${vers}" DIRECTORY)
            file(COPY "${de}" DESTINATION "${dossier}")
            math(EXPR copies "${copies} + 1")
        endif()
    endforeach()
endforeach()
if(copies GREATER 0)
    message(STATUS "${BTS_NOM_COPIE} : ${copies} fichier(s) copie(s) dans ${DESTINATION}")
endif()
]==])

# bts_cible_copie(<cible> <texte du message> <sources>...) : la cible, toujours lancee, qui copie les sources
# a cote des executables par le script ci-dessus (ecrit dans CMakeFiles/<cible>.cmake).
function(bts_cible_copie cible texte)
    set(script "${PROJECT_BINARY_DIR}/CMakeFiles/${cible}.cmake")
    file(WRITE "${script}"
        "set(BTS_NOM_COPIE [==[${texte}]==])\nset(BTS_SOURCES [==[${ARGN}]==])\n${BTS_SCRIPT_COPIE}")
    add_custom_target(${cible} ALL
        COMMAND "${CMAKE_COMMAND}" "-DDESTINATION=${bts_dossier_executables}" -P "${script}"
        VERBATIM)
endfunction()

if(BTS_COPIER_DLL AND BTS_DLL)
    bts_cible_copie(bts_dll "Copie des DLL d'Allegro" ${BTS_DLL})
endif()

# Reglages communs a tous les executables : leur dossier, src/ dans les chemins d'inclusion, Allegro,
# avertissements de GCC et de Clang (-Werror avec BTS_STRICT), copie des DLL d'Allegro (bts_dll) avant leur
# lien. -pedantic plutot que -Wpedantic (meme effet) : GCC ne connait -Wpedantic que depuis la version 4.8,
# et refuse une option -W inconnue (les binaires officiels d'Allegro 5.0.10 visent MinGW 4.7).
function(bts_preparer_executable cible)
    set_target_properties(${cible} PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${PROJECT_BINARY_DIR}")
    target_include_directories(${cible} PRIVATE "${PROJECT_SOURCE_DIR}/src")
    target_link_libraries(${cible} PRIVATE bts_allegro)
    if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_options(${cible} PRIVATE
            -Wall -Wextra -pedantic -Wshadow -Wstrict-prototypes -Wmissing-prototypes)
        if(BTS_STRICT)
            target_compile_options(${cible} PRIVATE -Werror)
        endif()
    endif()
    if(TARGET bts_dll)
        add_dependencies(${cible} bts_dll)
    endif()
endfunction()

# Le jeu : tous les fichiers de src/. Programme console (pas de WIN32) : la console montre ses messages
# d'erreur, par exemple quand les donnees manquent.
# file(GLOB) lit le chemin comme un motif : ses crochets sont echappes (un dossier "Projet [ING1]" y serait
# sinon une classe de caracteres, et aucun fichier ne serait trouve).
string(REPLACE "[" "[[]" bts_motif_sources "${PROJECT_SOURCE_DIR}")
file(GLOB BTS_SOURCES CONFIGURE_DEPENDS "${bts_motif_sources}/src/*.c")
add_executable(backtoschool ${BTS_SOURCES})
bts_preparer_executable(backtoschool)
# Les donnees du jeu : la cible bts_donnees, dont le jeu depend (sans etre relie de nouveau), les recopie a
# chaque construction du jeu, meme si rien n'est a recompiler.
bts_cible_copie(bts_donnees "Copie des donnees du jeu" "${PROJECT_SOURCE_DIR}/donnees")
add_dependencies(backtoschool bts_donnees)

# Les tests (BTS_TESTS=ON) : un executable par module de tests/modules.txt (sauf main, qui se verifie en
# construisant le jeu), fait de tests/test_<module>.c et des fichiers de src/ que la ligne nomme.
# tests/mini_test.h exige RACINE_PROJET (ou les tests lisent sources et donnees) et DOSSIER_SORTIES_TESTS
# (ou ils ecrivent : un dossier de la construction, rien n'est ecrit ailleurs).
# Ces deux chemins doivent etre en ASCII : les tests les ouvrent par fopen, qui sous Windows ne comprend
# pas un chemin UTF-8 (un accent dans le chemin, par exemple un prenom dans C:/Users/..., rendrait leurs
# fichiers introuvables). Le jeu, lui, n'a pas ce probleme (src/main.c n'ouvre que des chemins relatifs).
# La forme courte vient de bts_chemin_ascii, definie avant la recherche d'Allegro.

if(BTS_TESTS)
    enable_testing()
    set(BTS_SORTIES_TESTS "${PROJECT_BINARY_DIR}/sorties-tests")
    file(MAKE_DIRECTORY "${BTS_SORTIES_TESTS}")
    bts_chemin_ascii(bts_racine_tests "${PROJECT_SOURCE_DIR}")
    bts_chemin_ascii(bts_sorties_ascii "${BTS_SORTIES_TESTS}")
    if(bts_racine_tests STREQUAL "" OR bts_sorties_ascii STREQUAL "")
        message(FATAL_ERROR
            "Les tests (BTS_TESTS=ON) ne peuvent pas marcher dans ce dossier : son chemin a un accent "
            "(ou une autre lettre hors ASCII), et Windows ne lui donne pas de nom court en ASCII.\n"
            "  sources      : ${PROJECT_SOURCE_DIR}\n"
            "  construction : ${PROJECT_BINARY_DIR}\n"
            "Les tests ouvrent leurs fichiers par fopen, qui sous Windows ne comprend pas un tel chemin. "
            "Deplacez le projet dans un dossier sans accent (par exemple C:/projets/BackToSchool), "
            "ou laissez BTS_TESTS a OFF : le jeu, lui, marche dans ce dossier.")
    endif()
    # Seul ce qui a change est affiche : sources et dossier de construction peuvent differer sur ce point.
    if(NOT bts_racine_tests STREQUAL PROJECT_SOURCE_DIR OR NOT bts_sorties_ascii STREQUAL BTS_SORTIES_TESTS)
        message(STATUS "Tests : chemin avec un accent, les tests recoivent sa forme courte :")
        if(NOT bts_racine_tests STREQUAL PROJECT_SOURCE_DIR)
            message(STATUS "  sources (RACINE_PROJET) : ${bts_racine_tests}")
        endif()
        if(NOT bts_sorties_ascii STREQUAL BTS_SORTIES_TESTS)
            message(STATUS "  sorties (DOSSIER_SORTIES_TESTS) : ${bts_sorties_ascii}")
        endif()
    endif()
    # Une definition qui contient le caractere # ne passe pas sur la ligne de commande du compilateur (CMake
    # la retirerait, et mini_test.h s'arreterait sur son #error) : dans un dossier "Projet #2", il est ecrit
    # \x23 dans une chaine a part, que le compilateur recolle a ses voisines ("a""\x23""b" vaut "a#b").
    string(REPLACE "#" "\"\"\\x23\"\"" bts_racine_c "${bts_racine_tests}")
    string(REPLACE "#" "\"\"\\x23\"\"" bts_sorties_c "${bts_sorties_ascii}")
    set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${PROJECT_SOURCE_DIR}/tests/modules.txt")
    file(STRINGS "${PROJECT_SOURCE_DIR}/tests/modules.txt" lignes REGEX "^[a-z_0-9]+:")
    set(bancs "")
    foreach(ligne IN LISTS lignes)
        string(REGEX MATCH "^([a-z_0-9]+):(.*)$" ignore "${ligne}")
        set(module "${CMAKE_MATCH_1}")
        string(STRIP "${CMAKE_MATCH_2}" noms)
        if(module STREQUAL "main")
            continue()
        endif()
        if(NOT EXISTS "${PROJECT_SOURCE_DIR}/tests/test_${module}.c")
            message(FATAL_ERROR "tests/modules.txt nomme le module ${module}, mais tests/test_${module}.c manque")
        endif()
        string(REGEX REPLACE "[ \t]+" ";" noms "${noms}")
        set(sources "${PROJECT_SOURCE_DIR}/tests/test_${module}.c")
        foreach(nom IN LISTS noms)
            list(APPEND sources "${PROJECT_SOURCE_DIR}/src/${nom}.c")
        endforeach()
        add_executable(test_${module} ${sources})
        bts_preparer_executable(test_${module})
        target_include_directories(test_${module} PRIVATE "${PROJECT_SOURCE_DIR}/tests")
        target_compile_definitions(test_${module} PRIVATE
            "RACINE_PROJET=\"${bts_racine_c}\"" "DOSSIER_SORTIES_TESTS=\"${bts_sorties_c}\"")
        add_test(NAME ${module} COMMAND test_${module} WORKING_DIRECTORY "${BTS_SORTIES_TESTS}")
        set_tests_properties(${module} PROPERTIES TIMEOUT 600)
        list(APPEND bancs ${module})
    endforeach()
    list(LENGTH bancs n)
    message(STATUS "Tests : ${n} bancs (tests/modules.txt) ; les lancer par ctest dans ${PROJECT_BINARY_DIR}")
endif()
