# PokéHub Emu – eigenes Modul (Teil des melonDS-Forks, GPL-3.0)
#
# core/     reines C++17 ohne melonDS und Qt → später 1:1 in der Android-App nutzbar und ohne Emulator testbar
# desktop/  Andockstellen an das Qt-Frontend (Menü, Dialoge, Hook nach RunFrame)

add_library(nuzlocke_core STATIC
    core/log.cpp
    core/session.cpp
)
# Includes immer mit Pfad: #include "nuzlocke/core/log.h"
target_include_directories(nuzlocke_core PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/..")
target_compile_features(nuzlocke_core PUBLIC cxx_std_17)
if (MSVC)
    target_compile_options(nuzlocke_core PRIVATE /utf-8)
endif()

if (TARGET melonDS)
    target_sources(melonDS PRIVATE
        desktop/PokeHub.h
        desktop/PokeHub.cpp
        desktop/PokeHubLogDialog.h
        desktop/PokeHubLogDialog.cpp
    )
    target_link_libraries(melonDS PRIVATE nuzlocke_core)

    # Quelltexte sind UTF-8 (Umlaute, „é“ in PokéHub). GCC/Clang nehmen das ohnehin an, MSVC (CI) braucht den Schalter.
    if (MSVC)
        target_compile_options(melonDS PRIVATE /utf-8)
    endif()

    # Eigener Programmname, damit man ihn neben dem normalen melonDS auseinanderhält
    if (WIN32)
        set_target_properties(melonDS PROPERTIES OUTPUT_NAME "PokeHubEmu")
    endif()
endif()
