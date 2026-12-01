# PlusOS : build PC (Windows, Linux, macOS).
#
#   cmake -B build-pc
#   cmake --build build-pc
#   ctest --test-dir build-pc --output-on-failure
#
# Les .g3a pour la calculatrice se compilent avec tools/build_g3a.sh (fxSDK).
cmake_minimum_required(VERSION 3.16)
project(PlusOS VERSION 0.1.0 LANGUAGES C)

if(DEFINED FXSDK_PLATFORM)
  message(FATAL_ERROR "Ce CMakeLists est pour le PC. Pour la calculatrice : tools/build_g3a.sh")
endif()

add_subdirectory(sdk)

enable_testing()
add_subdirectory(tests/c)

if(PLUSSDK_HAS_SDL)
  add_subdirectory(apps/sdkdemo)
endif()
