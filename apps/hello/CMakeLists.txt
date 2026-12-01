# Hello Math+ : premier add-in PlusOS (phase 2).
# Affiche le modèle, l'OS et la RAM, puis propose un test du clavier qui
# peut écrire KEYS.TXT à la racine du stockage (après confirmation).
#
#   fxsdk build-cg -c -DPLATFORM=cw && fxsdk build-cg    # Graph Math+ / fx-CG100
#   fxsdk build-cg -c -DPLATFORM=cg && fxsdk build-cg    # Graph 90+E / fx-CG50
cmake_minimum_required(VERSION 3.15)
project(HelloMathPlus VERSION 0.1.0 LANGUAGES C)

# PLATFORM n'est pas une option de fxSDK : c'est notre variable (voir RESEARCH.md C10).
# gint détecte le modèle à l'exécution, donc le binaire est le même ; seule la
# cible annoncée et le nom du fichier changent.
set(PLATFORM "cw" CACHE STRING "Cible : cw (Graph Math+ / fx-CG100) ou cg (Graph 90+E / fx-CG50)")
if(NOT PLATFORM STREQUAL "cw" AND NOT PLATFORM STREQUAL "cg")
  message(FATAL_ERROR "PLATFORM='${PLATFORM}' invalide : utiliser cw ou cg.")
endif()

include(GenerateG3A)
find_package(Gint 2.11 REQUIRED)

add_executable(hello
  src/main.c
  src/keytest.c
  src/keynames.c
  src/sysinfo.c
)
target_compile_options(hello PRIVATE -Wall -Wextra -Werror -Os -std=gnu11)
target_compile_definitions(hello PRIVATE
  PLUSOS_PLATFORM_${PLATFORM}=1
  PLUSOS_VERSION="${PROJECT_VERSION}")
target_link_libraries(hello Gint::Gint)

if(NOT "${FXSDK_PLATFORM_LONG}" STREQUAL fxCG50)
  message(FATAL_ERROR "Hello Math+ se compile seulement avec fxsdk build-cg.")
endif()

generate_g3a(TARGET hello OUTPUT "HelloMP_${PLATFORM}.g3a"
  NAME "Hello Math+" ICONS assets/icon-uns.png assets/icon-sel.png)
