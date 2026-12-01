# Tests unitaires et tests de rendu du SDK (HAL sans fenêtre).
add_executable(plus_tests
  test_main.c
  test_gfx.c
  test_input.c
  test_save.c
  test_i18n.c
  test_render.c
  test_ui.c
  test_launcher.c
  test_games.c
  test_courses.c
  test_tools.c
  test_3d.c
  test_more.c
  ${LAUNCHER_CORE_SOURCES}
)
target_link_libraries(plus_tests PRIVATE plussdk_headless)
target_include_directories(plus_tests PRIVATE
  ${CMAKE_SOURCE_DIR}/sdk/src
  ${LAUNCHER_INCLUDE_DIRS})
set_target_properties(plus_tests PROPERTIES C_STANDARD 11 C_STANDARD_REQUIRED ON)
plussdk_warnings(plus_tests)

set(PLUS_TEST_DATA ${CMAKE_CURRENT_BINARY_DIR}/data)
file(MAKE_DIRECTORY ${PLUS_TEST_DATA})
file(MAKE_DIRECTORY ${PLUS_TEST_DATA}/files)
target_compile_definitions(plus_tests PRIVATE
  PLUS_TEST_DATA="${PLUS_TEST_DATA}"
  PLUS_GOLDEN_FILE="${CMAKE_CURRENT_SOURCE_DIR}/golden.txt")

add_test(NAME plus_tests COMMAND plus_tests)
