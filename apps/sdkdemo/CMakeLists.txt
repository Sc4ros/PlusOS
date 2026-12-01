# Démo PlusSDK : .g3a (fxSDK) ou exécutable PC (SDL2), selon la chaîne utilisée.
#
# Calculatrice : tools/build_g3a.sh (configure ce dossier avec FXCG50.cmake).
# PC : CMakeLists.txt à la racine du dépôt (cible plus_sdkdemo).
cmake_minimum_required(VERSION 3.16)
# project() charge la chaîne fxSDK (FXSDK_PLATFORM) : il doit venir avant le test.
project(PlusSDKDemo VERSION 0.1.0 LANGUAGES C)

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
  add_subdirectory(../../sdk sdk)

  add_executable(sdkdemo src/main.c src/scene.c)
  target_link_libraries(sdkdemo PRIVATE plussdk Gint::Gint)
  target_compile_options(sdkdemo PRIVATE -Wall -Wextra -Werror -Os -std=gnu11)
  generate_g3a(TARGET sdkdemo OUTPUT "SDKDemo_${PLATFORM}.g3a"
    NAME "PlusSDK Demo" ICONS assets/icon-uns.png assets/icon-sel.png)
else()
  add_executable(plus_sdkdemo src/main.c src/scene.c)
  target_link_libraries(plus_sdkdemo PRIVATE plussdk_sdl)
  set_target_properties(plus_sdkdemo PROPERTIES C_STANDARD 11 C_STANDARD_REQUIRED ON)
  plussdk_warnings(plus_sdkdemo)
endif()
