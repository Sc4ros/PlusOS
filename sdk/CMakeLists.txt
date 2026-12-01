# PlusSDK : bibliothèque commune à tous les jeux et apps de PlusOS.
#
# Build calculatrice (fxSDK, détecté par FXSDK_PLATFORM) : cible plussdk (HAL gint).
# Build PC : cibles plussdk_headless (tests) et plussdk_sdl (si SDL2 est trouvé).

set(PLUSSDK_DIR ${CMAKE_CURRENT_LIST_DIR})
set(PLUSSDK_CORE_SOURCES
  ${PLUSSDK_DIR}/src/core.c
  ${PLUSSDK_DIR}/src/fixed.c
  ${PLUSSDK_DIR}/src/font.c
  ${PLUSSDK_DIR}/src/fs.c
  ${PLUSSDK_DIR}/src/gfx.c
  ${PLUSSDK_DIR}/src/i18n.c
  ${PLUSSDK_DIR}/src/input.c
  ${PLUSSDK_DIR}/src/save.c
  ${PLUSSDK_DIR}/src/sys.c
  ${PLUSSDK_DIR}/src/ui.c
)

# Aucun warning toléré dans le SDK.
function(plussdk_warnings target)
  if(MSVC)
    target_compile_options(${target} PRIVATE /W4 /WX /utf-8)
    target_compile_definitions(${target} PRIVATE _CRT_SECURE_NO_WARNINGS)
  else()
    target_compile_options(${target} PRIVATE -Wall -Wextra -Werror)
  endif()
endfunction()

function(plussdk_library name hal_sources)
  add_library(${name} STATIC ${PLUSSDK_CORE_SOURCES} ${hal_sources})
  target_include_directories(${name} PUBLIC ${PLUSSDK_DIR}/include)
  set_target_properties(${name} PROPERTIES C_STANDARD 11 C_STANDARD_REQUIRED ON)
  plussdk_warnings(${name})
endfunction()

if(DEFINED FXSDK_PLATFORM)
  # Calculatrice : find_package(Gint) doit avoir été appelé par le projet.
  plussdk_library(plussdk ${PLUSSDK_DIR}/hal/gint/hal_gint.c)
  target_compile_definitions(plussdk PRIVATE PLUS_HAL_GINT=1)
  target_compile_options(plussdk PRIVATE -Os)
  set_target_properties(plussdk PROPERTIES C_EXTENSIONS ON)
  target_link_libraries(plussdk PUBLIC Gint::Gint)
else()
  plussdk_library(plussdk_headless "${PLUSSDK_DIR}/hal/headless/hal_headless.c;${PLUSSDK_DIR}/hal/pc_list.c")
  target_include_directories(plussdk_headless PUBLIC ${PLUSSDK_DIR}/hal/headless)

  find_package(SDL2 CONFIG QUIET)
  if(SDL2_FOUND)
    plussdk_library(plussdk_sdl "${PLUSSDK_DIR}/hal/sdl/hal_sdl.c;${PLUSSDK_DIR}/hal/pc_list.c")
    if(TARGET SDL2::SDL2)
      target_link_libraries(plussdk_sdl PUBLIC SDL2::SDL2)
    else()
      target_include_directories(plussdk_sdl PRIVATE ${SDL2_INCLUDE_DIRS})
      target_link_libraries(plussdk_sdl PUBLIC ${SDL2_LIBRARIES})
    endif()
    set(PLUSSDK_HAS_SDL ON PARENT_SCOPE)
    message(STATUS "PlusSDK : SDL2 trouvé, version PC fenêtrée activée")
  else()
    set(PLUSSDK_HAS_SDL OFF PARENT_SCOPE)
    message(STATUS "PlusSDK : SDL2 absent, seule la version sans fenêtre (tests) est compilée")
  endif()
endif()
