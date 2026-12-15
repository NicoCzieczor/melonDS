# PokéHub Emu – Desktop-Teil, eingebunden mit include() am Ende von src/frontend/qt_sdl/CMakeLists.txt.
#
# Warum include() und nicht add_subdirectory(): Qt-Ziele aus find_package (z. B. Qt6::Quick) gelten nur in dem
# Ordner, in dem gesucht wurde. Das Programm melonDS ist in qt_sdl definiert, sein Qt-Codegenerator (moc/rcc)
# läuft dort – also müssen die Qt-Pakete auch dort gesucht werden. include() läuft im Ordner des Aufrufers.

set(POKEHUB_DESKTOP_DIR "${CMAKE_CURRENT_LIST_DIR}")

# Die PokéHub-Seiten sind QML (Qt Quick, Material-Stil) → braucht Qt 6 mit Qt Declarative
# Duo (7e): Realtime-Verbindung zu Supabase über Qt WebSockets (MSYS2: mingw-w64-ucrt-x86_64-qt6-websockets)
find_package(Qt6 REQUIRED COMPONENTS Qml Quick Network WebSockets)

target_sources(melonDS PRIVATE
    "${POKEHUB_DESKTOP_DIR}/PokeHub.h"
    "${POKEHUB_DESKTOP_DIR}/PokeHub.cpp"
    "${POKEHUB_DESKTOP_DIR}/PokeHubLiveDialog.h"
    "${POKEHUB_DESKTOP_DIR}/PokeHubLiveDialog.cpp"
    "${POKEHUB_DESKTOP_DIR}/PokeHubLogDialog.h"
    "${POKEHUB_DESKTOP_DIR}/PokeHubLogDialog.cpp"
    "${POKEHUB_DESKTOP_DIR}/PokeHubPanel.h"
    "${POKEHUB_DESKTOP_DIR}/PokeHubPanel.cpp"
    "${POKEHUB_DESKTOP_DIR}/PokeHubData.h"
    "${POKEHUB_DESKTOP_DIR}/PokeHubData.cpp"
    "${POKEHUB_DESKTOP_DIR}/PokeHubDuo.h"
    "${POKEHUB_DESKTOP_DIR}/PokeHubDuo.cpp"
    "${POKEHUB_DESKTOP_DIR}/PokeHubHost.h"
    "${POKEHUB_DESKTOP_DIR}/PokeHubBridge.h"
    "${POKEHUB_DESKTOP_DIR}/PokeHubBridge.cpp"
    "${POKEHUB_DESKTOP_DIR}/PokeHubJson.h"
    "${POKEHUB_DESKTOP_DIR}/PokeHubJson.cpp"
    "${POKEHUB_DESKTOP_DIR}/PokeHubNet.h"
    "${POKEHUB_DESKTOP_DIR}/PokeHubNet.cpp"
    "${POKEHUB_DESKTOP_DIR}/pokehub_ui.qrc"  # QML-Seiten und Symbole (gemeinsam für DS und 3DS)
    "${POKEHUB_DESKTOP_DIR}/pokehub.qrc"     # DS-Spieldaten (Platin, S2/W2)
)
target_link_libraries(melonDS PRIVATE nuzlocke_core Qt6::Qml Qt6::Quick Qt6::Network Qt6::WebSockets)

# Quelltexte sind UTF-8 (Umlaute, „é“ in PokéHub). GCC/Clang nehmen das ohnehin an, MSVC (CI) braucht den Schalter.
if (MSVC)
    target_compile_options(melonDS PRIVATE /utf-8)
endif()

# Eigener Programmname, damit man ihn neben dem normalen melonDS auseinanderhält
if (WIN32)
    set_target_properties(melonDS PROPERTIES OUTPUT_NAME "PokeHubEmu")
    # Programm-Symbol: res/melon.rc.in zeigt auf icons/app/pokehub-emu.ico (ein zweites .rc wird von MinGW ignoriert,
    # Windows nimmt dann weiter die Melone), Fenster-Symbol setzt PokeHub.cpp
endif()
