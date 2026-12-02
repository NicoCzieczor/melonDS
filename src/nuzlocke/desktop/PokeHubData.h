// PokéHub Emu – Teil des melonDS-Forks, GPL-3.0
//
// Zugriff auf die Spieldaten in der Desktop-App:
//  - Originaldaten, in die .exe eingebaut (qrc:/pokehub/data/pt-original.json), beim ersten Zugriff einmal geladen
//  - Daten aus der im Emulator geladenen ROM (Platin, auch randomisiert), bei Bedarf gelesen und zwischengespeichert

#pragma once

#include <string>

class EmuInstance;
namespace nuzlocke { class GameData; }

namespace pokehub {

// Platin-Originaldaten. nullptr, falls das Laden fehlgeschlagen ist (Grund steht im Log). Nur im UI-Thread benutzen.
const nuzlocke::GameData* originalData();

// Daten aus der ROM des Emulators. nullptr, wenn keine Platin-ROM geladen ist oder sie nicht lesbar ist.
// summary: kurze Beschreibung, was anders ist als im Original („490 Pokémon mit anderen Fundorten …“), leer = nichts.
// Der zurückgegebene Zeiger bleibt gültig, bis romData mit einer anderen ROM aufgerufen wird (auch wenn die ROM
// inzwischen entladen ist – die Daten sind eine Kopie).
// Nur im UI-Thread benutzen (die ROM ändert sich nur beim Laden eines Spiels, und das passiert auch dort).
const nuzlocke::GameData* romData(EmuInstance* inst, std::string* summary = nullptr);

} // namespace pokehub
