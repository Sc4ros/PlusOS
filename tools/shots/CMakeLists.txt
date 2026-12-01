# plus_shots : captures d'écran de PlusOS sans fenêtre (README, site).
add_executable(plus_shots shots_main.c ${LAUNCHER_CORE_SOURCES})
target_link_libraries(plus_shots PRIVATE plussdk_headless)
target_include_directories(plus_shots PRIVATE ${LAUNCHER_INCLUDE_DIRS})
set_target_properties(plus_shots PROPERTIES C_STANDARD 11 C_STANDARD_REQUIRED ON)
plussdk_warnings(plus_shots)
