// PokéHub Emu – Teil des melonDS-Forks, GPL-3.0
//
// Prüfwerkzeug ohne Oberfläche: rechnet mit nuzlocke-core und gibt Ergebnisse als JSON aus.
// Ein Node-Skript (tools/pokehub/check-*.mjs) vergleicht sie mit der Logik des Hubs.
//
//   nuzlocke_check <daten.json> types   → Wirkung jedes Angriffstyps gegen jede Typ-Kombination

#include <cstdio>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>

#include "nuzlocke/core/game_data.h"
#include "nuzlocke/core/type_calc.h"

using namespace nuzlocke;

static int checkTypes(const GameData& data)
{
    // eff[atk][def1][def2 + 1], def2 = -1 … n-1
    const int n = realTypeCount(data);
    std::cout << "{\"types\":[";
    for (int t = 0; t < n; t++)
        std::cout << (t ? "," : "") << '"' << data.types[t].key << '"';
    std::cout << "],\"eff\":[";
    for (int atk = 0; atk < n; atk++)
    {
        std::cout << (atk ? "," : "") << "[";
        for (int d1 = 0; d1 < n; d1++)
        {
            std::cout << (d1 ? "," : "") << "[";
            for (int d2 = -1; d2 < n; d2++)
                std::cout << (d2 > -1 ? "," : "") << typeEffectiveness(data, atk, d1, d2);
            std::cout << "]";
        }
        std::cout << "]";
    }
    std::cout << "]}\n";
    return 0;
}

int main(int argc, char** argv)
{
    if (argc < 3)
    {
        std::cerr << "Aufruf: nuzlocke_check <daten.json> types\n";
        return 2;
    }
    std::ifstream in(argv[1], std::ios::binary);
    if (!in)
    {
        std::cerr << "Datei nicht lesbar: " << argv[1] << "\n";
        return 2;
    }
    std::stringstream buf;
    buf << in.rdbuf();

    std::string error;
    auto data = GameData::fromJson(buf.str(), &error);
    if (!data)
    {
        std::cerr << "Daten fehlerhaft: " << error << "\n";
        return 1;
    }

    const std::string what = argv[2];
    if (what == "types")
        return checkTypes(*data);

    std::cerr << "Unbekannte Prüfung: " << what << "\n";
    return 2;
}
