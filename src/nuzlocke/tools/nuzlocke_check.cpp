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

#include "nuzlocke/core/catch_calc.h"
#include "nuzlocke/core/game_data.h"
#include "nuzlocke/core/type_calc.h"
#include "nuzlocke/third_party/nlohmann/json.hpp"

using namespace nuzlocke;

// Fälle aus einer JSON-Datei: [{ species, level, hp, falseSwipe, status: "none|sleep|other", firstTurn, dark,
// diving, caught, turn }] → je Fall die Chancen aller Bälle in Spiel-Reihenfolge
static int checkCatch(const GameData& data, const char* casesFile)
{
    std::ifstream in(casesFile, std::ios::binary);
    if (!in)
    {
        std::cerr << "Fälle nicht lesbar: " << casesFile << "\n";
        return 2;
    }
    const nlohmann::json cases = nlohmann::json::parse(in);
    nlohmann::json out = nlohmann::json::array();
    for (const auto& c : cases)
    {
        CatchInput i;
        i.species = c.at("species");
        i.level = c.at("level");
        i.hpPercent = c.at("hp");
        i.falseSwipe = c.value("falseSwipe", false);
        const std::string st = c.value("status", "none");
        i.status = st == "sleep" ? CatchStatus::SleepFreeze : st == "other" ? CatchStatus::Other : CatchStatus::None;
        i.firstTurn = c.value("firstTurn", false);
        i.darkOrCave = c.value("dark", false);
        i.diving = c.value("diving", false);
        i.caughtBefore = c.value("caught", false);
        i.turn = c.value("turn", 1);
        nlohmann::json row = nlohmann::json::object();
        for (const BallChance& b : catchChances(data, i))
            row[b.key] = b.probability;
        out.push_back(row);
    }
    std::cout << out.dump() << "\n";
    return 0;
}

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
    if (what == "catch" && argc >= 4)
        return checkCatch(*data, argv[3]);

    std::cerr << "Unbekannte Prüfung: " << what << "\n";
    return 2;
}
