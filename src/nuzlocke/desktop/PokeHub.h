// PokéHub Emu – Teil des melonDS-Forks, GPL-3.0
//
// Andockstellen im melonDS-Code. Nur diese Funktionen werden aus melonDS heraus aufgerufen
// (EmuThread.cpp, Window.cpp) – alles andere bleibt in src/nuzlocke/.

#pragma once

#include <string>

#include <QString>

class EmuInstance;
class MainWindow;
class QMenuBar;
namespace nuzlocke { class Session; }

// Programmname für Fenstertitel und Meldungen
#define POKEHUB_APP_NAME "PokéHub Emu"

namespace pokehub {

// Emu-Thread, direkt nach nds->RunFrame()
void onFrame(EmuInstance* inst);

// UI-Thread, beim Aufbau der Menüleiste eines Hauptfensters
void addMenu(MainWindow* window, QMenuBar* menubar);

// Das Modul einer Emulator-Instanz (lebt bis Programmende; nullptr bei ungültiger Instanz)
nuzlocke::Session* sessionFor(EmuInstance* inst);

// Spielcode der zuletzt laufenden ROM einer Instanz (z. B. "CPUD"), "" = noch keine. Merkt sich der Emu-Thread in
// onFrame – so muss kein anderer Thread die Cart anfassen (die tauscht der Emu-Thread beim ROM-Wechsel aus).
std::string gameCodeFor(EmuInstance* inst);

// Ordner für Dateien, die ein Neubauen überstehen sollen: %APPDATA%\PokeHubEmu (Runs, Duo)
QString appDataDir();

} // namespace pokehub
