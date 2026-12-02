// PokéHub Emu – Teil des melonDS-Forks, GPL-3.0
//
// Zugriff auf die Spieldaten in der Desktop-App. Die Originaldaten sind in die .exe eingebaut
// (qrc:/pokehub/data/pt-original.json) und werden beim ersten Zugriff einmal geladen.

#pragma once

namespace nuzlocke { class GameData; }

namespace pokehub {

// Platin-Originaldaten. nullptr, falls das Laden fehlgeschlagen ist (Grund steht im Log). Nur im UI-Thread benutzen.
const nuzlocke::GameData* originalData();

} // namespace pokehub
