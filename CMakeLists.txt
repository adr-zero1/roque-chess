cmake_minimum_required(VERSION 3.28)
project(Echecs LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
  set(CMAKE_BUILD_TYPE Release CACHE STRING "Type de compilation" FORCE)
endif()

find_package(Threads REQUIRED)
find_package(SFML 3 QUIET COMPONENTS Graphics Window Audio System)
if(NOT SFML_FOUND)
  message(STATUS "SFML 3 introuvable : téléchargement et compilation automatiques")
  include(FetchContent)
  set(BUILD_SHARED_LIBS OFF)
  set(SFML_BUILD_NETWORK OFF)
  FetchContent_Declare(SFML
    GIT_REPOSITORY https://github.com/SFML/SFML.git
    GIT_TAG 3.0.2
    GIT_SHALLOW ON
    EXCLUDE_FROM_ALL
    SYSTEM)
  FetchContent_MakeAvailable(SFML)
endif()

if(MSVC)
  add_compile_options(/W4 /utf-8)
  add_compile_definitions(_CRT_SECURE_NO_WARNINGS)
else()
  add_compile_options(-Wall -Wextra -Wpedantic)
endif()

option(VERIFICATIONS "Compiler avec les vérifications d'exécution" OFF)
if(VERIFICATIONS AND NOT MSVC)
  add_compile_options(-fsanitize=undefined -fno-sanitize-recover=all)
  add_link_options(-fsanitize=undefined)
  add_compile_definitions(_LIBCPP_HARDENING_MODE=_LIBCPP_HARDENING_MODE_DEBUG)
endif()

add_library(moteur STATIC
  src/moteur/Position.cpp
  src/moteur/Partie.cpp)

add_library(ia STATIC
  src/ia/IA.cpp
  src/ia/Rythme.cpp)
target_link_libraries(ia PUBLIC moteur Threads::Threads)

add_library(interface STATIC
  src/interface/Application.cpp
  src/interface/Arabe.cpp
  src/interface/Dessin.cpp
  src/interface/EcranJeu.cpp
  src/interface/EcranJeuDessin.cpp
  src/interface/EcranMenu.cpp
  src/interface/Fenetre.cpp
  src/interface/Langue.cpp
  src/interface/Preferences.cpp
  src/interface/Ressources.cpp)
target_link_libraries(interface PUBLIC ia SFML::Graphics SFML::Window SFML::Audio SFML::System)
target_compile_definitions(interface PRIVATE DOSSIER_ASSETS="${CMAKE_SOURCE_DIR}/assets")

if(APPLE)
  enable_language(OBJCXX)
  set_source_files_properties(src/interface/Affichage.mm PROPERTIES
    COMPILE_OPTIONS "-std=c++20;-fobjc-arc;-Wno-deprecated-declarations")
  target_sources(interface PRIVATE src/interface/Affichage.mm)
  target_link_libraries(interface PUBLIC "-framework AppKit" "-framework OpenGL")
else()
  target_sources(interface PRIVATE src/interface/AffichageAutre.cpp)
endif()

add_executable(echecs src/main.cpp)
target_link_libraries(echecs PRIVATE interface)

enable_testing()

add_executable(test_moteur tests/test_moteur.cpp)
target_link_libraries(test_moteur PRIVATE moteur)
foreach(groupe perft regles)
  add_test(NAME moteur_${groupe} COMMAND test_moteur ${groupe})
endforeach()

add_executable(test_ia tests/test_ia.cpp)
target_link_libraries(test_ia PRIVATE ia)
foreach(groupe rythme tactique finale match1 match2a match2b match3)
  add_test(NAME ia_${groupe} COMMAND test_ia ${groupe})
endforeach()

add_executable(test_interface tests/test_interface.cpp)
target_link_libraries(test_interface PRIVATE interface)
add_test(NAME interface COMMAND test_interface ${CMAKE_BINARY_DIR}/captures)

add_executable(test_langues tests/test_langues.cpp)
target_link_libraries(test_langues PRIVATE interface)
add_test(NAME langues COMMAND test_langues ${CMAKE_BINARY_DIR}/captures_langues)
