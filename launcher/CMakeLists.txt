# Lanceur PlusOS : PlusOS.g3a (fxSDK) ou exécutable PC plusos (SDL2).
#
# Calculatrice : tools/build_g3a.sh (configure ce dossier avec FXCG50.cmake).
# PC : CMakeLists.txt à la racine du dépôt (cible plusos).
cmake_minimum_required(VERSION 3.16)
# project() charge la chaîne fxSDK (FXSDK_PLATFORM) : il doit venir avant le test.
project(PlusOSLauncher VERSION 0.1.0 LANGUAGES C)

set(LAUNCHER_DIR ${CMAKE_CURRENT_LIST_DIR})
set(DEMO_DIR ${LAUNCHER_DIR}/../apps/sdkdemo/src)
set(GAMES_DIR ${LAUNCHER_DIR}/../games)

# Tout sauf main.c : partagé avec les tests (tests/c).
set(LAUNCHER_CORE_SOURCES
  ${LAUNCHER_DIR}/src/catalog.c
  ${LAUNCHER_DIR}/src/config.c
  ${LAUNCHER_DIR}/src/courses.c
  ${LAUNCHER_DIR}/src/courses_data.c
  ${LAUNCHER_DIR}/src/extras.c
  ${LAUNCHER_DIR}/src/gameshell.c
  ${LAUNCHER_DIR}/src/home.c
  ${LAUNCHER_DIR}/src/nav.c
  ${LAUNCHER_DIR}/src/pmd.c
  ${LAUNCHER_DIR}/src/screens.c
  ${LAUNCHER_DIR}/src/themes.c
  ${LAUNCHER_DIR}/src/tools.c
  ${DEMO_DIR}/scene.c
  ${GAMES_DIR}/snake/snake.c
  ${GAMES_DIR}/g2048/g2048.c
  ${GAMES_DIR}/blocs/blocs.c
  ${GAMES_DIR}/mines/mines.c
  ${GAMES_DIR}/morpion/morpion.c
  ${GAMES_DIR}/aligne4/aligne4.c
  ${GAMES_DIR}/bricks/bricks.c
  ${GAMES_DIR}/pong/pong.c
  ${GAMES_DIR}/envol/envol.c
  ${GAMES_DIR}/sudoku/sudoku.c
  ${GAMES_DIR}/memoire/memoire.c
  ${GAMES_DIR}/dedale/dedale.c
  ${GAMES_DIR}/cubes/cubes.c
  ${GAMES_DIR}/orbite/orbite.c
  ${GAMES_DIR}/caisses/caisses.c
  ${GAMES_DIR}/solitaire/solitaire.c
  ${GAMES_DIR}/sauts/sauts.c
  # tools/new_game.py : nouveaux jeux ci-dessus
)
get_directory_property(LAUNCHER_HAS_PARENT PARENT_DIRECTORY)
if(LAUNCHER_HAS_PARENT)
  set(LAUNCHER_CORE_SOURCES ${LAUNCHER_CORE_SOURCES} PARENT_SCOPE)
  set(LAUNCHER_INCLUDE_DIRS ${LAUNCHER_DIR}/src ${DEMO_DIR} ${GAMES_DIR} PARENT_SCOPE)
endif()

if(DEFINED FXSDK_PLATFORM)
  set(PLATFORM "cw" CACHE STRING "Cible : cw (Graph Math+) ou cg (Graph 90+E)")
  set_property(CACHE PLATFORM PROPERTY STRINGS cw cg)
  if(NOT PLATFORM MATCHES "^(cw|cg)$")
    message(FATAL_ERROR "PLATFORM doit valoir cw ou cg (reçu : ${PLATFORM})")
  endif()
  if(NOT FXSDK_PLATFORM_LONG STREQUAL fxCG50)
    message(FATAL_ERROR "Utiliser la chaîne FXCG50.cmake (Graph 90+E et Graph Math+)")
  endif()

  include(GenerateG3A)
  find_package(Gint 2.11 REQUIRED)
  add_subdirectory(../sdk sdk)

  add_executable(plusos ${LAUNCHER_CORE_SOURCES} src/main.c)
  target_include_directories(plusos PRIVATE src ${DEMO_DIR} ${GAMES_DIR})
  target_compile_definitions(plusos PRIVATE PLUSOS_CALC=1)
  target_link_libraries(plusos PRIVATE plussdk Gint::Gint)
  target_compile_options(plusos PRIVATE -Wall -Wextra -Werror -Os -std=gnu11)
  generate_g3a(TARGET plusos OUTPUT "PlusOS_${PLATFORM}.g3a"
    NAME "PlusOS" ICONS assets/icon-uns.png assets/icon-sel.png)
elseif(PLUSSDK_HAS_SDL)
  add_executable(plusos ${LAUNCHER_CORE_SOURCES} src/main.c)
  target_include_directories(plusos PRIVATE src ${DEMO_DIR} ${GAMES_DIR})
  target_link_libraries(plusos PRIVATE plussdk_sdl)
  set_target_properties(plusos PROPERTIES C_STANDARD 11 C_STANDARD_REQUIRED ON)
  plussdk_warnings(plusos)
endif()
