// PokéHub Emu – Teil des melonDS-Forks, GPL-3.0
//
// Zugriff auf die Spieldaten in der Desktop-App:
//  - Originaldaten je Spiel, in die .exe eingebaut (qrc:/pokehub/data/<datei>, z. B. pt-original.json,
//    b2w2-original.json), beim ersten Zugriff einmal geladen und dann bis zum Programmende im Speicher
//  - Daten aus der im Emulator geladenen ROM (Platin, S2/W2, auch randomisiert), bei Bedarf gelesen und
//    zwischengespeichert

#pragma once

#include <string>

class EmuInstance;
namespace nuzlocke { class GameData; }

namespace pokehub {

// Originaldaten aus der Datei file (GameModule::dataFile, GameId::dataFile). variant: Edition, wenn die Datei für zwei
// gilt (S2/W2: GameId::key „black2“/„white2“ – dann nur deren wilde Pokémon). nullptr, falls das Laden fehlgeschlagen
// ist (Grund steht im Log; versucht wird es nur einmal). Threadsicher – der Run-Worker holt sich darüber die Daten
// seines Spiels.
const nuzlocke::GameData* originalData(const std::string& file, const std::string& variant = std::string());
// Platin-Originaldaten (Standard der Seiten, solange es keine anderen gibt)
const nuzlocke::GameData* originalData();

// Daten aus der ROM des Emulators (Platin, Schwarz 2 / Weiß 2). original: Originaldaten des geladenen Spiels
// (originalData(GameId::dataFile, GameId::key)). nullptr, wenn die ROM nicht dazu passt oder nicht lesbar ist.
// summary: kurze Beschreibung, was anders ist als im Original („490 Pokémon mit anderen Fundorten …“), leer = nichts.
// Der zurückgegebene Zeiger bleibt gültig, bis romData mit einer anderen ROM aufgerufen wird (auch wenn die ROM
// inzwischen entladen ist – die Daten sind eine Kopie).
// Nur im UI-Thread benutzen (die ROM ändert sich nur beim Laden eines Spiels, und das passiert auch dort).
const nuzlocke::GameData* romData(EmuInstance* inst, const nuzlocke::GameData* original, std::string* summary = nullptr);

} // namespace pokehub
