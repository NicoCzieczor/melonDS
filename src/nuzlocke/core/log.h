// PokéHub Emu – Teil des melonDS-Forks, GPL-3.0
//
// Einfaches, threadsicheres Log. Schreiben darf jeder Thread (auch der Emu-Thread),
// gelesen wird in der Oberfläche. Kein Qt, kein melonDS → auch auf Android nutzbar.

#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace nuzlocke {

struct LogLine
{
    uint64_t index;      // fortlaufende Nummer ab 0
    int64_t unixMs;      // Zeitpunkt (Millisekunden seit 1970), formatiert wird in der Oberfläche
    std::string text;    // UTF-8
};

class Log
{
public:
    // Zusätzlich in eine Datei schreiben (wird beim Öffnen geleert). Leerer Pfad = keine Datei.
    static void setFile(const std::string& path);

    static void write(const std::string& text);

    // Alle noch vorhandenen Zeilen mit index >= from (die ältesten fallen nach 2000 Zeilen raus).
    // Aufrufer merkt sich danach letzte index + 1 und fragt beim nächsten Mal ab dort.
    static std::vector<LogLine> since(uint64_t from);
};

} // namespace nuzlocke
