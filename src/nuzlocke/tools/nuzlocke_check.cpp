// PokéHub Emu – Teil des melonDS-Forks, GPL-3.0
//
// Prüfwerkzeug ohne Oberfläche: rechnet mit nuzlocke-core und gibt Ergebnisse als JSON aus.
// Ein Node-Skript (tools/pokehub/check-*.mjs) vergleicht sie mit der Logik des Hubs.
//
//   nuzlocke_check <daten.json> types   → Wirkung jedes Angriffstyps gegen jede Typ-Kombination
//   nuzlocke_check <daten.json> sav <datei.sav | ram.bin offset>   → Trainer, Team, Boxen, Pension als JSON
//   nuzlocke_check <daten.json> ram <ram.bin>            → Kopien des Spielstands im RAM-Dump, Live-Kopie, Team
//   nuzlocke_check <b2w2.json> scan5 <ram.bin>           → Forschung S2/W2: Spielstand, GameData, Spielzeit, Zone,
//                                                          Kampf (BattleSetup, BattleMons), Team-Strukturen
//   nuzlocke_check <oras.json> scan6 <dump.ram3ds> [hex 0xADR [LÄNGE]]  → Forschung ORAS: alle PK6, Folgen, Zeiger
//   nuzlocke_check <oras.json> live6-test <azahar/fixtures> [<main>]   → ORAS live an Nicos Dumps (tools/live6_test.cpp)
//   nuzlocke_check <oras.json> kampf6-test <azahar/fixtures>           → ORAS Kampfart, Ort, Ergebnis (ebenda)
//   nuzlocke_check <daten.json> locator-test <ram.bin>   → Szenarien für die Auswahl der Live-Kopie (ok/FEHLER)
//   nuzlocke_check <daten.json> fights-test [<test.sav> [fixtures]]  → Story-Kämpfe: Daten, Marker, Fortschritt, Level-Cap
//   nuzlocke_check <daten.json> view <name> [<args-json>]   → eine Seiten-Ansicht aus core/hub_views (views::call)
//   nuzlocke_check <daten.json> soullink <fälle.json>   → Soul-Link-Paare je Fall (Vergleich: check-soullink.mjs)
//   nuzlocke_check <daten.json> duo-test [<test.sav>]   → Duo: Seite bauen, prüfen, zusammenführen, Paare mit Nicos Regeln
//   nuzlocke_check <daten.json> duoclient-test           → Duo-Client gegen nachgebauten Supabase-Server (tools/duo_client_test.cpp)
//   nuzlocke_check <daten.json> duo-pipe <store|-> [<.sav>]  → Duo-Client über stdin/stdout (Netz: tools/pokehub/duo-partner.mjs)
//   nuzlocke_check <daten.json> duo-preview <.sav> <aus.json> [box3 dead2 shiny5 mydead1 …] → Duo-Vorschau für Fotos
//   nuzlocke_check <b2w2.json> live5-test <fixtures> [<W2-Run-main.sav>]  → S2/W2 live an Nicos Dumps (tools/live5_test.cpp)
//   nuzlocke_check <b2w2.json> kampf5-test <fixtures>                    → S2/W2 Kampfausgang + Begegnungsarten (w2-fang-* …)

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <functional>
#include <iostream>
#include <sstream>
#include <string>
#include <thread>

#include "nuzlocke/core/battle.h"
#include "nuzlocke/core/catch_calc.h"
#include "nuzlocke/core/damage_calc.h"
#include "nuzlocke/core/duo_client.h"
#include "nuzlocke/core/duo_state.h"
#include "nuzlocke/core/encounters.h"
#include "nuzlocke/core/game_b2w2.h"
#include "nuzlocke/core/game_data.h"
#include "nuzlocke/core/game_module.h"
#include "nuzlocke/core/game_platinum.h"
#include "nuzlocke/core/games.h"
#include "nuzlocke/core/pokedex.h"
#include "nuzlocke/core/ram3ds.h"
#include "nuzlocke/core/game_oras.h"
#include "nuzlocke/core/save_oras.h"
#include "nuzlocke/core/hub_views.h"
#include "nuzlocke/core/save_b2w2.h"
#include "nuzlocke/core/locator.h"
#include "nuzlocke/core/log.h"
#include "nuzlocke/core/pk4.h"
#include "nuzlocke/core/recorder.h"
#include "nuzlocke/core/rom_data.h"
#include "nuzlocke/core/run_state.h"
#include "nuzlocke/core/save_block.h"
#include "nuzlocke/core/session.h"
#include "nuzlocke/core/soul_link.h"
#include "nuzlocke/core/tracker.h"

#include <set>

#include <filesystem>
#include "nuzlocke/core/type_calc.h"

#include <cstdlib>
#include <iterator>
#include "nuzlocke/third_party/nlohmann/json.hpp"

using namespace nuzlocke;

// Spielmodule der Tests (Fixtures ohne „w2-“ sind Platin)
static const GameModule& PT = platinumModule();
static const GameModule& B2W2 = b2w2Module();

int checkDuoClient();   // tools/duo_client_test.cpp
int checkLive5(const GameData& data, const char* dir, const char* savFile);   // tools/live5_test.cpp
int checkKampf5(const GameData& data, const char* dir);                          // tools/live5_test.cpp
int duoPipe(const GameData& data, const char* store, const char* savFile);   // tools/duo_pipe.cpp
int scanRam6(const GameData& data, const char* file, int argc, char** argv);   // tools/scan6.cpp
int checkLive6(const GameData& data, const char* dir, const char* mainFile);    // tools/live6_test.cpp
int checkKampf6(const GameData& data, const char* dir);                          // tools/live6_test.cpp
int duoPreview(const GameData& data, const char* savFile, const char* outFile, int argc, char** argv);   // ebenda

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
        i.darkGrass = c.value("darkGrass", false);
        i.dexCaught = c.value("dexCaught", 0);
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

// Fälle: [{ atk: Seite, def: Seite, move, power, burn, screens, weather: "none|sun|rain", pinch, hp }]
// Seite: { species, form, level, nature, iv: [6], ev: [6], stages: { atk, spa, def, spd, spe }, ability, item, par }
static int checkDamage(const GameData& data, const char* casesFile)
{
    std::ifstream in(casesFile, std::ios::binary);
    if (!in)
    {
        std::cerr << "Fälle nicht lesbar: " << casesFile << "\n";
        return 2;
    }
    const nlohmann::json cases = nlohmann::json::parse(in);
    auto side = [](const nlohmann::json& j) {
        DamageSide s;
        s.species = j.at("species");
        s.form = j.value("form", -1);
        s.level = j.at("level");
        s.nature = j.value("nature", 0);
        for (int i = 0; i < 6; i++)
        {
            s.iv[i] = j.at("iv")[i];
            s.ev[i] = j.at("ev")[i];
        }
        const auto& st = j.at("stages");
        s.stageAtk = st.value("atk", 0);
        s.stageSpA = st.value("spa", 0);
        s.stageDef = st.value("def", 0);
        s.stageSpD = st.value("spd", 0);
        s.stageSpe = st.value("spe", 0);
        s.ability = j.value("ability", "");
        s.item = j.value("item", "");
        s.paralyzed = j.value("par", false);
        return s;
    };
    nlohmann::json out = nlohmann::json::array();
    for (const auto& c : cases)
    {
        DamageInput i;
        i.atk = side(c.at("atk"));
        i.def = side(c.at("def"));
        i.move = c.at("move");
        i.powerOverride = c.value("power", 0);
        i.burn = c.value("burn", false);
        i.screens = c.value("screens", false);
        const std::string w = c.value("weather", "none");
        i.weather = w == "sun" ? Weather::Sun : w == "rain" ? Weather::Rain : Weather::None;
        i.pinch = c.value("pinch", false);
        i.defHpPercent = c.value("hp", 100);
        const DamageResult r = calculateDamage(data, i);
        auto ko = [](const KoInfo& k) { return nlohmann::json{{"hits", k.hits}, {"chance", k.chance}, {"sure", k.sureHits}}; };
        out.push_back({
            {"ok", r.ok}, {"message", r.message}, {"rolls", r.rolls}, {"crits", r.crits}, {"later", r.later},
            {"laterCrits", r.laterCrits}, {"hp", r.hp}, {"hpCur", r.hpCur}, {"ko", ko(r.ko)}, {"koCrit", ko(r.koCrit)},
            {"speedAtk", r.speedAtk}, {"speedDef", r.speedDef},
        });
    }
    std::cout << out.dump() << "\n";
    return 0;
}

// ROM lesen und mit den Originaldaten vergleichen (Original-ROM → überall 0 Abweichungen)
static int checkRom(const GameData& data, const char* romFile)
{
    std::ifstream in(romFile, std::ios::binary);
    if (!in)
    {
        std::cerr << "ROM nicht lesbar: " << romFile << "\n";
        return 2;
    }
    const std::vector<uint8_t> rom((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
    RomDataReport rep;
    std::string error;
    auto d = gameDataFromRom(data, rom.data(), rom.size(), &rep, &error);
    if (!d)
    {
        std::cerr << "Fehler: " << error << "\n";
        return 1;
    }
    // Felder, die der Bericht nicht zählt, zusätzlich einzeln prüfen
    int ev = 0, held = 0, hatch = 0, friend_ = 0, forms = 0, firstWild = 0;
    for (int id = 1; id <= data.speciesCount(); id++)
    {
        const auto& a = data.species[id];
        const auto& b = d->species[id];
        ev += a.evYield != b.evYield;
        held += a.heldItems != b.heldItems;
        hatch += a.hatchCycles != b.hatchCycles;
        friend_ += a.friendship != b.friendship;
        for (size_t f = 0; f < a.forms.size(); f++)
            forms += a.forms[f].stats != b.forms[f].stats || a.forms[f].types != b.forms[f].types
                     || a.forms[f].abilities != b.forms[f].abilities || a.forms[f].learnset.level != b.forms[f].learnset.level;
        if (std::getenv("POKEHUB_DIFF") && (a.stats != b.stats || a.types != b.types || a.abilities != b.abilities || a.catchRate != b.catchRate || a.baseExp != b.baseExp || a.gender != b.gender || a.growth != b.growth || a.eggGroups != b.eggGroups))
            std::cerr << id << " " << a.de << ": stats " << (a.stats != b.stats) << " types " << (a.types != b.types) << " abil " << (a.abilities != b.abilities) << "(" << a.abilities.size() << "/" << b.abilities.size() << ") catch " << (a.catchRate != b.catchRate) << " exp " << (a.baseExp != b.baseExp) << " gender " << (a.gender != b.gender) << " growth " << (a.growth != b.growth) << " egg " << (a.eggGroups != b.eggGroups) << "(" << a.eggGroups.size() << "/" << b.eggGroups.size() << ")\n";
        if (!firstWild && a.wild.size() != b.wild.size())
            firstWild = id;
        if (std::getenv("POKEHUB_DIFF"))
        {
            auto tm = [](std::vector<int> t) { std::sort(t.begin(), t.end()); return t; };
            if (a.learnset.level != b.learnset.level)
                std::cerr << id << " " << a.de << ": Level-Attacken " << a.learnset.level.size() << " / " << b.learnset.level.size() << "\n";
            if (tm(a.learnset.tm) != tm(b.learnset.tm))
                std::cerr << id << " " << a.de << ": TM " << a.learnset.tm.size() << " / " << b.learnset.tm.size() << "\n";
            auto evo = [&](const std::vector<Evolution>& list) {
                std::string s;
                for (const auto& e : list)
                    s += " " + e.method + "(" + std::to_string(e.level ? e.level : e.item ? e.item : e.move ? e.move : e.species)
                         + ")→" + data.species[e.to].de;
                return s;
            };
            if (evo(a.evolutions) != evo(b.evolutions))
                std::cerr << id << " " << a.de << ":" << evo(a.evolutions) << "  ⇒ " << evo(b.evolutions) << "\n";
            if (a.heightDm != b.heightDm || a.weightHg != b.weightHg)
                std::cerr << id << " " << a.de << ": Größe/Gewicht\n";
        }
    }
    std::cout << "{\"code\":\"" << rep.gameCode << "\",\"species\":" << rep.speciesChanged << ",\"learnsets\":" << rep.learnsetsChanged
              << ",\"evolutions\":" << rep.evolutionsChanged << ",\"moves\":" << rep.movesChanged << ",\"wild\":" << rep.wildChanged
              << ",\"evYield\":" << ev << ",\"heldItems\":" << held << ",\"hatch\":" << hatch << ",\"friendship\":" << friend_
              << ",\"forms\":" << forms << ",\"firstWildDiff\":" << firstWild << "}\n";
    return 0;
}

// S2/W2 aus der ROM lesen (S2/W2 Phase 7): Die saubere deutsche Weiß-2-ROM muss exakt die Originaldaten ergeben,
// Nicos Random-ROM vom Juni 2025 die bekannten Änderungen. data: b2w2-original.json#white2
static int checkRom5(const GameData& data, const char* cleanFile, const char* randomFile)
{
    int fails = 0;
    auto expect = [&](bool ok, const std::string& what) {
        std::cout << (ok ? "  ok      " : "  FEHLER  ") << what << "\n";
        fails += !ok;
    };
    auto load = [](const char* file) {
        std::ifstream in(file, std::ios::binary);
        return std::vector<uint8_t>((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
    };
    auto evoText = [&](const SpeciesInfo& s) {
        std::string out;
        for (const auto& e : s.evolutions)
            out += e.method + ":" + std::to_string(e.level) + "/" + std::to_string(e.item) + "/" + std::to_string(e.species)
                   + "→" + std::to_string(e.to) + " ";
        return out;
    };

    const std::vector<uint8_t> clean = load(cleanFile);
    RomDataReport rep;
    std::string error;
    auto d = gameDataFromRom(data, clean.data(), clean.size(), &rep, &error);
    expect(d != nullptr, "Saubere ROM lesbar " + error);
    if (d)
    {
        expect(rep.gameCode == "IRDD" && !rep.speciesChanged && !rep.learnsetsChanged && !rep.evolutionsChanged
                   && !rep.movesChanged && !rep.wildChanged && romDataSummary(rep).empty(),
               "Saubere ROM = Originaldaten (Bericht leer)");
        // Alles, was der Bericht nicht zählt, einzeln – auch Reihenfolge und Jahreszeiten der Fundorte
        int diff = 0;
        for (int id = 1; id <= data.speciesCount(); id++)
        {
            const SpeciesInfo& a = data.species[id];
            const SpeciesInfo& b = d->species[id];
            bool same = a.evYield == b.evYield && a.heldItems == b.heldItems && a.hatchCycles == b.hatchCycles
                        && a.friendship == b.friendship && a.heightDm == b.heightDm && a.weightHg == b.weightHg
                        && a.hiddenAbility == b.hiddenAbility && a.wild.size() == b.wild.size();
            for (size_t f = 0; same && f < a.forms.size(); f++)
                same = a.forms[f].stats == b.forms[f].stats && a.forms[f].types == b.forms[f].types
                       && a.forms[f].abilities == b.forms[f].abilities && a.forms[f].hiddenAbility == b.forms[f].hiddenAbility
                       && a.forms[f].learnset.level == b.forms[f].learnset.level;
            diff += !same;
        }
        expect(diff == 0, "… auch Formen, versteckte Fähigkeit, Größe, Items, Anzahl Fundorte (" + std::to_string(diff) + " anders)");
        int moves = 0;
        for (int id = 1; id <= data.moveCount(); id++)
            moves += data.moves[id].contact != d->moves[id].contact || data.moves[id].effectChance != d->moves[id].effectChance;
        expect(moves == 0, "… Attacken: Kontakt und Effekt-Chance (" + std::to_string(moves) + " anders)");
        expect(d->species[386].forms.size() == 3 && d->species[386].forms[0].stats == std::array<int, 6>{50, 180, 20, 180, 20, 150},
               "Deoxys-Angriffsform aus der Form-Datei");
    }

    const std::vector<uint8_t> random = load(randomFile);
    rep = {};
    d = gameDataFromRom(data, random.data(), random.size(), &rep, &error);
    expect(d != nullptr, "Random-ROM lesbar " + error);
    if (d)
    {
        expect(!rep.speciesChanged && !rep.learnsetsChanged && rep.evolutionsChanged == 21 && !rep.movesChanged
                   && rep.wildChanged == 610,
               "Random-ROM: 21 Entwicklungen, 610 Fundorte anders (" + romDataSummary(rep) + ")");
        expect(evoText(d->species[64]) == "level:37/0/0→65 ", "Kadabra: Level 37 statt Tausch (" + evoText(d->species[64]) + ")");
        expect(evoText(d->species[588]) == "level_species_in_party:0/0/616→589 ",
               "Laukaps: mit Schnuthelm im Team (" + evoText(d->species[588]) + ")");
        expect(evoText(data.species[588]) == "trade_with_species:0/0/616→589 ", "… Original: Tausch gegen Schnuthelm");
        int wild = 0;
        for (int id = 1; id <= d->speciesCount(); id++)
            wild += !d->species[id].wild.empty();
        expect(wild > 300, "Random-ROM: " + std::to_string(wild) + " Pokémon wild anzutreffen");
        // Der Randomizer macht aus „Tausch mit Item“ zwei Einträge (tagsüber + nachts) → ein Weg, ohne Tageszeit
        expect(evolutionPaths(*d, 95).size() == 1 && describeEvolutionsTo(*d, d->species[95], 208) == "Lv.-Up, trägt Metallmantel",
               "Onix: ein Weg „" + describeEvolutionsTo(*d, d->species[95], 208) + "“");
        expect(evolutionPaths(*d, 366).size() == 2 && describeEvolutionsTo(*d, d->species[366], 367) == "Lv.-Up, trägt Abysszahn",
               "Perlu: zwei Wege, „" + describeEvolutionsTo(*d, d->species[366], 367) + "“");
    }
    expect(evolutionPaths(data, 349).size() == 1, "Original Barschwa: ein Weg zu Milotic „"
                                                       + describeEvolutionsTo(data, data.species[349], 350) + "“");

    // Edition muss passen: Weiß-2-ROM mit Schwarz-2-Daten → Fehler statt falscher Fundorte
    std::ifstream file(std::getenv("POKEHUB_B2W2_JSON") ? std::getenv("POKEHUB_B2W2_JSON") : "src/nuzlocke/data/b2w2-original.json");
    std::stringstream buf;
    buf << file.rdbuf();
    auto black = GameData::fromJson(buf.str(), &error, "black2");
    expect(black && !gameDataFromRom(*black, clean.data(), clean.size(), nullptr, &error) && error.find("passen nicht") != std::string::npos,
           "Weiß-2-ROM mit Schwarz-2-Daten: abgelehnt");
    expect(romDataFingerprint(clean.data(), clean.size()) != romDataFingerprint(random.data(), random.size()),
           "Fingerabdruck unterscheidet die beiden ROMs");

    std::cout << (fails ? std::to_string(fails) + " FEHLER\n" : "Alles ok\n");
    return fails ? 1 : 0;
}

// Pokémon als JSON – Feldnamen wie readPK4 in Hub pt-save.js, damit check-save.mjs direkt vergleichen kann
static nlohmann::json monJson(const GameData& data, const Pokemon& m)
{
    auto date = [](const Pk4Date& d) { return d.year ? nlohmann::json{d.year, d.month, d.day} : nlohmann::json(); };
    auto loc = [&](int id) { const NamePair* n = data.metLocation(id); return n ? n->de : std::string(); };
    return {
        {"key", m.key()}, {"pid", m.pid}, {"species", m.species}, {"form", m.form}, {"item", m.item}, {"tid", m.tid},
        {"sid", m.sid}, {"exp", m.exp}, {"friendship", m.friendship}, {"ability", m.ability},
        {"hiddenAbility", m.hiddenAbility}, {"language", m.language},
        {"ev", m.ev}, {"iv", m.iv}, {"moves", m.moves}, {"pp", m.pp}, {"ppUps", m.ppUps}, {"isEgg", m.egg},
        {"isNicknamed", m.nicknamed}, {"fateful", m.fateful}, {"gender", m.gender}, {"nickname", m.nickname},
        {"version", m.version}, {"otName", m.otName}, {"otGender", m.otGender}, {"eggDate", date(m.eggDate)},
        {"metDate", date(m.metDate)}, {"eggLocation", m.eggLocation}, {"metLocation", m.metLocation},
        {"eggName", loc(m.eggLocation)}, {"metName", loc(m.metLocation)}, {"metLevel", m.metLevel},
        {"pokerus", m.pokerus}, {"ball", m.ball}, {"encounterType", m.encounterType}, {"nature", m.nature},
        {"level", m.level}, {"shiny", m.shiny}, {"expThis", m.expThis},
        {"expNext", m.expNext < 0 ? nlohmann::json() : nlohmann::json(m.expNext)}, {"status", m.status}, {"hp", m.hp},
        {"stats", m.stats}, {"hiddenPower", {{"type", m.hiddenPowerType}, {"power", m.hiddenPowerPower}}},
    };
}

// Spielstand lesen: .sav (aktuelle Blöcke wie im Spiel) oder – mit offset – beliebige Datei, in der der General-Block
// an offset und der Storage-Block direkt dahinter liegt (RAM-Dump, CLAUDE.md 8.3)
static int checkSave(const GameData& data, const char* file, const char* offsetText)
{
    std::ifstream in(file, std::ios::binary);
    if (!in)
    {
        std::cerr << "Datei nicht lesbar: " << file << "\n";
        return 2;
    }
    const std::vector<uint8_t> bytes((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
    size_t general = 0, storage = 0;
    nlohmann::json checks;
    std::vector<uint8_t> area;   // S2/W2: zusammengesetzter Spielstand-Bereich; ORAS: die Datei „main“
    if (data.generation >= 6)
    {
        // Omega Rubin / Alpha Saphir: eine Kopie in Datei-Layout (save_oras.h); mit offset liegt sie dort am Stück
        if (offsetText)
        {
            general = std::strtoul(offsetText, nullptr, 0);
            if (general + oras::SAVE_SIZE > bytes.size())
            {
                std::cerr << "Offset zu groß\n";
                return 2;
            }
            area.assign(bytes.begin() + long(general), bytes.begin() + long(general + oras::SAVE_SIZE));
        }
        else
        {
            auto f = checkSaveFileORAS(bytes.data(), bytes.size());
            if (!f)
            {
                std::cerr << "Kein ORAS-Spielstand\n";
                return 1;
            }
            checks = {{"valid", f->valid}, {"badBlocks", f->badBlocks}};
            area = bytes;
        }
    }
    else if (data.generation >= 5)
    {
        // Schwarz 2 / Weiß 2: ein Bereich statt General/Storage (save_b2w2.h); mit offset liegt er dort am Stück
        if (offsetText)
        {
            general = std::strtoul(offsetText, nullptr, 0);
            if (general + b2w2::DATA_SIZE > bytes.size())
            {
                std::cerr << "Offset zu groß\n";
                return 2;
            }
            area.assign(bytes.begin() + long(general), bytes.begin() + long(general + b2w2::DATA_SIZE));
        }
        else
        {
            auto f = readSaveFileB2W2(bytes.data(), bytes.size());
            if (!f)
            {
                std::cerr << "Kein S2/W2-Spielstand\n";
                return 1;
            }
            checks = {{"valid", f->valid}, {"fromBackup", f->fromBackup}, {"count", f->count}, {"badBlocks", f->badBlocks}};
            area = std::move(f->save);
        }
    }
    else if (offsetText)
    {
        general = std::strtoul(offsetText, nullptr, 0);
        storage = general + pt::STORAGE_OFFSET;
        if (storage + pt::STORAGE_SIZE > bytes.size())
        {
            std::cerr << "Offset zu groß\n";
            return 2;
        }
    }
    else
    {
        const auto blocks = findSaveFileBlocks(bytes.data(), bytes.size());
        if (!blocks)
        {
            std::cerr << "Kein Platin-Spielstand\n";
            return 1;
        }
        general = blocks->general;
        storage = blocks->storage;
        checks = {{"general", blocks->generalValid}, {"storage", blocks->storageValid}, {"fallback", blocks->fallback}};
    }

    const SaveContents s = data.generation >= 6   ? readSaveORAS(data, area.data())
                         : data.generation >= 5 ? readSaveB2W2(data, area.data())
                                                : readSaveBlocks(data, bytes.data() + general, bytes.data() + storage);
    const TrainerInfo& t = s.trainer;
    nlohmann::json out = {
        {"game", s.game}, {"generalOffset", general}, {"storageOffset", storage}, {"checksums", checks},
        {"currentBox", s.currentBox},
        {"trainer", {{"name", t.name}, {"tid", t.tid}, {"sid", t.sid}, {"money", t.money}, {"gender", t.gender},
                     {"language", t.language}, {"badges", t.badges}, {"badgeCount", t.badgeCount},
                     {"gameClear", t.gameClear}, {"nationalDex", t.nationalDex}, {"coins", t.coins},
                     {"playTime", {{"h", t.playTime.hours}, {"m", t.playTime.minutes}, {"s", t.playTime.seconds}}},
                     {"rival", t.rival}}},
    };
    out["party"] = nlohmann::json::array();
    for (const Pokemon& m : s.party)
        out["party"].push_back(monJson(data, m));
    out["boxes"] = nlohmann::json::array();
    for (const BoxInfo& b : s.boxes)
    {
        nlohmann::json slots = nlohmann::json::array();
        for (const auto& m : b.mons)
            slots.push_back(m ? monJson(data, *m) : nlohmann::json());
        out["boxes"].push_back({{"name", b.name}, {"wallpaper", b.wallpaper}, {"slots", slots}});
    }
    out["daycare"] = nlohmann::json::array();
    for (const DaycareMon& d : s.daycare)
    {
        nlohmann::json j = monJson(data, d.mon);
        j["daycareExp"] = d.gainedExp;
        j["levelNow"] = d.levelNow;
        out["daycare"].push_back(j);
    }
    out["badSlots"] = nlohmann::json::array();
    for (const BadSlot& b : s.badSlots)
        out["badSlots"].push_back({{"area", b.area == BadSlot::Party ? "party" : b.area == BadSlot::Box ? "box" : "daycare"},
                                   {"box", b.box}, {"slot", b.slot}});
    std::cout << out.dump() << "\n";
    return 0;
}

static std::vector<uint8_t> readFile(const char* file)
{
    std::ifstream in(file, std::ios::binary);
    return std::vector<uint8_t>((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
}

static std::string hexAddr(size_t v)
{
    char buf[16];
    std::snprintf(buf, sizeof buf, "0x%08X", unsigned(v));
    return buf;
}

// RAM-Dump: alle Kopien des Spielstands, Dauer der Suche und was der Locator nach zwei Lesevorgängen liefert
// Mitschnitt (recorder.h) über eine Reihe von Dumps – jeder Dump zweimal gelesen wie im Spiel, Log nach stdout, ohne
// Dumps. Spiel: das Modul, dessen Daten geladen sind.
static int recordDumps(const GameData& data, int count, char** files)
{
    const GameModule& game = data.generation == 5 ? B2W2 : PT;
    Log::setEcho([](const std::string& text) { std::cout << text << "\n"; });
    Locator loc(game);
    Recorder rec;
    uint64_t frame = 0;
    for (int i = 0; i < count; i++)
    {
        const std::vector<uint8_t> ram = readFile(files[i]);
        if (ram.empty())
        {
            std::cerr << "Datei nicht lesbar: " << files[i] << "\n";
            return 2;
        }
        std::cout << "── " << files[i] << "\n";
        for (int k = 0; k < 2; k++)
        {
            frame += 15;
            loc.update(ram.data(), ram.size(), frame);
            const std::shared_ptr<const LiveSave> save = loc.save();
            rec.update(game, &data, ram.data(), ram.size(), loc.parties(), save.get(), frame, "");
        }
    }
    Log::setEcho(nullptr);
    return 0;
}

static int checkRam(const GameData& data, const char* file)
{
    const std::vector<uint8_t> ram = readFile(file);
    if (ram.empty())
    {
        std::cerr << "Datei nicht lesbar: " << file << "\n";
        return 2;
    }
    const auto t0 = std::chrono::steady_clock::now();
    const auto cands = pt::findSaveBlocks(ram.data(), ram.size());
    const double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();

    nlohmann::json out = {{"file", file}, {"searchMs", ms}};
    out["candidates"] = nlohmann::json::array();
    for (const auto& c : cands)
        out["candidates"].push_back({{"address", hexAddr(MAIN_RAM_BASE + c.offset)}, {"party", c.partyCount},
                                     {"playTime", std::to_string(c.playTime.hours) + ":" + std::to_string(c.playTime.minutes)
                                                      + ":" + std::to_string(c.playTime.seconds)}});
    Locator loc(PT);
    const bool first = loc.update(ram.data(), ram.size(), 1);
    const bool second = loc.update(ram.data(), ram.size(), 2);
    out["firstRead"] = first;
    out["secondRead"] = second;
    if (auto s = loc.save())
    {
        const SaveContents c = readLive(data, *s);
        out["live"] = hexAddr(s->address);
        out["trainer"] = c.trainer.name;
        out["party"] = nlohmann::json::array();
        for (const Pokemon& m : c.party)
            out["party"].push_back(m.nickname + " Lv" + std::to_string(m.level) + " " + std::to_string(m.hp) + "/"
                                   + std::to_string(m.stats[0]) + " " + m.key());
        int boxed = 0;
        for (const auto& b : c.boxes)
            for (const auto& m : b.mons)
                boxed += m.has_value();
        out["boxed"] = boxed;
    }
    std::cout << out.dump(2) << "\n";
    return 0;
}

// Forschung S2/W2 (Phase 4): RAM-Dump nach Gen-5-Strukturen absuchen – SaveData/GameData/Kampf über die Strukturen
// aus dem Decomp (Ergebnisse CLAUDE.md 8.5 „RAM“), Team-Strukturen (Kapazität 6, Anzahl 1–6,
// 6 × 220 Byte), Spielstand-Bereiche (Fußzeile mit Magic bzw. Team − 0x18E00), einzelne Team-Pokémon außerhalb davon
// (Kampf-Kopien in anderer Form) und einzelne Box-Pokémon außerhalb der Bereiche.
static int scanRam5(const GameData& data, const char* file)
{
    const std::vector<uint8_t> ram = readFile(file);
    if (ram.size() < 0x400000)
    {
        std::cerr << "Kein 4-MB-Dump: " << file << "\n";
        return 2;
    }
    const size_t n = ram.size();
    auto u32 = [&](size_t o) { return uint32_t(ram[o]) | uint32_t(ram[o + 1]) << 8 | uint32_t(ram[o + 2]) << 16
                                      | uint32_t(ram[o + 3]) << 24; };
    auto speciesName = [&](int s) {
        return s > 0 && s <= data.speciesCount() ? data.species[size_t(s)].de : std::string("?");
    };
    auto monText = [&](const Pokemon& m) {
        return m.nickname + " (" + speciesName(m.species) + ") Lv" + std::to_string(m.level) + " "
               + std::to_string(m.hp) + "/" + std::to_string(m.stats[0]) + " " + m.key();
    };
    auto ptr = [&](size_t o) -> std::optional<size_t> {   // DS-Zeiger in den Main-RAM → Offset
        const uint32_t p = u32(o);
        if (p < MAIN_RAM_BASE || p - MAIN_RAM_BASE >= n)
            return std::nullopt;
        return size_t(p - MAIN_RAM_BASE);
    };
    nlohmann::json out = {{"file", file}};

    // Strukturen nach Decomp pokebw2 (CLAUDE.md 8.5 „RAM“):
    //   SaveData (gfl/save/save_backup_system.c): u32 0, 0x26000, 0x26000, Magic, …, +0x30 saveSize, +0x34 data*
    //   GameData (system/game/game_data.c, 0x318 Byte): +0 SaveControl*, +0x114 Spieler (playerStates[4]: u16 Zone,
    //     +0x20 PlayerInfo), +0x190 bag* (= data + 0x18400), +0x194 party* (= data + 0x18E00), +0x2F0 PlayTime*
    //   BattleSetup (system/battle/battle_setup.h): +0 Kampfart, +4 Stil, +0x12 Zone, +0x24 party*[4], +0x70 GameData*,
    //     +0x98 Orden, +0x9C Flags, +0xA8 Ergebnis, +0xAC gefangener Platz
    //   BattleMon (battle/battle_pokemon_param.h): +0 PartyPkm*, +0xC Art, +0xE KP max, +0x10 KP, +0x18 Level, +0x19 monId
    std::optional<size_t> saveData, area, gameData;
    for (size_t o = 0; o + 0x38 <= n; o += 4)
        if (u32(o) == 0 && u32(o + 4) == b2w2::AREA_SIZE && u32(o + 8) == b2w2::AREA_SIZE && u32(o + 12) == b2w2::MAGIC
            && u32(o + 0x30) == b2w2::DATA_SIZE)
            if (auto d = ptr(o + 0x34); d && *d + b2w2::DATA_SIZE <= n)
            {
                saveData = o;
                area = *d;
                break;
            }
    if (saveData)
    {
        out["saveData"] = {{"address", hexAddr(MAIN_RAM_BASE + *saveData)}, {"data", hexAddr(MAIN_RAM_BASE + *area)},
                           {"count", u32(*saveData + 0x28)}};
        const uint32_t bag = uint32_t(MAIN_RAM_BASE + *area + 0x18400), party = uint32_t(MAIN_RAM_BASE + *area + 0x18E00);
        for (size_t o = 0x190; o + 8 <= n; o += 4)
            if (u32(o) == bag && u32(o + 4) == party)
            {
                gameData = o - 0x190;
                break;
            }
    }
    if (gameData)
    {
        const size_t g = *gameData;
        nlohmann::json j = {{"address", hexAddr(MAIN_RAM_BASE + g)}};
        if (auto sc = ptr(g); sc && *sc + 0x14 <= n)
            j["saveControlOk"] = u32(*sc + 0x10) == uint32_t(MAIN_RAM_BASE + *saveData);
        j["zone"] = int(ram[g + 0x114] | ram[g + 0x115] << 8);
        j["player"] = decodeGen5String(ram.data() + g + 0x114 + 0x20, 16);
        if (auto pt = ptr(g + 0x2F0); pt && *pt + 8 <= n)
            j["playTime"] = std::to_string(ram[*pt] | ram[*pt + 1] << 8) + ":" + std::to_string(ram[*pt + 2]) + ":"
                            + std::to_string(ram[*pt + 3]);
        out["gameData"] = j;
    }

    // Spielstand-Bereiche über die Fußzeile (u32 Zähler, u32 Größe, u32 Magic)
    std::vector<size_t> areas;
    out["footers"] = nlohmann::json::array();
    for (size_t o = 8; o + 4 <= n; o += 4)
    {
        if (u32(o) != b2w2::MAGIC || u32(o - 4) != b2w2::DATA_SIZE)
            continue;
        const size_t footer = o - 8;
        nlohmann::json j = {{"footer", hexAddr(MAIN_RAM_BASE + footer)}, {"count", u32(footer)}};
        if (footer >= b2w2::FOOTER)
        {
            const size_t area = footer - b2w2::FOOTER;
            j["area"] = hexAddr(MAIN_RAM_BASE + area);
            areas.push_back(area);
        }
        out["footers"].push_back(j);
    }

    // Team-Strukturen
    struct Party { size_t at; int count, ok; };
    std::vector<Party> parties;
    out["parties"] = nlohmann::json::array();
    for (size_t o = 0; o + 8 + 6 * PK5_PARTY_SIZE <= n; o += 4)
    {
        if (u32(o) != 6 || u32(o + 4) < 1 || u32(o + 4) > 6)
            continue;
        const int count = int(u32(o + 4));
        nlohmann::json mons = nlohmann::json::array();
        int ok = 0;
        for (int i = 0; i < count; i++)
        {
            Pk4Status st;
            auto m = readPokemon(data, ram.data() + o + 8 + size_t(i) * PK5_PARTY_SIZE, PK5_PARTY_SIZE, &st, true);
            if (m)
            {
                ok++;
                mons.push_back(monText(*m) + " flags=" + std::to_string(ram[o + 8 + size_t(i) * PK5_PARTY_SIZE + 4]));
            }
            else
                mons.push_back("ungültig (" + std::to_string(int(st)) + ")");
        }
        if (ok == 0)
            continue;
        parties.push_back({o, count, ok});
        nlohmann::json j = {{"address", hexAddr(MAIN_RAM_BASE + o)}, {"count", count}, {"valid", ok}, {"mons", mons}};
        // Liegt davor ein Spielstand-Bereich (Team bei +0x18E00)?
        if (o >= b2w2::PARTY.offset && o - b2w2::PARTY.offset + b2w2::DATA_SIZE <= n)
        {
            const size_t area = o - b2w2::PARTY.offset;
            const uint8_t* s = ram.data() + area;
            const TrainerInfo t = readTrainerB2W2(data, s);
            const SaveContents c = readSaveB2W2(data, s);
            int boxed = 0;
            for (const auto& b : c.boxes)
                for (const auto& m : b.mons)
                    boxed += m.has_value();
            const size_t footer = area + b2w2::FOOTER;
            j["asSave"] = {{"area", hexAddr(MAIN_RAM_BASE + area)}, {"trainer", t.name}, {"tid", t.tid}, {"sid", t.sid},
                           {"playTime", std::to_string(t.playTime.hours) + ":" + std::to_string(t.playTime.minutes) + ":"
                                            + std::to_string(t.playTime.seconds)},
                           {"badges", t.badgeCount}, {"money", t.money}, {"boxed", boxed},
                           {"badSlots", c.badSlots.size()}, {"magic", u32(footer + 8) == b2w2::MAGIC},
                           {"footerCount", u32(footer)}, {"currentBox", c.currentBox}};
        }
        out["parties"].push_back(j);
    }

    // Kampf: BattleSetup (zeigt auf GameData, Team 0 ist eine gefundene Team-Struktur) und BattleMons (zeigen auf ein
    // Pokémon einer gefundenen Team-Struktur, gleiche Art)
    auto partyAt = [&](size_t o) {
        for (const Party& p : parties)
            if (p.at == o)
                return true;
        return false;
    };
    if (gameData)
        for (size_t o = 0; o + 0xB0 <= n; o += 4)
        {
            if (u32(o + 0x70) != uint32_t(MAIN_RAM_BASE + *gameData))
                continue;
            auto p0 = ptr(o + 0x24);
            if (!p0 || !partyAt(*p0))
                continue;
            out["battleSetup"] = {{"address", hexAddr(MAIN_RAM_BASE + o)}, {"type", u32(o)}, {"style", u32(o + 4)},
                                  {"zone", int(ram[o + 0x12] | ram[o + 0x13] << 8)}, {"badges", int(ram[o + 0x98])},
                                  {"flags", u32(o + 0x9C)}, {"result", u32(o + 0xA8)}, {"captured", int(ram[o + 0xAC])}};
            break;
        }
    out["battleMons"] = nlohmann::json::array();
    for (size_t o = 0; o + 0x20 <= n; o += 4)
    {
        auto src = ptr(o);
        if (!src)
            continue;
        for (const Party& p : parties)
        {
            if (*src < p.at + 8 || *src >= p.at + 8 + size_t(p.count) * PK5_PARTY_SIZE
                || (*src - p.at - 8) % PK5_PARTY_SIZE != 0)
                continue;
            const int species = ram[o + 0xC] | ram[o + 0xD] << 8;
            const int maxHp = ram[o + 0xE] | ram[o + 0xF] << 8, hp = ram[o + 0x10] | ram[o + 0x11] << 8;
            auto m = readPokemon(data, ram.data() + *src, PK5_PARTY_SIZE, nullptr, true);
            if (!m || m->species != species || hp > maxHp || ram[o + 0x18] < 1 || ram[o + 0x18] > 100)
                continue;
            out["battleMons"].push_back(hexAddr(MAIN_RAM_BASE + o) + " " + speciesName(species) + " " + std::to_string(hp)
                                        + "/" + std::to_string(maxHp) + " Lv" + std::to_string(ram[o + 0x18]) + " monId="
                                        + std::to_string(ram[o + 0x19]) + " " + m->key());
        }
    }

    auto inside = [&](size_t o, size_t size) {
        for (size_t a : areas)
            if (o >= a && o + size <= a + b2w2::DATA_SIZE)
                return true;
        for (const Party& p : parties)
            if (o >= p.at && o + size <= p.at + 8 + size_t(p.count) * PK5_PARTY_SIZE)
                return true;
        return false;
    };

    // Einzelne Team-Pokémon (220 Byte, glaubhafte Kampfwerte) außerhalb von Bereichen und Team-Strukturen
    out["looseParty"] = nlohmann::json::array();
    for (size_t o = 0; o + PK5_PARTY_SIZE <= n; o += 4)
    {
        if (inside(o, PK5_PARTY_SIZE) || (ram[o] == 0 && ram[o + 1] == 0 && ram[o + 6] == 0 && ram[o + 7] == 0))
            continue;
        Pk4Status st;
        if (auto m = readPokemon(data, ram.data() + o, PK5_PARTY_SIZE, &st, true))
            out["looseParty"].push_back(hexAddr(MAIN_RAM_BASE + o) + " " + monText(*m)
                                        + " flags=" + std::to_string(ram[o + 4]));
    }
    // Einzelne Box-Pokémon (136 Byte) außerhalb – nur zählen und die ersten zeigen
    int looseBox = 0;
    out["looseBoxFirst"] = nlohmann::json::array();
    for (size_t o = 0; o + PK4_BOX_SIZE <= n; o += 4)
    {
        if (inside(o, PK4_BOX_SIZE) || (ram[o] == 0 && ram[o + 1] == 0 && ram[o + 6] == 0 && ram[o + 7] == 0))
            continue;
        Pk4Status st;
        if (auto m = readPokemon(data, ram.data() + o, PK4_BOX_SIZE, &st))
        {
            looseBox++;
            if (out["looseBoxFirst"].size() < 40)
                out["looseBoxFirst"].push_back(hexAddr(MAIN_RAM_BASE + o) + " " + monText(*m));
        }
    }
    out["looseBox"] = looseBox;
    std::cout << out.dump(2) << "\n";
    return 0;
}

// Szenarien für die Auswahl der Live-Kopie (braucht einen Dump mit mindestens zwei Kopien, z. B. test-phase1.bin)
static int checkLocator(const char* file)
{
    const std::vector<uint8_t> base = readFile(file);
    const auto cands = pt::findSaveBlocks(base.data(), base.size());
    if (cands.size() < 2)
    {
        std::cerr << "Dump braucht mindestens zwei Kopien des Spielstands\n";
        return 2;
    }
    // A = höhere Spielzeit (im Dump die echte Live-Kopie), B = die andere
    const SaveCandidate a = cands[0].playTime.totalSeconds() >= cands[1].playTime.totalSeconds() ? cands[0] : cands[1];
    const SaveCandidate b = a.offset == cands[0].offset ? cands[1] : cands[0];
    auto tickTime = [](std::vector<uint8_t>& ram, size_t block, int seconds) {
        uint8_t* t = ram.data() + block + pt::TRAINER + pt::PLAY_TIME;
        int total = (t[0] | (t[1] << 8)) * 3600 + t[2] * 60 + t[3] + seconds;
        t[0] = uint8_t((total / 3600) & 0xFF); t[1] = uint8_t((total / 3600) >> 8);
        t[2] = uint8_t(total / 60 % 60); t[3] = uint8_t(total % 60);
    };
    int fails = 0;
    auto expect = [&](bool ok, const std::string& what) {
        std::cout << (ok ? "  ok      " : "  FEHLER  ") << what << "\n";
        fails += !ok;
    };
    const uint32_t A = uint32_t(MAIN_RAM_BASE + a.offset), B = uint32_t(MAIN_RAM_BASE + b.offset);
    std::cout << "A = " << hexAddr(A) << " (höhere Spielzeit), B = " << hexAddr(B) << "\n";

    Locator loc(PT);
    std::vector<uint8_t> ram = base;
    uint64_t frame = 0;
    expect(!loc.update(ram.data(), ram.size(), ++frame), "1. Lesen: noch kein Stand (erst zweimal gleich)");
    expect(loc.update(ram.data(), ram.size(), ++frame), "2. Lesen: Stand bestätigt");
    expect(loc.save() && loc.save()->address == A, "Beim Start gewinnt die höhere Spielzeit (A)");
    expect(!loc.update(ram.data(), ram.size(), ++frame), "Gleicher Inhalt: kein neuer Stand");
    expect(!loc.status().ticking, "Spielzeit stand bisher still: noch kein echter Spielstand (Titelbild/Ladepuffer)");

    tickTime(ram, a.offset, 1);
    expect(!loc.update(ram.data(), ram.size(), ++frame), "Nur Spielzeit von A läuft: kein neuer Stand, bleibt A");
    expect(loc.status().address == A, "… Adresse weiter A");
    expect(loc.status().ticking, "… und jetzt „läuft“ (Run darf mitzählen)");

    // Titelbild → „Weiter“ (Nicos Tests 03.12.2026, „Gefangen: Elevoltek“): Erst stehen nur Ladepuffer still, A ist
    // gewählt. Dann läuft B los → Wechsel auf B, aber bis „zweimal gleich“ steckt in save() noch A. Der Run darf A nie
    // bekommen – ein Ladepuffer kann ältere Boxen haben als das echte Spiel.
    {
        Locator l(PT);
        std::vector<uint8_t> r = base;
        l.update(r.data(), r.size(), 1);
        l.update(r.data(), r.size(), 2);
        expect(l.save() && l.save()->address == A && !l.runSave(), "Titelbild: Stand A da, aber nichts für den Run (Spielzeit steht)");
        tickTime(r, b.offset, 1);
        l.update(r.data(), r.size(), 3);
        expect(l.status().address == B && l.status().ticking && l.save() && l.save()->address == A && !l.runSave(),
               "B läuft los: gewählt B, in save() noch A → Run bekommt nichts");
        l.update(r.data(), r.size(), 4);
        expect(l.runSave() && l.runSave()->address == B, "… nach zweimal gleich: Run bekommt B");
    }

    // Ein Box-Byte in A ändern (zählt als neuer Inhalt, macht keinen Kandidaten ungültig)
    ram[a.offset + pt::STORAGE_OFFSET + pt::BOX_NAMES] ^= 0x01;
    expect(!loc.update(ram.data(), ram.size(), ++frame), "Inhalt geändert, 1. Lesen: noch nicht übernommen");
    expect(loc.update(ram.data(), ram.size(), ++frame), "Inhalt geändert, 2. Lesen: neuer Stand");

    // Reset-Fall: A bleibt stehen, B läuft weiter (z. B. neu geladenes Spiel) → B wird live
    tickTime(ram, b.offset, 1);
    loc.update(ram.data(), ram.size(), ++frame);
    expect(loc.status().address == B, "B läuft weiter, A steht → B ist live");
    expect(loc.update(ram.data(), ram.size(), ++frame) && loc.save()->address == B, "… und B wird nach zweimal gleich übernommen");

    // Danach läuft wieder A → zurück zu A
    tickTime(ram, a.offset, 1);
    loc.update(ram.data(), ram.size(), ++frame);
    expect(loc.status().address == A, "A läuft wieder → zurück zu A");

    // Kein Spielstand mehr im RAM (Titelbild) → nach LOST_AFTER Lesevorgängen „verloren“, letzter Stand bleibt
    std::vector<uint8_t> empty(base.size(), 0);
    for (int i = 0; i < Locator::LOST_AFTER - 1; i++)
        loc.update(empty.data(), empty.size(), ++frame);
    expect(loc.status().state == LiveState::Live, "Kurz weg: noch live");
    loc.update(empty.data(), empty.size(), ++frame);
    expect(loc.status().state == LiveState::Lost && loc.save() != nullptr, "Lange weg: verloren, letzter Stand bleibt");
    loc.update(ram.data(), ram.size(), ++frame);
    loc.update(ram.data(), ram.size(), ++frame);
    expect(loc.status().state == LiveState::Live, "Wieder da: live");

    // Team-Eintrag kaputt (mitten im Schreiben gelesen) → Kopie gilt in dem Moment nicht, kein falscher Stand
    std::vector<uint8_t> broken = ram;
    broken[a.offset + pt::PARTY + 0x20] ^= 0xFF;
    const auto c2 = pt::findSaveBlocks(broken.data(), broken.size());
    expect(c2.size() == cands.size() - 1, "Kaputtes Team-Pokémon: diese Kopie zählt nicht");
    const std::string whyBroken = pt::explainSaveBlock(broken.data(), broken.size(), a.offset);
    std::cout << "          Diagnose: " << whyBroken << "\n";
    expect(whyBroken.find("Team-Platz 1") != std::string::npos && whyBroken.find("verschlüsselt und offen") != std::string::npos,
           "Diagnose erkennt kaputten Platz 1");

    // Pokémon, an dem das Spiel gerade arbeitet: XOR-entschlüsselt (Blöcke bleiben umsortiert), Flags gesetzt
    std::vector<uint8_t> plain = ram;
    {
        uint8_t* p = plain.data() + a.offset + pt::PARTY + PK4_PARTY_SIZE;   // Platz 2
        uint32_t seed = uint32_t(p[6] | (p[7] << 8));
        for (size_t i = 8; i < PK4_BOX_SIZE; i += 2)
        {
            seed = seed * 0x41C64E6Du + 0x6073u;
            p[i] ^= uint8_t(seed >> 16);
            p[i + 1] ^= uint8_t(seed >> 24);
        }
        p[4] = 0x03;
    }
    const auto cPlain = pt::findSaveBlocks(plain.data(), plain.size());
    expect(cPlain.size() == cands.size(), "Platz 2 liegt gerade unverschlüsselt (Spiel arbeitet daran): Kopie bleibt gültig");
    {
        // Gleicher Inhalt wie verschlüsselt? Locator setzt das Team sauber verschlüsselt ein → Fingerabdruck gleich
        Locator l1(PT), l2(PT);
        l1.update(ram.data(), ram.size(), 1);
        l1.update(ram.data(), ram.size(), 2);
        l2.update(plain.data(), plain.size(), 1);
        l2.update(plain.data(), plain.size(), 2);
        const size_t partyAt = pt::PARTY, partyLen = 6 * PK4_PARTY_SIZE;
        expect(l1.save() && l2.save()
                   && std::equal(l1.save()->general.begin() + partyAt, l1.save()->general.begin() + partyAt + partyLen,
                                 l2.save()->general.begin() + partyAt),
               "… und ergibt genau dasselbe Team wie verschlüsselt");
    }

    // Kampfwerte halb entschlüsselt (Nicos Test 13.12.2026: im Spiel liest etwas ständig Platz 2, z. B. Pokétch oder
    // Team-Menü). Das Spiel entschlüsselt Wort für Wort; endet der Frame mittendrin, stimmen vorn Status, Level, KP und
    // Werte schon, dahinter (Brief, Sticker) noch nicht. Das darf nicht als „Inhalt geändert“ zählen.
    {
        auto xorWords = [](uint8_t* p, size_t from, size_t to, uint32_t seed, size_t flipFrom, size_t flipTo) {
            for (size_t i = from, w = 0; i < to; i += 2, w++)
            {
                seed = seed * 0x41C64E6Du + 0x6073u;
                if (w >= flipFrom && w < flipTo)
                {
                    p[i] ^= uint8_t(seed >> 16);
                    p[i + 1] ^= uint8_t(seed >> 24);
                }
            }
        };
        Locator l(PT);
        l.update(ram.data(), ram.size(), 1);
        l.update(ram.data(), ram.size(), 2);
        bool found = true, same = true;
        uint64_t f = 2;
        for (size_t words = 10; words <= 50; words += 4)
            for (int dir = 0; dir < 2; dir++)
            {
                std::vector<uint8_t> half = ram;
                uint8_t* p = half.data() + a.offset + pt::PARTY + PK4_PARTY_SIZE;   // Platz 2
                const uint32_t pid = uint32_t(p[0] | (p[1] << 8) | (p[2] << 16)) | (uint32_t(p[3]) << 24);
                const uint32_t chk = uint32_t(p[6] | (p[7] << 8));
                if (dir == 0)
                {
                    // Betreten: Flags gesetzt, Kampfwerte vorn schon offen, Box-Teil noch verschlüsselt
                    p[4] = 0x03;
                    xorWords(p, PK4_BOX_SIZE, PK4_PARTY_SIZE, pid, 0, words);
                }
                else
                {
                    // Verlassen: Flags gelöscht, Box-Teil noch offen, Kampfwerte vorn schon wieder verschlüsselt
                    xorWords(p, 8, PK4_BOX_SIZE, chk, 0, 64);
                    xorWords(p, PK4_BOX_SIZE, PK4_PARTY_SIZE, pid, words, 50);
                }
                found = found && pt::findSaveBlocks(half.data(), half.size()).size() == cands.size();
                const bool pub = l.update(half.data(), half.size(), ++f);
                same = same && !pub && l.unstableReads() == 0;
            }
        expect(found, "Kampfwerte von Platz 2 halb entschlüsselt: Kopie bleibt gültig");
        expect(same, "… und zählt nicht als geänderter Inhalt (dahinter Brief/Sticker als Zwischenstand)");
    }

    // A nur kurz ungültig (Spiel schreibt gerade), B gültig: nicht auf den alten Stand B wechseln
    {
        Locator l(PT);
        std::vector<uint8_t> r = base;
        l.update(r.data(), r.size(), 1);
        l.update(r.data(), r.size(), 2);                   // A bestätigt
        tickTime(r, a.offset, 1);
        l.update(r.data(), r.size(), 3);                   // Spielzeit von A läuft → A ist die frische Kopie
        auto breakA = [&](std::vector<uint8_t> v) { v[a.offset + pt::PARTY + 0x20] ^= 0xFF; return v; };
        std::vector<uint8_t> rBroken = breakA(r);
        const bool pub = l.update(rBroken.data(), rBroken.size(), 4);
        expect(!pub && l.status().address == A && l.save() && l.save()->address == A,
               "A kurz ungültig, B gültig: bleibt bei A, zeigt keinen alten Stand");
        expect(l.unstableReads() == 1 && l.lastProblem().find("Team-Platz 1") != std::string::npos,
               "… Grund wird gezählt: " + l.lastProblem());

        // Neuer Inhalt, dazwischen ein ungültiger Lesevorgang → trotzdem nach zweimal gleich übernommen
        r[a.offset + pt::STORAGE_OFFSET + pt::BOX_NAMES] ^= 0x02;
        expect(!l.update(r.data(), r.size(), 5), "Neuer Inhalt, 1. Lesen: noch nicht übernommen");
        rBroken = breakA(r);
        l.update(rBroken.data(), rBroken.size(), 6);
        expect(l.update(r.data(), r.size(), 7) && l.save()->address == A,
               "… ungültig dazwischen, dann gleich wie vorher: übernommen");
        expect(l.unstableReads() == 0, "… Störung beendet");
    }

    // Dauer der Suche
    const auto t0 = std::chrono::steady_clock::now();
    for (int i = 0; i < 20; i++)
        pt::findSaveBlocks(base.data(), base.size());
    const double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count() / 20;
    std::cout << "Suche über " << base.size() / 1024 << " KB: " << ms << " ms im Schnitt\n";
    std::cout << (fails ? std::to_string(fails) + " FEHLER\n" : "Alles ok\n");
    return fails ? 1 : 0;
}

// Kampf: Nicos Dumps vom 03.12.2026 in Aufnahme-Reihenfolge (fixtures/, nicht im Repo). Jeder Dump wird zweimal
// gelesen (wie zwei Lesevorgänge ohne Änderung). Erwartet: Rossana 118/158 sofort aus der Kampf-Kopie.
static int checkBattle(const GameData& data, const std::string& dir)
{
    int fails = 0;
    auto expect = [&](bool ok, const std::string& what) {
        std::cout << (ok ? "  ok      " : "  FEHLER  ") << what << "\n";
        fails += !ok;
    };
    Locator loc(PT);
    uint64_t frame = 0;
    auto feed = [&](const char* name) -> SaveContents {
        const std::vector<uint8_t> ram = readFile((dir + "/" + name + ".bin").c_str());
        if (ram.empty())
        {
            std::cout << "  FEHLT   " << name << ".bin\n";
            fails++;
            return {};
        }
        loc.update(ram.data(), ram.size(), ++frame);
        loc.update(ram.data(), ram.size(), ++frame);
        const auto s = loc.save();
        if (!s)
            return {};
        SaveContents c = readLive(data, *s);
        std::cout << "  " << name << " (" << loc.status().candidates << " Kopien):";
        for (size_t i = 0; i < c.party.size(); i++)
            std::cout << " " << c.party[i].nickname << " " << c.party[i].hp << "/" << c.party[i].stats[0]
                      << (s->partyFromBattle[i] ? "*" : "");
        std::cout << "   (* = aus Kampf-Kopie)\n";
        return c;
    };
    auto hpOf = [](const SaveContents& c, const std::string& nick) {
        for (const Pokemon& m : c.party)
            if (m.nickname == nick)
                return m.hp;
        return -1;
    };
    auto fromBattle = [&](const SaveContents& c, const std::string& nick) {
        for (size_t i = 0; i < c.party.size(); i++)
            if (c.party[i].nickname == nick)
                return loc.save()->partyFromBattle[i];
        return false;
    };

    SaveContents c = feed("kampf-start");
    expect(hpOf(c, "ROSSANA") == 158 && hpOf(c, "VULNONA") == 0, "Kampfbeginn: Rossana 158, Vulnona 0 (aus dem Kampf davor)");
    c = feed("kampf-schaden");
    expect(hpOf(c, "ROSSANA") == 118 && fromBattle(c, "ROSSANA"), "Im Kampf: Rossana 118/158 aus der Kampf-Kopie");
    expect(hpOf(c, "MAMUTEL") == 200 && !fromBattle(c, "MAMUTEL"), "… unverändertes Mamutel weiter aus dem Spielstand");
    {
        // Bei jeder Aktion im Kampf fasst das Spiel alle Pokémon der Kampf-Kopie kurz an (Flags @0x04 gesetzt, Nico
        // sah „(Kampf)“ bei Pokémon, die nie draußen waren). Das ist keine Änderung. Kampf-Kopie in diesen Dumps @0x2C9C2C.
        std::vector<uint8_t> ram = readFile((dir + "/kampf-schaden.bin").c_str());
        if (ram.size() > 0x2C9C34 + 6 * PK4_PARTY_SIZE)
        {
            ram[0x2C9C34 + 5 * PK4_PARTY_SIZE + 4] = 0x03;   // Milotic (Platz 6) „in Bearbeitung“
            loc.update(ram.data(), ram.size(), ++frame);
            loc.update(ram.data(), ram.size(), ++frame);
            ram[0x2C9C34 + 5 * PK4_PARTY_SIZE + 4] = 0x00;
            loc.update(ram.data(), ram.size(), ++frame);
            loc.update(ram.data(), ram.size(), ++frame);
            const auto s = loc.save();
            const SaveContents cc = readLive(data, *s);
            expect(!fromBattle(cc, "MILOTIC") && fromBattle(cc, "ROSSANA") && hpOf(cc, "ROSSANA") == 118,
                   "Spiel fasst Milotic im Kampf nur an: kein „(Kampf)“; Rossana (Schaden) schon");
        }
    }
    c = feed("nach-kampf");
    expect(loc.status().candidates >= 1 && loc.status().address == loc.save()->address, "Nach dem Kampf: Spielstand trotz Zwischenstand gefunden");
    expect(hpOf(c, "ROSSANA") == 118 && !fromBattle(c, "ROSSANA"), "… Rossana 118 jetzt aus dem Spielstand");
    c = feed("nach-kampf-spaeter");
    expect(hpOf(c, "ROSSANA") == 118 && hpOf(c, "GROUDON") == 243, "Später: Rossana 118, Groudon (lag offen im RAM) gelesen");
    std::cout << (fails ? std::to_string(fails) + " FEHLER\n" : "Alles ok\n");
    return fails ? 1 : 0;
}

// Ereignisse: alle Fälle aus Hub tests/live-diff.test.cjs (Commit 41aeb58) mit denselben Daten und Erwartungen,
// dazu (mit Ordner) Nicos Kampf-Dumps der Reihe nach
static int checkTracker(const GameData& data, const char* dir)
{
    int fails = 0;
    auto expect = [&](bool ok, const std::string& what) {
        std::cout << (ok ? "  ok      " : "  FEHLER  ") << what << "\n";
        fails += !ok;
    };
    auto types = [](const std::vector<RunEvent>& ev) {
        std::string s;
        for (const RunEvent& e : ev)
            s += (s.empty() ? "" : ",") + std::string(eventName(e.type));
        return s;
    };

    // Wie im Hub-Test: TID 80085, SID 4711, Level 10, 30 KP, Fangort 204
    const int TID = 80085, SID = 4711;
    auto mon = [&](uint32_t pid, int species) {
        Pokemon m;
        m.pid = pid;
        m.species = species;
        m.tid = TID;
        m.sid = SID;
        m.level = 10;
        m.hp = 30;
        m.stats = {30, 10, 10, 10, 10, 10};
        m.otName = "Nico";
        m.metLocation = 204;
        m.metLevel = 5;
        return m;
    };
    struct BoxPut { int box, slot; Pokemon m; };
    auto save = [&](std::vector<Pokemon> party, std::vector<BoxPut> boxes, bool later) {
        SaveContents s;
        s.trainer.name = "Nico";
        s.trainer.tid = TID;
        s.trainer.sid = SID;
        s.trainer.badges = {true, false, false, false, false, false, false, false};
        s.trainer.playTime = {2, later ? 30 : 10, 0};
        s.party = std::move(party);
        for (Pokemon& m : s.party)
            m.inParty = true;
        s.boxes.resize(3);
        for (const BoxPut& b : boxes)
            s.boxes[b.box].mons[b.slot] = b.m;
        return s;
    };
    auto snap = [&](std::vector<Pokemon> party, std::vector<BoxPut> boxes = {}, bool later = false) {
        return makeSnapshot(save(std::move(party), std::move(boxes), later));
    };
    const Pokemon gecko = mon(1, 252), zigzachs = mon(2, 263);
    auto with = [](Pokemon m, auto f) { f(m); return m; };

    {
        const RunSnapshot s = snap({gecko, with(mon(3, 261), [](Pokemon& m) { m.hp = 0; })}, {{0, 0, zigzachs}, {2, 29, mon(4, 265)}});
        const SnapshotCounts c = counts(s);
        expect(c.party == 2 && c.box == 2 && c.daycare == 0 && c.fainted == 1 && c.badges == 1 && s.time == 2 * 3600 + 600,
               "Abzug: zählt Team, Boxen, Besiegte und Orden");
    }
    expect(diffSnapshots(snap({gecko}), snap({gecko})).empty(), "gleicher Stand: keine Ereignisse");
    {
        const auto ev = diffSnapshots(snap({gecko}), snap({gecko, zigzachs}, {{1, 4, with(mon(5, 270), [](Pokemon& m) { m.metLocation = 210; })}}, true));
        expect(types(ev) == "catch,catch" && ev[0].mon.area == MonArea::Party && ev[1].mon.area == MonArea::Box
                   && ev[1].mon.box == 1 && ev[1].mon.met == 210,
               "gefangen: neues Pokémon im Team oder in der Box (" + types(ev) + ")");
    }
    {
        const Pokemon kai = with(mon(6, 66), [](Pokemon& m) { m.tid = 1; m.sid = 2; m.otName = "Kai"; });
        const Pokemon egg = with(mon(7, 172), [](Pokemon& m) { m.egg = true; });
        const auto ev = diffSnapshots(snap({gecko}), snap({gecko, kai, egg}));
        expect(types(ev) == "gift,egg" && ev[0].mon.ot == "Kai", "fremder Originaltrainer = erhalten, Ei = Ei (" + types(ev) + ")");
    }
    {
        const RunSnapshot a = snap({gecko, zigzachs});
        const RunSnapshot b = snap({gecko, with(zigzachs, [](Pokemon& m) { m.hp = 0; })});
        const auto ev = diffSnapshots(a, b);
        expect(types(ev) == "faint" && ev[0].mon.species == 263, "besiegt: KP im Team fallen auf 0 (" + types(ev) + ")");
        expect(diffSnapshots(b, b).empty(), "… bleibt besiegt: kein zweites Ereignis");
        expect(types(diffSnapshots(b, a)) == "heal", "… und wieder fit");
    }
    {
        const RunSnapshot a = snap({gecko, with(zigzachs, [](Pokemon& m) { m.hp = 0; })});
        const auto ev = diffSnapshots(a, snap({gecko}, {{0, 3, zigzachs}}));
        expect(types(ev) == "heal,move" && ev[1].fromArea == MonArea::Party && ev[1].mon.box == 0,
               "besiegt in die Box gelegt: wieder fit und verschoben (" + types(ev) + ")");
    }
    {
        const RunSnapshot a = snap({gecko, with(mon(7, 172), [](Pokemon& m) { m.egg = true; })});
        const RunSnapshot b = snap({with(gecko, [](Pokemon& m) { m.species = 253; m.level = 16; }),
                                    with(mon(7, 172), [](Pokemon& m) { m.level = 1; })}, {}, true);
        const auto ev = diffSnapshots(a, b);
        expect(types(ev) == "evolve,hatch,level" && ev[0].from == 252 && ev[2].from == 10 && ev[2].mon.level == 16,
               "Level, Entwicklung und Schlüpfen (" + types(ev) + ")");
    }
    {
        SaveContents b = save({gecko}, {}, true);
        b.trainer.badges[1] = true;
        const auto ev = diffSnapshots(snap({gecko, zigzachs}), makeSnapshot(b));
        expect(types(ev) == "badge,gone" && ev[0].bit == 1 && ev[1].mon.species == 263, "Orden und freigelassen (" + types(ev) + ")");
    }
    expect(types(diffSnapshots(snap({gecko, zigzachs}, {}, true), snap({gecko}))) == "rewind",
           "Spielzeit rückwärts: älterer Stand, sonst kein Vergleich");
    {
        SaveContents other = save({gecko}, {}, false);
        other.trainer.tid = 1;
        RunSnapshot otherGame = snap({gecko});
        otherGame.game = "heartgold";
        expect(types(diffSnapshots(snap({gecko}), makeSnapshot(other))) == "switch"
                   && types(diffSnapshots(snap({gecko}), otherGame)) == "switch",
               "anderer Trainer oder anderes Spiel: Wechsel");
    }
    {
        const RunSnapshot s = snap({gecko, gecko});
        expect(s.mons.size() == 2 && diffSnapshots(s, snap({gecko, gecko})).empty(), "Doppelgänger mit gleicher Kennung gehen nicht verloren");
    }
    expect(snap({mon(9, 387)}).mons[0].id == "9-80085-4711", "Platin: Kennung PID-TID-SID wie Hub SoulLink.monKey");

    // Nicos Kampf-Dumps vom 03.12.2026 der Reihe nach: genau ein K.O. (Vulnona), sonst nichts Neues/Verschwundenes
    if (dir)
    {
        Locator loc(PT);
        uint64_t frame = 0;
        RunSnapshot prev;
        bool havePrev = false;
        int faints = 0, bad = 0;
        for (const char* name : {"IMKAMPF", "kampf-besiegt", "kampf-start", "kampf-schaden", "nach-kampf", "nach-kampf-spaeter"})
        {
            const std::vector<uint8_t> ram = readFile((std::string(dir) + "/" + name + ".bin").c_str());
            if (ram.empty())
            {
                std::cout << "  FEHLT   " << name << ".bin\n";
                fails++;
                continue;
            }
            loc.update(ram.data(), ram.size(), ++frame);
            loc.update(ram.data(), ram.size(), ++frame);
            const auto s = loc.save();
            if (!s)
                continue;
            const RunSnapshot now = makeSnapshot(readLive(data, *s));
            if (havePrev)
            {
                const auto ev = diffSnapshots(prev, now);
                std::cout << "          " << name << ": " << (ev.empty() ? "–" : "");
                for (const RunEvent& e : ev)
                {
                    std::cout << eventName(e.type) << "(" << (e.mon.nick.empty() ? std::to_string(e.mon.species) : e.mon.nick) << ") ";
                    faints += e.type == EventType::Faint && e.mon.species == 38;
                    bad += e.type == EventType::Catch || e.type == EventType::Gift || e.type == EventType::Egg
                           || e.type == EventType::Gone || e.type == EventType::Switch || e.type == EventType::Rewind;
                }
                std::cout << "\n";
            }
            prev = now;
            havePrev = true;
        }
        expect(faints == 1 && bad == 0, "Kampf-Dumps: genau ein K.O. (Vulnona), kein Fang/Verlust/Wechsel");
    }

    std::cout << (fails ? std::to_string(fails) + " FEHLER\n" : "Alles ok\n");
    return fails ? 1 : 0;
}

// Run-Zustand: Grundstand, Fang, Tod bleibt tot, Neustart, PC-Cursor, Freilassen, Savestate, Rücknahme, Wechsel.
// Schreibt in einen Ordner im Temp-Verzeichnis (wird gelöscht). Mit Fixtures-Ordner zusätzlich Nicos Kampf-Dumps.
static int checkRun(const GameData& data, const char* dir)
{
    namespace fs = std::filesystem;
    int fails = 0;
    auto expect = [&](bool ok, const std::string& what) {
        std::cout << (ok ? "  ok      " : "  FEHLER  ") << what << "\n";
        fails += !ok;
    };
    auto types = [](const std::vector<RunLogEntry>& ev) {
        std::string s;
        for (const RunLogEntry& e : ev)
            s += (s.empty() ? "" : ",") + e.type;
        return s;
    };
    const fs::path tmp = fs::temp_directory_path() / "pokehub-run-test";
    std::error_code ec;
    fs::remove_all(tmp, ec);
    const std::string storage = tmp.u8string();

    const int TID = 13706, SID = 52857;
    auto mon = [&](uint32_t pid, int species, int met = 204) {
        Pokemon m;
        m.pid = pid; m.species = species; m.tid = TID; m.sid = SID; m.level = 10; m.hp = 30;
        m.stats = {30, 10, 10, 10, 10, 10}; m.otName = "Nico"; m.metLocation = met; m.metLevel = 5; m.ball = 4;
        m.inParty = true;
        return m;
    };
    // Stand nach „minutes“ Minuten Spielzeit; Team + (optional) Box 1
    auto snap = [&](std::vector<Pokemon> party, std::vector<Pokemon> box, int seconds, const std::string& name = "Nico") {
        SaveContents s;
        s.trainer.name = name; s.trainer.tid = TID; s.trainer.sid = SID;
        s.trainer.playTime = {seconds / 3600, seconds / 60 % 60, seconds % 60};
        s.party = std::move(party);
        s.boxes.resize(18);
        for (size_t i = 0; i < box.size(); i++)
            s.boxes[0].mons[i] = box[i];
        return makeSnapshot(s);
    };
    auto fate = [](const RunTracker& t, const Pokemon& m) {
        const RunState* r = t.state();
        auto it = r ? r->mons.find(m.key()) : decltype(r->mons.end()){};
        return r && it != r->mons.end() ? std::string(fateName(it->second.fate)) : std::string("unbekannt");
    };
    const Pokemon starter = mon(1, 390, 16);   // Fangort 16 Route 201, Lv 5 → Starter
    const Pokemon bidiza = mon(2, 399), staralili = mon(3, 396, 205);
    Pokemon bidizaKo = bidiza;
    bidizaKo.hp = 0;
    int64_t now = 1000;

    {
        RunTracker t;
        t.setStorageDir(storage);
        auto ev = t.update(snap({starter, bidiza}, {}, 3600), now);
        expect(types(ev) == "start" && t.state()->mons.size() == 2
                   && t.state()->mons.at(starter.key()).origin == MonOrigin::Starter,
               "Neuer Run: Grundstand ohne Fang-Meldungen, Starter erkannt (" + types(ev) + ")");
        ev = t.update(snap({starter, bidiza, staralili}, {}, 3700), now);
        expect(types(ev) == "catch" && ev[0].met == 205 && ev[0].ball == 4, "Fang mit Ort und Ball (" + types(ev) + ")");
        RunSnapshot koSnap = snap({starter, bidizaKo, staralili}, {}, 3800);
        koSnap.map = 391;   // Route 219
        ev = t.update(koSnap, now);
        expect(types(ev) == "death" && fate(t, bidiza) == "dead", "K.O. = sofort tot (" + types(ev) + ")");
        expect(ev.size() == 1 && ev[0].map == 391 && t.state()->mons.at(bidiza.key()).deathMap == 391
                   && describeEntry(ev[0], data).find("auf Route 219") != std::string::npos,
               "Tod mit Ort: " + (ev.empty() ? std::string() : describeEntry(ev[0], data)));
        {
            RunState back;
            const bool ok = runFromJson(runToJson(*t.state()), back);
            expect(ok && back.mons.at(bidiza.key()).deathMap == 391 && back.mons.at(starter.key()).deathMap == -1,
                   "Sterbeort übersteht Speichern/Laden");
        }
        ev = t.update(snap({starter, bidiza, staralili}, {}, 3900), now);
        expect(ev.empty() && fate(t, bidiza) == "dead", "Pokémon-Center: bleibt tot");
        expect(t.flush(), "Run gespeichert");
    }
    {
        // Neustart der App: Run wird geladen, Tote bleiben tot; Fang während die App aus war wird nachgetragen
        RunTracker t;
        t.setStorageDir(storage);
        auto ev = t.update(snap({starter, bidiza, staralili}, {}, 3900), now);
        expect(ev.empty() && fate(t, bidiza) == "dead" && t.state()->log.size() == 3, "Neustart: Run geladen, Bidiza weiter tot");
        const Pokemon zurrokex = mon(4, 41, 206);
        ev = t.update(snap({starter, bidiza, staralili, zurrokex}, {}, 4500), now);
        expect(types(ev) == "catch", "Fang zwischen zwei Sitzungen wird nachgetragen (" + types(ev) + ")");

        // PC: Staralili kurz am Cursor (in keiner Box) → nicht weg, beim Ablegen kein neuer Fang
        ev = t.update(snap({starter, bidiza, zurrokex}, {}, 4510), now);
        auto ev2 = t.tick(4530, now);
        ev = t.update(snap({starter, bidiza, zurrokex}, {staralili}, 4535), now);
        expect(ev.empty() && ev2.empty() && fate(t, staralili) == "alive", "PC-Cursor: kurz weg, wieder da – kein Verlust, kein neuer Fang");

        // Freilassen: nach 30 s Spielzeit weg
        ev = t.update(snap({starter, bidiza, zurrokex}, {}, 4600), now);
        ev2 = t.tick(4629, now);
        auto ev3 = t.tick(4631, now);
        expect(ev.empty() && ev2.empty() && types(ev3) == "gone" && fate(t, staralili) == "gone",
               "Freigelassen: nach 30 s Spielzeit verschwunden (" + types(ev3) + ")");

        // Savestate (Spielzeit zurück): keine Ereignisse, Bidiza bleibt tot, Staralili wieder da
        ev = t.update(snap({starter, bidiza, staralili}, {}, 3800), now);
        expect(types(ev) == "rewind" && fate(t, bidiza) == "dead" && fate(t, staralili) == "alive",
               "Savestate: Rückblick erkannt, Tote bleiben tot (" + types(ev) + ")");

        expect(t.revive(bidiza.key(), now) && fate(t, bidiza) == "alive" && t.state()->log.back().type == "revive",
               "Tod von Hand zurückgenommen");
        expect(!t.revive(starter.key(), now), "… lebende kann man nicht zurücknehmen");

        // Von Hand als tot markieren (Tote aus der Zeit vor der App, Grundstand hält sie für lebendig)
        expect(t.markDead(staralili.key(), now) && fate(t, staralili) == "dead" && t.state()->log.back().type == "death"
                   && t.state()->log.back().from == 1
                   && describeEntry(t.state()->log.back(), data).find("von Hand") != std::string::npos,
               "Von Hand als tot markiert: Eintrag „death“, „von Hand markiert“");
        expect(!t.markDead(staralili.key(), now) && !t.markDead("gibt-es-nicht", now),
               "… schon tote oder unbekannte kann man nicht nochmal markieren");
        {
            // Speichern und wie nach einem App-Neustart neu laden (Protokoll steht in der .events.jsonl)
            expect(t.flush(), "… gespeichert");
            RunTracker again;
            again.setStorageDir(storage);
            again.update(snap({starter, bidiza, staralili}, {}, 3800), now);
            const RunState* r = again.state();
            const bool ok = r && r->mons.count(staralili.key()) && r->mons.at(staralili.key()).fate == MonFate::Dead
                            && r->mons.at(staralili.key()).deathLevel == staralili.level && !r->log.empty()
                            && r->log.back().type == "death" && r->log.back().from == 1;
            expect(ok, "… übersteht Speichern/Laden (Tod mit Level, Eintrag „von Hand“)");
        }
        ev = t.update(snap({starter, bidiza, staralili}, {}, 3805), now);
        expect(ev.empty() && fate(t, staralili) == "dead", "… bleibt tot, auch wenn es im Spiel lebt");
        expect(t.revive(staralili.key(), now) && fate(t, staralili) == "alive", "… und lässt sich zurücknehmen");

        // Soul Link (Tod = Tod, 08.12.2026): stirbt mit, weil der Partner gestorben ist
        expect(t.markDead(staralili.key(), now, "abc-1-2") && fate(t, staralili) == "dead"
                   && t.state()->mons.at(staralili.key()).linkPartner == "abc-1-2" && t.state()->log.back().from == 2
                   && describeEntry(t.state()->log.back(), data).find("Soul Link") != std::string::npos,
               "Soul-Link-Tod: Eintrag „death“ from 2, Partner gemerkt");
        expect(t.revive(staralili.key(), now, 2) && fate(t, staralili) == "alive" && t.state()->log.back().from == 2
                   && t.state()->mons.at(staralili.key()).linkPartner.empty()
                   && t.state()->mons.at(staralili.key()).linkSpared.empty(),
               "… Partner lebt wieder → automatisch zurück (from 2), nicht verschont");
        t.markDead(staralili.key(), now, "abc-1-2");
        expect(t.revive(staralili.key(), now) && t.state()->mons.at(staralili.key()).linkSpared == "abc-1-2",
               "… von Hand zurückgenommen → derselbe Partner tötet es nicht nochmal (linkSpared)");
        t.markDead(staralili.key(), now, "def-3-4");
        {
            expect(t.flush(), "… gespeichert");
            RunTracker again;
            again.setStorageDir(storage);
            again.update(snap({starter, bidiza, staralili}, {}, 3805), now);
            const RunState* r = again.state();
            expect(r && r->mons.at(staralili.key()).linkPartner == "def-3-4" && r->mons.at(staralili.key()).linkSpared == "abc-1-2",
                   "… Soul-Link-Partner und Verschont übersteht Speichern/Laden");
        }
        t.revive(staralili.key(), now);

        // Anderer Spielstand: eigener Run; zurück → alter Run mit allem
        ev = t.update(snap({mon(10, 387)}, {}, 100, "Kai"), now);
        expect(types(ev) == "start" && t.state()->name == "Kai", "Anderer Trainer: neuer Run (" + types(ev) + ")");
        ev = t.update(snap({starter, bidiza, staralili}, {}, 3810), now);
        expect(t.state()->name == "Nico" && fate(t, bidiza) == "alive" && ev.empty(), "Zurück zum ersten Trainer: Run unverändert");
        t.flush();
    }
    {
        // Totes Pokémon freilassen (Nicos Test: Vulnona): Eintrag „gone, war tot“, bleibt tot
        RunTracker t;
        t.update(snap({starter, bidiza}, {}, 1000), now);
        t.update(snap({starter, bidizaKo}, {}, 1010), now);
        t.update(snap({starter}, {}, 1020), now);
        const auto ev = t.tick(1051, now);
        expect(types(ev) == "gone" && ev[0].from == 1 && fate(t, bidiza) == "dead"
                   && describeEntry(ev[0], data).find("war tot") != std::string::npos,
               "Totes Pokémon freigelassen: „Verschwunden … – war tot“, bleibt tot (" + types(ev) + ")");
    }
    expect(fs::exists(tmp / "Nico-13706-52857.json") && fs::exists(tmp / "Nico-13706-52857.events.jsonl")
               && fs::exists(tmp / "Kai-13706-52857.json"),
           "Dateien: <Name>-<TID>-<SID>.json + .events.jsonl");

    if (dir)
    {
        // Nicos Kampf-Dumps: Vulnona stirbt beim Übergang zu kampf-start und bleibt tot
        fs::remove_all(tmp, ec);
        RunTracker t;
        t.setStorageDir(storage);
        Locator loc(PT);
        uint64_t frame = 0;
        std::string log;
        for (const char* name : {"IMKAMPF", "kampf-besiegt", "kampf-start", "kampf-schaden", "nach-kampf", "nach-kampf-spaeter"})
        {
            const std::vector<uint8_t> ram = readFile((std::string(dir) + "/" + name + ".bin").c_str());
            loc.update(ram.data(), ram.size(), ++frame);
            loc.update(ram.data(), ram.size(), ++frame);
            if (const auto s = loc.save())
                for (const RunLogEntry& e : t.update(makeSnapshot(readLive(data, *s)), now))
                    log += "          " + std::string(name) + ": " + describeEntry(e, data) + "\n";
        }
        std::cout << log;
        int dead = 0, deadOn201 = 0;
        for (const auto& [id, m] : t.state()->mons)
        {
            dead += m.fate == MonFate::Dead;
            deadOn201 += m.fate == MonFate::Dead && m.deathMap == 342;
        }
        expect(dead == 1 && t.state()->countFate(MonFate::Gone) == 0, "Kampf-Dumps: genau ein Toter (Vulnona), niemand verschwunden");
        expect(deadOn201 == 1, "Kampf-Dumps: Vulnona starb auf Route 201 (Karte 342)");
    }
    {
        // Falsch entwickelt (Nico 13.12.2026): Evoli entwickelt sich zu Flamara, das man schon hat → sofort tot;
        // Staralili → Staravia ist in Ordnung. Ohne Speicher-Ordner (nur im Speicher).
        RunTracker t;
        const Pokemon flamara = mon(0x601, 136, 206), evoli = mon(0x602, 133, 207), star = mon(0x603, 396, 205);
        auto ev = t.update(snap({starter, flamara, evoli, star}, {}, 7200), now, &data);
        Pokemon evoFlamara = evoli, staravia = star;
        evoFlamara.species = 136;
        staravia.species = 397;
        RunSnapshot s2 = snap({starter, flamara, evoFlamara, staravia}, {}, 7300);
        s2.map = 391;   // Route 219
        ev = t.update(s2, now, &data);
        const RunMon* dead = t.state() ? &t.state()->mons.at(evoli.key()) : nullptr;
        expect(types(ev) == "evolve,evolve,death" && fate(t, evoli) == "dead" && fate(t, star) == "alive" && ev.back().from == 3
                   && ev.back().id == evoli.key() && dead && dead->wrongEvo.rfind("Dupe", 0) == 0 && dead->deathSpecies == 136
                   && dead->deathMap == 391,
               "Evoli → Flamara (schon da): sofort tot, Staravia lebt (" + types(ev) + ", " + (dead ? dead->wrongEvo : "") + ")");
        expect(!ev.empty() && describeEntry(ev.back(), data).find("falsch entwickelt") != std::string::npos,
               "Log: " + (ev.empty() ? std::string() : describeEntry(ev.back(), data)));
        expect(dead && !ev.empty() && ev.back().note == dead->wrongEvoText
                   && dead->wrongEvoText.rfind("Evoli hat sich zu Flamara entwickelt – Flamara war schon gesperrt. Dupe – du hast schon Flamara", 0) == 0,
               "Erklärung am Pokémon und im Protokoll: " + (dead ? dead->wrongEvoText : std::string()));
        {
            const views::json log = views::runLog(data, t.state());
            expect(!log.empty() && log.back().value("detail", "") == dead->wrongEvoText, "Verlauf zeigt die Erklärung (detail)");
        }
        {
            RunState back;
            const bool ok = runFromJson(runToJson(*t.state()), back);
            expect(ok && back.mons.at(evoli.key()).wrongEvo == dead->wrongEvo && back.mons.at(evoli.key()).wrongEvoText == dead->wrongEvoText,
                   "Grund und Erklärung überstehen Speichern/Laden");
        }
        {
            // Protokoll-Zeile (…events.jsonl) mit Erklärung hin und zurück – über einen gespeicherten Run
            RunTracker saved;
            const fs::path dir2 = tmp / "wrongevo";
            saved.setStorageDir(dir2.u8string());
            saved.update(snap({starter, flamara, evoli}, {}, 7200), now, &data);
            saved.update(snap({starter, flamara, evoFlamara}, {}, 7300), now, &data);
            saved.flush();
            RunTracker again;
            again.setStorageDir(dir2.u8string());
            again.update(snap({starter, flamara, evoFlamara}, {}, 7300), now, &data);
            const RunState* rs = again.state();
            expect(rs && !rs->log.empty() && rs->log.back().type == "death" && rs->log.back().from == 3 && !rs->log.back().note.empty(),
                   "Erklärung im Protokoll übersteht Neustart (" + (rs && !rs->log.empty() ? rs->log.back().note : std::string()) + ")");
        }
        const views::json sum = views::runSummary(data, t.state(), nullptr);
        expect(sum["dead"][evoli.key()]["wrongEvo"] == dead->wrongEvo, "Team-Seite bekommt den Grund (runSummary.dead.wrongEvo)");
        expect(t.revive(evoli.key(), now) && fate(t, evoli) == "alive" && t.state()->mons.at(evoli.key()).wrongEvo.empty(),
               "Von Hand zurückgenommen → lebt, Grund weg");
        ev = t.update(snap({starter, flamara, evoFlamara, staravia}, {}, 7400), now, &data);
        expect(ev.empty() && fate(t, evoli) == "alive", "Danach stirbt es nicht noch einmal (keine neue Entwicklung)");
        RunTracker plain;   // ohne Spieldaten (alte Aufrufer): keine Prüfung
        plain.update(snap({starter, flamara, evoli}, {}, 7200), now);
        ev = plain.update(snap({starter, flamara, evoFlamara}, {}, 7300), now);
        expect(types(ev) == "evolve" && fate(plain, evoli) == "alive", "Ohne Spieldaten keine Prüfung");
    }
    fs::remove_all(tmp, ec);
    std::cout << (fails ? std::to_string(fails) + " FEHLER\n" : "Alles ok\n");
    return fails ? 1 : 0;
}

// Erstbegegnungen und gesperrte Familien (encounters.h, Regeln CLAUDE.md 10.1) an einem ausgedachten Run.
// Mit Fixtures zusätzlich: Urteil über den laufenden Kampf aus Nicos Kampf-Dump.
static int checkEncounterRules(const GameData& data, const char* dir)
{
    int fails = 0;
    auto expect = [&](bool ok, const std::string& what) {
        std::cout << (ok ? "  ok      " : "  FEHLER  ") << what << "\n";
        fails += !ok;
    };
    // Familien aus den Daten
    const Families fams(data);
    auto famOf = [&](int s) { return fams.of(s); };
    expect(famOf(280) && famOf(280) == famOf(475) && famOf(280)->branched && famOf(280)->ends.size() == 2,
           "Trasla–Galagladi eine verzweigte Familie mit 2 Endstufen");
    expect(famOf(133) && famOf(133)->eevee && famOf(133)->ends.size() == 7, "Evoli: 7 Entwicklungen");
    expect(famOf(236) && famOf(236)->ends.size() == 3, "Rabauz: 3 Endstufen");
    expect(famOf(396) && !famOf(396)->branched && famOf(396)->members.size() == 3, "Staralili: 3 Stufen, unverzweigt");
    expect(famOf(25) == famOf(172) && famOf(25) == famOf(26), "Pichu, Pikachu, Raichu eine Familie");

    const int TID = 13706, SID = 52857;
    auto id = [&](uint32_t pid) {
        char b[48];
        std::snprintf(b, sizeof b, "%x-%d-%d", pid, TID, SID);
        return std::string(b);
    };
    RunState run;
    run.name = "Nico"; run.tid = TID; run.sid = SID;
    long long t = 100;
    auto enc = [&](int loc, int species, const std::string& result, const std::string& kind = "wild", bool shiny = false, uint32_t pid = 0) {
        RunEncounter e;
        e.playTime = t++;
        e.loc = loc;
        e.kind = kind;
        e.result = result;
        e.foes.push_back({id(pid ? pid : uint32_t(0x10000 + run.encounters.size())), species, 0, 5, shiny});
        run.encounters.push_back(e);
        return e.foes[0].id;
    };
    auto got = [&](const std::string& key, int species, MonOrigin origin = MonOrigin::Catch, int met = 0) {
        RunMon m;
        m.id = key; m.species = m.firstSpecies = species; m.level = 5; m.origin = origin; m.met = met;
        m.firstSeenPlayTime = t++;
        run.mons[key] = m;
    };
    auto die = [&](const std::string& key) {
        RunMon& m = run.mons[key];
        m.fate = MonFate::Dead; m.deathPlayTime = t++; m.deathSpecies = m.species; m.deathLevel = m.level;
    };
    auto routeIdx = [&](const std::string& name) {
        for (size_t i = 0; i < data.routes.size(); i++) if (data.routes[i].name == name) return int(i);
        return -1;
    };

    got(id(1), 390, MonOrigin::Starter, 16);                     // Starter Panflam
    enc(16, 396, "fled");                                         // Route 201: Staralili geflohen → verpasst
    enc(16, 399, "captured");                                     // Route 201: danach egal
    enc(17, 399, "win", "double");                                // Route 202: Doppelkampf zählt nicht
    const std::string bidiza = enc(17, 399, "captured");          // Route 202: Bidiza gefangen
    got(bidiza, 399);
    enc(18, 400, "win");                                          // Route 203: Bidifas = Dupe von Bidiza → Reroll
    const std::string zubat = enc(18, 41, "captured");            // Route 203: Zubat zählt, gefangen
    got(zubat, 41);
    die(zubat);                                                   // Zubat stirbt → Familie weg
    enc(50, 480, "captured", "static");                           // Kraterberg: Static zählt nicht
    // Verzweigt: Trasla gefangen (Route 204), lebt → Gardevoir Dupe; stirbt → Trasla/Kirlia weg, eine Endstufe frei
    const std::string trasla = enc(19, 280, "captured");
    got(trasla, 280);
    EncounterEval mid = evaluateEncounters(data, run);
    expect(mid.blocked.count(282) && mid.blocked.at(282).rfind("Dupe", 0) == 0, "Trasla lebt → Gardevoir ist Dupe");
    die(trasla);
    mid = evaluateEncounters(data, run);
    expect(mid.blocked.count(280) && mid.blocked.count(281) && !mid.blocked.count(282) && !mid.blocked.count(475),
           "Trasla tot → Trasla/Kirlia gesperrt, Gardevoir und Galagladi frei");
    const std::string gardevoir = enc(20, 282, "captured");       // Route 205: Gardevoir genommen
    got(gardevoir, 282);
    // Rabauz tot → zwei von drei Endstufen frei
    const std::string rabauz = enc(21, 236, "captured");          // Route 206
    got(rabauz, 236);
    die(rabauz);
    const std::string kapoera = enc(22, 237, "captured");         // Route 207: Kapoera
    got(kapoera, 237);
    // Evoli verpasst (Route 208) → Glücksrad
    enc(23, 133, "fled");
    // Flamara gefangen (Route 209)
    const std::string flamara = enc(24, 136, "captured");
    got(flamara, 136);
    // Shiny (Nico 10.12.): als erste Begegnung zählt es – normaler Fang, sperrt die Familie (Dupe); auch aus einer
    // gesperrten Familie. Später auf einem erledigten Ort gefangen: frei, sperrt nichts.
    const std::string sheinux = enc(26, 403, "captured", "wild", true);   // Route 211: Shiny Sheinux
    got(sheinux, 403);
    const std::string bidifasShiny = enc(27, 400, "captured", "wild", true);   // Route 212: Shiny Bidifas (Bidiza = Dupe)
    got(bidifasShiny, 400);
    const std::string geckarbor = enc(17, 252, "captured", "wild", true);  // Route 202 (erledigt): Shiny Geckarbor
    got(geckarbor, 252);
    // Vor der App gefangen (Grundstand) mit Fangort Route 210 → Ort gilt als erledigt
    got(id(99), 63, MonOrigin::Baseline, 25);                     // Abra, Fangort Route 210

    const EncounterEval ev = evaluateEncounters(data, run);
    auto state = [&](const std::string& name) {
        const int r = routeIdx(name);
        return r < 0 ? std::string("?") : ev.routes[size_t(r)].state == RouteResult::Caught ? "gefangen"
             : ev.routes[size_t(r)].state == RouteResult::Missed ? "verpasst" : "offen";
    };
    auto route = [&](const std::string& name) -> const RouteResult& { return ev.routes[size_t(routeIdx(name))]; };
    expect(state("Route 201") == "verpasst" && route("Route 201").later == 1, "Route 201: verpasst, danach eine egal");
    expect(ev.blocked.count(396) && ev.blocked.count(397) && ev.blocked.count(398)
               && ev.blocked.at(398) == "Verpasst auf Route 201",
           "Staralili-Familie gesperrt (Verpasst auf Route 201)");
    expect(state("Route 202") == "gefangen" && route("Route 202").skipped.size() == 1
               && route("Route 202").skipped[0].why == "Doppelkampf" && route("Route 202").monId == bidiza,
           "Route 202: Doppelkampf übersprungen, Bidiza gefangen");
    expect(state("Route 203") == "gefangen" && route("Route 203").skipped.size() == 1
               && route("Route 203").skipped[0].why.find("Dupe") != std::string::npos,
           "Route 203: Dupe übersprungen, Zubat zählt (" + state("Route 203") + ", "
               + std::to_string(route("Route 203").skipped.size()) + " übersprungen: "
               + (route("Route 203").skipped.empty() ? std::string() : route("Route 203").skipped[0].why) + ")");
    expect(ev.blocked.count(41) && ev.blocked.at(41).rfind("Tod", 0) == 0 && ev.blocked.count(169),
           "Zubat tot → Familie gesperrt (auch Iksbat): " + (ev.blocked.count(41) ? ev.blocked.at(41) : std::string()));
    expect(state("Kraterberg") == "offen" && route("Kraterberg").skipped.size() == 1, "Kraterberg: Static zählt nicht");
    expect(ev.blocked.count(475) && ev.blocked.count(282), "Gardevoir genommen → Galagladi gesperrt");
    expect(ev.blocked.count(236) && !ev.blocked.count(106) && !ev.blocked.count(107) && ev.blocked.count(237) == 1,
           "Rabauz tot, Kapoera genommen → Kicklee und Nockchan noch frei");
    int wheelHits = 0;
    for (int e : {134, 135, 136, 196, 197, 470, 471})
        wheelHits += ev.wheel.count(e);
    expect(state("Route 208") == "verpasst" && wheelHits == 1 && !ev.wheel.count(136), "Evoli verpasst → Glücksrad sperrt genau eine Entwicklung");
    expect(ev.blocked.count(136) && !ev.blocked.count(133), "Flamara gefangen → Flamara gesperrt, Evoli noch frei");
    expect(state("Route 210") == "gefangen" && route("Route 210").encounter < 0, "Route 210: vor der App gefangen (Fangort)");
    expect(state("Route 213") == "offen", "Route 213: offen");
    expect(state("Route 211") == "gefangen" && route("Route 211").encounter >= 0 && route("Route 211").monId == sheinux
               && ev.blocked.count(404) && ev.blocked.at(404).rfind("Dupe", 0) == 0,
           "Shiny als Erstbegegnung zählt (Route 211), Sheinux-Familie danach Dupe");
    expect(state("Route 212") == "gefangen" && route("Route 212").skipped.empty(), "Shiny aus gesperrter Familie zählt trotzdem (Route 212)");
    expect(route("Route 202").later >= 1 && !ev.blocked.count(252) && !ev.blocked.count(253),
           "Shiny auf erledigtem Ort gefangen: frei, Geckarbor-Familie nicht gesperrt");
    // Verlauf: verpasste Erstbegegnungen als eigener Eintrag, in Zeitreihenfolge
    {
        RunState withLog = run;
        RunLogEntry catchBidiza;
        catchBidiza.type = "catch"; catchBidiza.id = bidiza; catchBidiza.species = 399; catchBidiza.level = 5;
        catchBidiza.playTime = run.mons.at(bidiza).firstSeenPlayTime;
        withLog.log.push_back(catchBidiza);
        const views::json log = views::runLog(data, &withLog);
        std::vector<std::string> types;
        for (const auto& x : log) types.push_back(x["type"].get<std::string>());
        const bool order = log.size() == 3 && types[0] == "missed" && types[1] == "catch" && types[2] == "missed";
        expect(order && log[0]["sub"].get<std::string>().find("Route 201 · geflohen") != std::string::npos
                   && log[1]["sub"].get<std::string>().find("Erstbegegnung") != std::string::npos,
               "Verlauf: Verpasst (Route 201), Fang Bidiza mit „Erstbegegnung“, Verpasst (Route 208) – " + log.dump().substr(0, 120));
    }
    // Vor der App erledigt (Grundstand mit Fangort Route 221), danach ein Wildkampf dort verloren → zählt nicht, nichts gesperrt
    {
        RunState r2 = run;
        RunMon m;
        m.id = id(77); m.species = m.firstSpecies = 72; m.level = 30; m.origin = MonOrigin::Baseline; m.met = 36;
        r2.mons[m.id] = m;
        RunEncounter e;
        e.playTime = t + 10; e.loc = 36; e.kind = "wild"; e.result = "fled";
        e.foes.push_back({id(0x7777), 445, 0, 30, false});
        r2.encounters.push_back(e);
        const EncounterEval ev2 = evaluateEncounters(data, r2);
        const RouteResult& rr = ev2.routes[size_t(routeIdx("Route 221"))];
        expect(rr.state == RouteResult::Caught && rr.monId == m.id && rr.encounter < 0 && rr.later == 1 && !ev2.blocked.count(445),
               "Vor der App erledigt: späterer Wildkampf zählt nicht, Knakrack nicht gesperrt");
    }
    // Falsch entwickelt (Nico 13.12.2026: direkt tot) – gerechnet ohne das Pokémon selbst
    {
        auto withMon = [&](const std::string& key, int species, int now, MonOrigin origin) {
            RunState r = run;
            RunMon m;
            m.id = key; m.species = now; m.firstSpecies = species; m.level = 20; m.origin = origin;
            m.firstSeenPlayTime = t + 50;
            r.mons[key] = m;
            return r;
        };
        int openEvo = 0;
        for (int e : {134, 135, 196, 197, 470, 471})
            if (!ev.blocked.count(e)) { openEvo = e; break; }
        const int wheelEvo = ev.wheel.empty() ? 0 : ev.wheel.begin()->first;
        const std::string giftEvoli = id(0x5001);
        RunState r = withMon(giftEvoli, 133, 136, MonOrigin::Gift);
        r.mons[flamara].nick = "FLAMMY";
        r.mons[flamara].met = 24;   // Route 209
        const WrongEvolution w1 = wrongEvolution(data, r, giftEvoli, 133, 136);
        expect(w1.why.rfind("Dupe", 0) == 0 && w1.text == "Evoli hat sich zu Flamara entwickelt – Flamara war schon gesperrt. "
                                                          "Dupe – du hast schon Flamara „FLAMMY“ (gefangen auf Route 209).",
               "Evoli → Flamara (Flamara schon da): " + w1.text);
        const WrongEvolution w2 = wheelEvo ? wrongEvolution(data, r, giftEvoli, 133, wheelEvo) : WrongEvolution();
        expect(w2.why.rfind("Glücksrad", 0) == 0 && w2.text.find("Vom Glücksrad gesperrt – Erstbegegnung Evoli auf Route 208 verpasst.") != std::string::npos,
               "Evoli → vom Glücksrad gesperrte Entwicklung: " + w2.text);
        expect(openEvo && wrongEvolution(data, r, giftEvoli, 133, openEvo).why.empty(), "Evoli → offene Entwicklung: in Ordnung");
        {
            RunState rd = r;   // Flamara ist gestorben → Evoli → Flamara: falsch, wegen des Todes
            RunMon& fm = rd.mons[flamara];
            fm.fate = MonFate::Dead; fm.deathPlayTime = t + 40; fm.deathSpecies = 136; fm.deathLevel = 30;
            const WrongEvolution w = wrongEvolution(data, rd, giftEvoli, 133, 136);
            expect(w.text.find("Gesperrt, weil Flamara „FLAMMY“ (gefangen auf Route 209) gestorben ist.") != std::string::npos,
                   "Evoli → Flamara (Flamara tot): " + w.text);
        }
        const std::string eggStar = id(0x5002);
        expect(wrongEvolution(data, withMon(eggStar, 396, 397, MonOrigin::Egg), eggStar, 396, 397).why.empty(),
               "Ei-Staralili aus verpasster Familie → Staravia: in Ordnung (alte Art aus demselben Grund gesperrt)");
        const std::string eggRabauz = id(0x5003);
        const RunState rr = withMon(eggRabauz, 236, 237, MonOrigin::Egg);
        const WrongEvolution w3 = wrongEvolution(data, rr, eggRabauz, 236, 237);
        expect(w3.why.find("Kapoera") != std::string::npos && w3.text.find("Endstufe schon genommen: Kapoera") != std::string::npos,
               "Ei-Rabauz → Kapoera (Endstufe schon genommen): " + w3.text);
        expect(wrongEvolution(data, rr, eggRabauz, 236, 106).why.empty(), "Ei-Rabauz → Kicklee (noch frei): in Ordnung");
        expect(wrongEvolution(data, run, bidiza, 399, 400).why.empty(), "Bidiza → Bidifas: in Ordnung");
    }
    // Gleiches Ergebnis bei gleicher Eingabe (Glücksrad fest)
    const EncounterEval again = evaluateEncounters(data, run);
    expect(again.wheel == ev.wheel && again.blocked == ev.blocked, "Auswertung ist fest (Glücksrad gleich)");
    {
        RunState back;
        const bool ok = runFromJson(runToJson(run), back);
        expect(ok && back.encounters.size() == run.encounters.size() && evaluateEncounters(data, back).blocked == ev.blocked,
               "Begegnungen überstehen Speichern/Laden, gleiche Auswertung");
    }

    {
        const views::json page = views::routes(data, &run, nullptr, nullptr);
        const auto& rows = page["rows"];
        const views::json* r202 = nullptr;
        for (const auto& row : rows) if (row["name"] == "Route 202") r202 = &row;
        expect(page["hasRun"] == true && page["counts"]["missed"] == 2 && rows.size() == data.routes.size()
                   && r202 && (*r202)["state"] == "caught" && (*r202)["result"] == "gefangen" && (*r202)["mon"]["species"] == 399
                   && (*r202)["skipped"].size() == 1 && page["blocked"].size() == ev.groups.size() && page["blockedSpecies"] == ev.blocked.size() && page["battle"].is_null(),
               "Ansicht routes: Zählung, Route 202 mit Bidiza, gesperrte Arten (" + page["counts"].dump() + ")");
        // Sperren nach Art (Nico 10.12.: farblich unterscheiden), verpasst zuerst
        const auto& bc = page["blockedCounts"];
        // je Sperre eine Kachel mit Vertreter (Nico 10.12.): Zubat-Familie = eine Kachel Zubat (tot), Bidiza = Dupe
        auto group = [&](int rep) -> const BlockGroup* {
            for (const BlockGroup& g : ev.groups) if (g.rep == rep) return &g;
            return nullptr;
        };
        expect(group(41) && group(41)->covers == std::vector<int>{41, 42, 169} && blockKind(group(41)->why) == "dead"
                   && group(396) && group(396)->covers.size() == 3 && group(399) && group(399)->covers.size() == 2
                   && group(282) && group(282)->covers == std::vector<int>{282, 475},
               "Sperren als Gruppen: Zubat (tot) deckt Zubat/Golbat/Iksbat, Staralili (verpasst), Bidiza (Dupe), Gardevoir genommen = eine Kachel – "
                   + [&] { std::string t; for (const BlockGroup& g : ev.groups) t += std::to_string(g.rep) + ":" + std::to_string(g.covers.size()) + " "; return t; }());
        {
            RunState evolved = run;
            evolved.mons.at(bidiza).species = 400;   // Bidiza hat sich zu Bidifas entwickelt
            const EncounterEval e2 = evaluateEncounters(data, evolved);
            bool shownAsEvolved = false;
            for (const BlockGroup& g : e2.groups) shownAsEvolved = shownAsEvolved || (g.rep == 400 && g.why.rfind("Dupe", 0) == 0);
            expect(shownAsEvolved, "Dupe zeigt die Art, die das Pokémon gerade hat (Bidifas nach der Entwicklung)");
        }
        expect(bc["missed"] == 1 && bc["dead"].get<int>() >= 2 && bc["wheel"] == 1 && bc["dupe"].get<int>() > 0
                   && page["blocked"][0]["kind"] == "missed" && page["blocked"].back()["kind"] == "dupe",
               "Sperren nach Art: " + bc.dump());
        expect(blockKind("bei Kai: Tod: Zubat") == "dead" && blockKind("Glücksrad (Evoli tot)") == "wheel"
                   && blockKind("Andere Endstufe schon genommen") == "dupe" && blockKind("Verpasst auf Route 1") == "missed",
               "blockKind erkennt auch Partner-Gründe");
        // Kurze Liste: Ort davor + Ort, an dem man steht + die nächsten 3 offenen
        SaveContents at;
        at.map = 342;   // Route 201 (verpasst)
        const views::json p2 = views::routes(data, &run, &at, nullptr);
        std::vector<std::string> names;
        for (const auto& i : p2["near"]) names.push_back(p2["rows"][i.get<size_t>()]["name"].get<std::string>());
        std::string joined;
        for (const auto& nm : names) joined += (joined.empty() ? "" : ", ") + nm;
        expect(joined == "See der Wahrheit, Route 201, Route 202, Route 203" && p2["hereMarker"].is_null(),
               "Kurze Liste auf Route 201 (davor, hier, die nächsten 2): " + joined);
        // In Jubelstadt (Karte 3, keine wilden Pokémon): Route 202 · du bist hier · Route 203, Erzelingen-Tor
        SaveContents city;
        city.map = 3;
        const views::json p3 = views::routes(data, &run, &city, nullptr);
        std::string joined3;
        for (const auto& i : p3["near"]) joined3 += (joined3.empty() ? "" : ", ") + p3["rows"][i.get<size_t>()]["name"].get<std::string>();
        expect(joined3 == "Route 202, Route 203, Erzelingen-Tor" && p3["hereMarker"].is_object() && p3["hereMarker"]["name"] == "Jubelstadt"
                   && p3["rows"][p3["hereMarker"]["after"].get<size_t>()]["name"] == "Route 202",
               "In Jubelstadt: " + joined3 + " · Markierung " + p3["hereMarker"].dump());
    }

    if (dir)
    {
        const std::vector<uint8_t> ram = readFile((std::string(dir) + "/IMKAMPF.bin").c_str());
        const auto cands = pt::findBattles(ram.data(), ram.size(), pt::findParties(ram.data(), ram.size()));
        const LiveBattle* b = nullptr;
        for (const auto& c : cands) if (c.active) b = &c.battle;
        RunState empty;
        const BattleVerdict v1 = b ? judgeBattle(data, evaluateEncounters(data, empty), *b) : BattleVerdict();
        expect(v1.kind == BattleVerdict::Counts && v1.text == "Erstbegegnung Route 201 – zählt", "Kampf-Dump, leerer Run: " + v1.text);
        const BattleVerdict v2 = b ? judgeBattle(data, ev, *b) : BattleVerdict();
        expect(v2.kind == BattleVerdict::RouteDone, "Kampf-Dump, Route 201 erledigt: " + v2.text);
        // Soul Link: beim Partner gesperrt → hier auch (Knakrack-Familie: Kaumalat, Knarksel, Knakrack)
        const std::vector<BlockGroup> partner = {{443, "Dupe: Kaumalat", {443}}};
        const views::json page = b ? views::routes(data, &empty, nullptr, b, &partner, "Kai") : views::json();
        bool listed = false;
        for (const auto& x : page["blocked"]) listed = listed || (x["species"] == 443 && x["partner"] == true && x["why"] == "bei Kai: Dupe: Kaumalat");
        expect(listed, "Partner-Sperre steht in der Liste („bei Kai: …“)");
        // Fürs Urteil zählt die ganze Familie des Partners erst, wenn er sie meldet – hier nur Kaumalat gemeldet
        const std::vector<BlockGroup> partnerFamily = {{443, "Dupe: Kaumalat", {443, 444, 445}}};
        const views::json page2 = b ? views::routes(data, &empty, nullptr, b, &partnerFamily, "Kai") : views::json();
        expect(page2["battle"].is_object() && page2["battle"]["kind"] == "blocked" && page2["blocked"].size() == 1
                   && page2["blocked"][0]["covers"].size() == 2,
               "Kampf-Dump, Knakrack beim Partner gesperrt → „gesperrt – nächste zählt“: "
                   + (page2["battle"].is_object() ? page2["battle"]["text"].get<std::string>() : std::string("–")));
    }
    std::cout << (fails ? std::to_string(fails) + " FEHLER\n" : "Alles ok\n");
    return fails ? 1 : 0;
}

// Kämpfe (battle.h): Nicos Kampf-Dumps vom 03.12.2026 der Reihe nach – zwei Wildkämpfe auf Route 201 (der zweite
// endet mit Flucht, Ergebnis 5 im Rest der Struktur), dazu der Trainer-Dump (nur ein Rest, kein laufender Kampf).
static int checkBattles(const GameData& data, const char* dir)
{
    int fails = 0;
    auto expect = [&](bool ok, const std::string& what) {
        std::cout << (ok ? "  ok      " : "  FEHLER  ") << what << "\n";
        fails += !ok;
    };
    auto load = [&](const char* name) { return readFile((std::string(dir) + "/" + name + ".bin").c_str()); };
    auto scan = [&](const std::vector<uint8_t>& ram) { return pt::findBattles(ram.data(), ram.size(), pt::findParties(ram.data(), ram.size())); };
    auto activeCount = [](const std::vector<BattleCandidate>& c) { int n = 0; for (const auto& x : c) n += x.active; return n; };

    {
        const auto ram = load("IMKAMPF");
        const auto c = scan(ram);
        const BattleCandidate* a = nullptr;
        for (const auto& x : c) if (x.active) a = &x;
        expect(activeCount(c) == 1 && a && a->battle.address == 0x022A66CC && a->battle.type == 0 && a->battle.map == 342
                   && a->battle.label == 16 && a->battle.enemies.size() == 1 && a->battle.wild() && !a->battle.doubles(),
               "IMKAMPF: ein laufender Wildkampf bei 0x022A66CC, Route 201 (Karte 342, Ort 16), ein Gegner");
        if (a)
            std::cout << "          " << describeBattle(data, a->battle) << "\n";
        expect(a && encounterKind(a->battle) == "wild", "IMKAMPF: Art „wild“");
        const auto parties = pt::findParties(ram.data(), ram.size());
        const auto t0 = std::chrono::steady_clock::now();
        for (int i = 0; i < 20; i++)
            pt::findBattles(ram.data(), ram.size(), parties);
        const double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count() / 20;
        std::cout << "          Suche nach Kampf-Strukturen: " << ms << " ms\n";
        expect(ms < 15, "Suche schnell genug (< 15 ms; ohne Last ≈ 2 ms – BattleWatch sucht nur, wenn sich die Teams ändern)");
    }
    for (const char* name : {"test-phase1", "vor-trainer", "nach-kampf-spaeter"})
        expect(activeCount(scan(load(name))) == 0, std::string(name) + ": kein laufender Kampf");
    {
        const auto c = scan(load("nach-trainer"));
        bool rest = false;
        for (const auto& x : c)
            rest = rest || (!x.active && (x.battle.type & battle::TRAINER) && x.battle.trainers[1] == 360 && (x.rawResult & 7) == battle::Win);
        expect(activeCount(c) == 0 && rest, "nach-trainer: nur der Rest des Trainerkampfs (Trainer 360, gewonnen), läuft nicht");
    }
    {
        const auto c = scan(load("nach-kampf"));
        bool rest = false;
        for (const auto& x : c) rest = rest || (!x.active && (x.rawResult & 7) == battle::PlayerFled);
        expect(activeCount(c) == 0 && rest, "nach-kampf: Rest mit Ergebnis „geflohen“, läuft nicht mehr");
    }

    // Der Reihe nach durch BattleWatch (jeder Dump zweimal gelesen wie im Spiel: Beginn erst beim zweiten Mal)
    BattleWatch w(PT);
    std::vector<std::string> events;
    std::vector<std::shared_ptr<const LiveBattle>> ended;
    for (const char* name : {"test-phase1", "IMKAMPF", "kampf-besiegt", "kampf-start", "kampf-schaden", "nach-kampf", "nach-kampf-spaeter"})
    {
        const auto ram = load(name);
        const auto parties = pt::findParties(ram.data(), ram.size());
        for (int rep = 0; rep < 2; rep++)
            if (w.update(ram.data(), ram.size(), parties))
            {
                if (w.ended()) { events.push_back(std::string(name) + ":Ende"); ended.push_back(w.ended()); }
                if (w.current()) events.push_back(std::string(name) + ":Beginn");
            }
    }
    std::string seq;
    for (const auto& e : events) seq += (seq.empty() ? "" : ", ") + e;
    expect(seq == "IMKAMPF:Beginn, kampf-start:Ende, kampf-start:Beginn, nach-kampf:Ende",
           "Ablauf: Kampf 1 beginnt, wird von Kampf 2 abgelöst, Kampf 2 endet (" + seq + ")");
    expect(ended.size() == 2 && ended[0]->result == battle::Unknown && ended[1]->result == battle::PlayerFled
               && ended[0]->firstKey != ended[1]->firstKey,
           "Ergebnisse: Kampf 1 unbekannt (Struktur schon neu belegt), Kampf 2 geflohen");
    if (ended.size() == 2)
    {
        const auto e = encounterFromBattle(data, *ended[1], 1000);
        expect(e && e->kind == "wild" && e->loc == 16 && e->map == 342 && e->result == "fled" && e->foes.size() == 1
                   && e->foes[0].species > 0 && e->foes[0].level > 0,
               "Begegnung: wild, Route 201, geflohen – " + describeBattle(data, *ended[1]));
        // Wildes Pokémon trägt TID/SID des Spielers (Schlüssel = späterer Fang-Schlüssel)
        expect(e && e->foes[0].id.size() > 12 && e->foes[0].id.substr(e->foes[0].id.find('-')) == "-13706-52857",
               "Gegner-Schlüssel mit TID/SID des Spielers (" + (e ? e->foes[0].id : std::string()) + ")");
    }
    // Hängt der laufende Kampf kurz (Team halb verschlüsselt), endet er nicht sofort
    {
        BattleWatch h(PT);
        const auto on = load("kampf-start"), off = load("vor-trainer");
        const auto pOn = pt::findParties(on.data(), on.size()), pOff = pt::findParties(off.data(), off.size());
        h.update(on.data(), on.size(), pOn);
        h.update(on.data(), on.size(), pOn);
        bool endedEarly = false;
        for (int i = 0; i < 3; i++) endedEarly = h.update(off.data(), off.size(), pOff) || endedEarly;
        const bool stillOn = h.current() != nullptr;
        h.update(on.data(), on.size(), pOn);
        expect(!endedEarly && stillOn && h.current(), "Kurz nicht gefunden (3 Lesevorgänge) beendet den Kampf nicht");
        bool endedLater = false;
        for (int i = 0; i < 4; i++) endedLater = h.update(off.data(), off.size(), pOff) || endedLater;
        expect(endedLater && !h.current(), "Länger weg (4 Lesevorgänge) → Ende ohne Ergebnis");
    }
    // Run: Begegnung landet im Run und übersteht Speichern/Laden
    {
        RunTracker t;
        Locator loc(PT);
        const auto ram = load("nach-kampf");
        loc.update(ram.data(), ram.size(), 1);
        loc.update(ram.data(), ram.size(), 2);
        if (const auto s = loc.save())
            t.update(makeSnapshot(readLive(data, *s)), 1000);
        bool ok = false;
        if (ended.size() == 2)
            if (auto e = encounterFromBattle(data, *ended[1], 2000))
                ok = t.encounter(*e);
        RunState back;
        const bool loaded = t.state() && runFromJson(runToJson(*t.state()), back);
        expect(ok && loaded && back.encounters.size() == 1 && back.encounters[0].result == "fled" && back.encounters[0].loc == 16
                   && back.encounters[0].foes.size() == 1 && back.encounters[0].playTime > 0,
               "Run: Begegnung gespeichert und wieder geladen");
    }
    std::cout << (fails ? std::to_string(fails) + " FEHLER\n" : "Alles ok\n");
    return fails ? 1 : 0;
}

// Karten: Daten (Map-Header → Ortsname) und aktuelle Karte im Spielstand (General +0x1280) an Nicos Dumps und der .sav.
// Erwartete Orte von Hand aus den Dumps bestimmt (10.12.2026): Route 219 (Trainer-Dumps), Route 201 (Kampf-Dumps,
// Phase-1-Dump), Sandgemme (nach-kampf-spaeter – Übergang ohne Tür).
static int checkMaps(const GameData& data, const char* fixturesDir, const char* savFile)
{
    int fails = 0;
    auto expect = [&](bool ok, const std::string& what) {
        std::cout << (ok ? "  ok      " : "  FEHLER  ") << what << "\n";
        fails += !ok;
    };
    auto name = [&](int map) { const NamePair* n = data.mapLocation(map); return n ? n->de : std::string("–"); };
    expect(data.maps.size() == 593, "593 Karten in den Daten (" + std::to_string(data.maps.size()) + ")");
    expect(data.map(342) && data.map(342)->key == "route_201" && data.map(342)->loc == 16 && data.map(342)->wild
               && data.map(342)->type == MapInfo::Outdoors && name(342) == "Route 201",
           "Karte 342 = Route 201, draußen, wilde Pokémon");
    expect(data.map(418) && data.map(418)->type == MapInfo::Town && !data.map(418)->wild && name(418) == "Sandgemme",
           "Karte 418 = Sandgemme, Stadt");
    expect(!data.map(-1) && !data.map(593) && !data.mapLocation(4095), "Unbekannte Karten → nichts");

    // Ohne Ortsnamen (0 = „Mysteriöser Ort“) nur Sonderkarten (unknown_*, unused_*, Union-Raum …), nie mit wilden Pokémon
    int noName = 0, wildNoName = 0;
    for (const MapInfo& m : data.maps)
    {
        noName += m.loc == 0;
        wildNoName += m.loc == 0 && m.wild;
    }
    expect(wildNoName == 0 && noName < 40, "Jede Karte mit wilden Pokémon hat einen Ortsnamen (" + std::to_string(noName)
                                               + " Sonderkarten ohne)");

    if (fixturesDir)
    {
        const std::pair<const char*, int> want[] = {
            {"vor-trainer", 391}, {"nach-trainer", 391}, {"test-phase1", 342}, {"IMKAMPF", 342}, {"kampf-start", 342},
            {"kampf-besiegt", 342}, {"kampf-schaden", 342}, {"nach-kampf", 342}, {"nach-kampf-spaeter", 418},
        };
        for (const auto& [file, map] : want)
        {
            const std::vector<uint8_t> ram = readFile((std::string(fixturesDir) + "/" + file + ".bin").c_str());
            Locator loc(PT);
            loc.update(ram.data(), ram.size(), 1);
            loc.update(ram.data(), ram.size(), 2);
            const auto s = loc.save();
            const int got = s ? readPlayerLocation(s->general.data()).map : -2;
            const SaveContents c = s ? readSaveBlocks(data, s->general.data(), nullptr) : SaveContents();
            expect(got == map && c.map == map && makeSnapshot(c).map == map,
                   std::string(file) + ": Karte " + std::to_string(got) + " (" + name(got) + ")");
        }
        // Locator: reine Ortsänderung (Karte) gilt als neuer Stand – sonst käme ein Kartenwechsel erst mit der nächsten
        // anderen Änderung an
        std::vector<uint8_t> ram = readFile((std::string(fixturesDir) + "/vor-trainer.bin").c_str());
        Locator loc(PT);
        loc.watchGeneralBytes(watchedGeneralBytes(data));
        loc.update(ram.data(), ram.size(), 1);
        loc.update(ram.data(), ram.size(), 2);
        const auto before = loc.save();
        const size_t at = before ? (before->address & 0x3FFFFF) + pt::PLAYER_LOCATION : 0;
        bool newState = false;
        if (before)
        {
            ram[at] = 0x54;   // 391 → 340 (anderer Ort), x/z bleiben
            ram[at + 1] = 0x01;
            for (uint64_t f = 3; f < 7; f++)
                newState = loc.update(ram.data(), ram.size(), f) || newState;
        }
        const auto after = loc.save();
        expect(before && after && newState && readPlayerLocation(after->general.data()).map == 340,
               "Locator meldet einen reinen Kartenwechsel als neuen Stand");
        // x/z allein (jeder Schritt) dagegen nicht
        if (after)
        {
            ram[at + 8] ^= 1;
            bool moved = false;
            for (uint64_t f = 7; f < 11; f++)
                moved = loc.update(ram.data(), ram.size(), f) || moved;
            expect(!moved, "Ein Schritt (nur x/z) ist kein neuer Stand");
        }
    }
    if (savFile)
    {
        const std::vector<uint8_t> file = readFile(savFile);
        const auto blocks = findSaveFileBlocks(file.data(), file.size());
        const PlayerLocation l = blocks ? readPlayerLocation(file.data() + blocks->general) : PlayerLocation();
        expect(l.map >= 0 && data.mapLocation(l.map), std::string(".sav: Karte ") + std::to_string(l.map) + " (" + name(l.map)
                   + "), x " + std::to_string(l.x) + ", z " + std::to_string(l.z));
    }
    std::cout << (fails ? std::to_string(fails) + " FEHLER\n" : "Alles ok\n");
    return fails ? 1 : 0;
}

// Story-Kämpfe (Run-Seite): Daten vollständig, Fortschritt über die Orden bzw. die Story-Marker, nächster Level-Cap;
// mit .sav (Testspiel) und Fixture-Ordner zusätzlich echte Spielstände
static int checkFights(const GameData& data, const char* savFile, const char* fixturesDir)
{
    int fails = 0;
    auto expect = [&](bool ok, const std::string& what) {
        std::cout << (ok ? "  ok      " : "  FEHLER  ") << what << "\n";
        fails += !ok;
    };
    int gyms = 0, caps = 0;
    for (const Fight& f : data.fights)
    {
        gyms += f.badge >= 0;
        caps += f.cap >= 0;
    }
    expect(data.fights.size() == 28, "28 Story-Kämpfe (" + std::to_string(data.fights.size()) + ")");
    expect(gyms == 8 && caps == int(data.levelCaps.size()), "8 Arenen mit Orden, jeder Level-Cap genau einem Kampf zugeordnet");

    auto badges = [](std::initializer_list<int> bits) {
        std::array<bool, 8> b{};
        for (int bit : bits)
            b[size_t(bit)] = true;
        return b;
    };
    auto nextKey = [&](const std::vector<bool>& done) {
        const int next = nextFight(done);
        return next < int(data.fights.size()) ? data.fights[size_t(next)].key : std::string("(alle)");
    };
    auto capOf = [&](const std::vector<bool>& done) {
        const LevelCap* c = capFrom(data, nextFight(done));
        return c ? c->cap : 0;
    };
    auto check = [&](std::array<bool, 8> b, const std::string& key, int cap, const std::string& what) {
        const std::vector<bool> done = fightsDoneByBadges(data, b, false);
        expect(nextKey(done) == key && capOf(done) == cap, what + ": nächster " + nextKey(done) + ", Cap " + std::to_string(capOf(done)));
    };
    // Nur Orden (ohne Spielstand, z. B. Run ohne laufendes Spiel)
    check(badges({}), "RIVAL_ROUTE_201", 14, "Nur Orden – ohne Orden");
    check(badges({0}), "COMMANDER_MARS_VALLEY_WINDWORKS", 22, "Nur Orden – Kohleorden");
    check(badges({0, 1, 4}), "RIVAL_ROUTE_209", 32, "Nur Orden – drei Orden (Veit, Silvana, Lamina)");
    check(badges({0, 1, 2, 3, 4, 5, 6, 7}), "RIVAL_POKEMON_LEAGUE", 53, "Nur Orden – alle 8 → Rivale an der Liga");
    {
        const std::vector<bool> done = fightsDoneByBadges(data, badges({0, 1, 2, 3, 4, 5, 6, 7}), true);
        expect(nextKey(done) == "(alle)" && capOf(done) == 0, "Champ-Titel: alle Kämpfe geschafft, kein Cap mehr");
    }
    bool same = true;
    const int order[8] = {0, 1, 4, 2, 3, 5, 6, 7};
    std::array<bool, 8> b{};
    for (int n = 0; n <= 8; n++)
    {
        same = same && capOf(fightsDoneByBadges(data, b, false)) == data.levelCaps[size_t(n)].cap;
        if (n < 8)
            b[size_t(order[n])] = true;
    }
    expect(same, "Nur Orden – Cap nach 0 … 8 Orden = levelCaps[Anzahl Orden] (wie bisher)");

    // Story-Marker (CLAUDE.md 8.4): jeder Kampf hat einen, Nummern wie dort ermittelt
    auto fightAt = [&](const std::string& key) -> const Fight* {
        for (const Fight& f : data.fights)
            if (f.key == key)
                return &f;
        return nullptr;
    };
    auto marker = [&](const std::string& key, StoryMarker::Kind kind, int id, int min) {
        const Fight* f = fightAt(key);
        return f && f->done.kind == kind && f->done.id == id && (kind != StoryMarker::Var || f->done.min == min);
    };
    bool allMarked = true;
    for (const Fight& f : data.fights)
        allMarked = allMarked && f.done.kind != StoryMarker::None && (f.badge < 0 || f.done.kind == StoryMarker::Badge);
    expect(allMarked, "Jeder Kampf hat einen Marker (Arenen: Orden)");
    expect(marker("RIVAL_ROUTE_201", StoryMarker::Party, 0, 1) && marker("RIVAL_ROUTE_203", StoryMarker::Var, 0x4088, 1)
               && marker("COMMANDER_JUPITER_TEAM_GALACTIC_ETERNA_BUILDING", StoryMarker::Flag, 129, 1)
               && marker("GALACTIC_BOSS_CYRUS_GALACTIC_HQ", StoryMarker::Var, 0x40D6, 1)
               && marker("COMMANDER_JUPITER_SPEAR_PILLAR", StoryMarker::Var, 0x4098, 2)
               && marker("COMMANDER_MARS_SPEAR_PILLAR", StoryMarker::Var, 0x4098, 2)
               && marker("RIVAL_POKEMON_LEAGUE", StoryMarker::Var, 0x40EF, 1)
               && marker("ELITE_FOUR_AARON", StoryMarker::Flag, 176, 1) && marker("CHAMPION_CYNTHIA", StoryMarker::Flag, 180, 1),
           "Marker-Nummern wie CLAUDE.md 8.4 (Stichprobe: Rivale 201/203, Jupiter, Zyrus, Speersäule, Liga, Top Vier, Cynthia)");

    // Testspiel-.sav: alle Marker erfüllt (auch ohne Champ-Titel); dann gezielt zurücksetzen
    if (savFile)
    {
        const std::vector<uint8_t> file = readFile(savFile);
        const auto blocks = findSaveFileBlocks(file.data(), file.size());
        expect(blocks.has_value(), std::string("Spielstand lesbar: ") + savFile);
        if (blocks)
        {
            const std::vector<uint8_t> base(file.begin() + long(blocks->general), file.begin() + long(blocks->general + pt::GENERAL_SIZE));
            TrainerInfo tr = readTrainer(data, base.data());
            const bool champ = tr.gameClear;
            tr.gameClear = false;
            auto doneWith = [&](const std::function<void(std::vector<uint8_t>&)>& edit, TrainerInfo t) {
                std::vector<uint8_t> g = base;
                edit(g);
                return readFightsDone(data, g.data(), t, g[pt::PARTY_COUNT]);
            };
            auto setVar = [](std::vector<uint8_t>& g, int nr, int v) {
                g[pt::VARS + size_t(nr - pt::VAR_FIRST) * 2] = uint8_t(v);
                g[pt::VARS + size_t(nr - pt::VAR_FIRST) * 2 + 1] = uint8_t(v >> 8);
            };
            auto clearFlag = [](std::vector<uint8_t>& g, int nr) { g[pt::FLAGS + size_t(nr / 8)] &= uint8_t(~(1 << (nr % 8))); };
            auto count = [](const std::vector<bool>& d) { return int(std::count(d.begin(), d.end(), true)); };
            auto scenario = [&](const std::string& what, const std::function<void(std::vector<uint8_t>&)>& edit,
                                const std::string& key, int cap, int doneCount) {
                const std::vector<bool> d = doneWith(edit, tr);
                expect(nextKey(d) == key && capOf(d) == cap && count(d) == doneCount,
                       what + ": nächster " + nextKey(d) + ", Cap " + std::to_string(capOf(d)) + ", geschafft "
                           + std::to_string(count(d)));
            };
            const auto none = [](std::vector<uint8_t>&) {};
            const int capCynthia = data.levelCaps.back().cap;

            expect(champ, "Testspiel hat den Champ-Titel");
            scenario("Testspiel ohne Champ-Titel – alle Marker erfüllt", none, "(alle)", 0, 28);
            {
                TrainerInfo t = tr;
                t.gameClear = true;
                const std::vector<bool> d = doneWith([&](std::vector<uint8_t>& g) { for (int f = 176; f <= 180; f++) clearFlag(g, f); }, t);
                expect(count(d) == 28, "Champ-Titel zählt, auch wenn die Top-Vier-Flags gelöscht sind");
            }
            scenario("Top-Vier-Flags gelöscht (Liga-Center betreten)",
                     [&](std::vector<uint8_t>& g) { for (int f = 176; f <= 180; f++) clearFlag(g, f); },
                     "ELITE_FOUR_AARON", 53, 23);
            scenario("… und Rivale an der Liga offen",
                     [&](std::vector<uint8_t>& g) { for (int f = 176; f <= 180; f++) clearFlag(g, f); setVar(g, 0x40EF, 0); },
                     "RIVAL_POKEMON_LEAGUE", 53, 22);
            scenario("Herbaro und Teresa besiegt",
                     [&](std::vector<uint8_t>& g) { for (int f = 178; f <= 180; f++) clearFlag(g, f); },
                     "ELITE_FOUR_FLINT", data.levelCaps[10].cap, 25);
            scenario("Nur Cynthia offen", [&](std::vector<uint8_t>& g) { clearFlag(g, 180); }, "CHAMPION_CYNTHIA", capCynthia, 27);
            scenario("Speersäule offen (ein Doppelkampf = zwei Einträge)",
                     [&](std::vector<uint8_t>& g) { setVar(g, 0x4098, 1); }, "COMMANDER_JUPITER_SPEAR_PILLAR",
                     data.levelCaps[7].cap, 26);
            scenario("Jupiter Ewigenau offen, Späteres geschafft (außer der Reihe)",
                     [&](std::vector<uint8_t>& g) { clearFlag(g, 129); }, "COMMANDER_JUPITER_TEAM_GALACTIC_ETERNA_BUILDING",
                     data.levelCaps[2].cap, 27);
            scenario("Kein Team → Rivale Route 201", [&](std::vector<uint8_t>& g) { g[pt::PARTY_COUNT] = 0; }, "RIVAL_ROUTE_201",
                     14, 27);
        }
    }

    // RAM-Dumps (Testspiel, Route-219-Trainer): Trainer-Flag, und der Locator meldet eine Marker-Änderung sofort
    if (fixturesDir)
    {
        auto liveGeneral = [&](const std::vector<uint8_t>& ram, Locator& loc) -> std::shared_ptr<const LiveSave> {
            loc.update(ram.data(), ram.size(), 1);
            loc.update(ram.data(), ram.size(), 2);
            return loc.save();
        };
        const std::vector<uint8_t> vor = readFile((std::string(fixturesDir) + "/vor-trainer.bin").c_str());
        const std::vector<uint8_t> nach = readFile((std::string(fixturesDir) + "/nach-trainer.bin").c_str());
        if (vor.empty() || nach.empty())
            expect(false, "fixtures/vor-trainer.bin und nach-trainer.bin lesbar");
        else
        {
            Locator la(PT), lb(PT);
            const auto a = liveGeneral(vor, la), bb = liveGeneral(nach, lb);
            expect(a && bb, "Spielstand in beiden Dumps gefunden");
            if (a && bb)
            {
                expect(!trainerDefeated(a->general.data(), 360) && trainerDefeated(bb->general.data(), 360),
                       "Trainer 360 (Schwimmreifen Mariel, Route 219): vorher nicht, nachher besiegt");
                TrainerInfo t = readTrainer(data, a->general.data());
                t.gameClear = false;
                expect(nextFight(readFightsDone(data, a->general.data(), t, a->general[pt::PARTY_COUNT])) == int(data.fights.size()),
                       "RAM-Dump: alle 28 Marker erfüllt (ohne Champ-Titel)");

                // Cynthia-Flag im RAM löschen: ohne Beobachtung kein neuer Stand, mit sofort (nach „zweimal gleich“)
                const size_t at = a->address - MAIN_RAM_BASE + pt::FLAGS + 180 / 8;
                std::vector<uint8_t> changed = vor;
                changed[at] &= uint8_t(~(1 << (180 % 8)));
                Locator plain(PT), watching(PT);
                watching.watchGeneralBytes(storyMarkerBytes(data));
                liveGeneral(vor, plain);
                liveGeneral(vor, watching);
                plain.update(changed.data(), changed.size(), 3);
                const bool plainNew = plain.update(changed.data(), changed.size(), 4);
                watching.update(changed.data(), changed.size(), 3);
                const bool watchNew = watching.update(changed.data(), changed.size(), 4);
                bool cynthiaOpen = false;
                if (auto s = watching.save())
                    cynthiaOpen = nextKey(readFightsDone(data, s->general.data(), t, s->general[pt::PARTY_COUNT])) == "CHAMPION_CYNTHIA";
                expect(!plainNew && watchNew && cynthiaOpen,
                       "Locator: Marker-Änderung allein → neuer Stand nur mit watchGeneralBytes (dann Cynthia offen)");
            }
        }
    }

    std::cout << (fails ? "FEHLER: " + std::to_string(fails) : std::string("Alles ok")) << "\n";
    return fails ? 1 : 0;
}

// ── Soul Link (Vergleich mit Hub SaveViewer/soul-link.js über tools/pokehub/check-soullink.mjs) ──
// Fälle: [{ A: [Eintrag], B: [Eintrag], pins: { Schlüssel: Partner | null | "x" }, op: { op, a, b, key } }]
// Eintrag: { key, own, status, order, met, eggMet, metLevel, metDate: [J,M,T] | null, eggDate }
// → je Fall { pairs, unpairedA, unpairedB, ignoredA, ignoredB, warnings, pinsAfter } in der Form des Node-Skripts
static soul::Entry soulEntry(const nlohmann::json& j)
{
    soul::Entry e;
    e.key = j.at("key").get<std::string>();
    e.own = j.at("own").get<bool>();
    const std::string st = j.at("status").get<std::string>();
    e.status = st == "team" ? soul::Status::Team : st == "daycare" ? soul::Status::Daycare
             : st == "dead" ? soul::Status::Dead : st == "fainted" ? soul::Status::Fainted : soul::Status::Box;
    e.order = j.at("order").get<int>();
    e.met = j.at("met").get<int>();
    e.eggMet = j.at("eggMet").get<int>();
    e.metLevel = j.at("metLevel").get<int>();
    auto date = [](const nlohmann::json& d) {
        return d.is_array() ? Pk4Date{d[0].get<int>(), d[1].get<int>(), d[2].get<int>()} : Pk4Date{};
    };
    e.metDate = date(j.at("metDate"));
    e.eggDate = date(j.at("eggDate"));
    return e;
}

static int checkSoulLink(const char* casesFile)
{
    std::ifstream in(casesFile, std::ios::binary);
    const nlohmann::json cases = nlohmann::json::parse(in, nullptr, false);
    if (!cases.is_array())
    {
        std::cerr << "Fälle nicht lesbar: " << casesFile << "\n";
        return 2;
    }
    nlohmann::json out = nlohmann::json::array();
    for (const nlohmann::json& c : cases)
    {
        std::vector<soul::Entry> A, B;
        for (const auto& e : c.at("A")) A.push_back(soulEntry(e));
        for (const auto& e : c.at("B")) B.push_back(soulEntry(e));
        const soul::Pins pins = duo::pinsFromJson(c.at("pins"));
        const soul::Result r = soul::compute(A, B, pins);

        nlohmann::json res;
        res["pairs"] = nlohmann::json::array();
        for (const soul::Pair& p : r.pairs)
            res["pairs"].push_back({{"a", A[size_t(p.a)].key}, {"b", B[size_t(p.b)].key},
                                    {"source", p.manual ? "manual" : "auto"}, {"sure", p.sure}, {"loc", p.loc}});
        auto unpaired = [](const std::vector<soul::Unpaired>& list, const std::vector<soul::Entry>& side) {
            nlohmann::json a = nlohmann::json::array();
            for (const auto& u : list) a.push_back({{"key", side[size_t(u.e)].key}, {"reason", soul::reasonName(u.reason)}});
            return a;
        };
        res["unpairedA"] = unpaired(r.unpairedA, A);
        res["unpairedB"] = unpaired(r.unpairedB, B);
        auto keys = [](const std::vector<int>& list, const std::vector<soul::Entry>& side) {
            nlohmann::json a = nlohmann::json::array();
            for (int i : list) a.push_back(side[size_t(i)].key);
            return a;
        };
        res["ignoredA"] = keys(r.ignoredA, A);
        res["ignoredB"] = keys(r.ignoredB, B);
        res["warnings"] = nlohmann::json::array();
        for (const soul::Warning& w : r.warnings)
        {
            nlohmann::json wj = {{"type", soul::warningName(w.type)}, {"side", w.sideA ? "a" : "b"}};
            if (w.type == soul::Warning::Solo)
                wj["key"] = (w.sideA ? A : B)[size_t(w.e)].key;
            else
            {
                wj["a"] = A[size_t(r.pairs[size_t(w.pair)].a)].key;
                wj["b"] = B[size_t(r.pairs[size_t(w.pair)].b)].key;
            }
            res["warnings"].push_back(std::move(wj));
        }
        const nlohmann::json& op = c.at("op");
        const std::string o = op.at("op").get<std::string>();
        soul::Pins after = pins;
        if (o == "link") after = soul::link(pins, r, A, B, op.at("a"), op.at("b"));
        else if (o == "unlink") after = soul::unlink(pins, op.at("a"), op.at("b"));
        else if (o == "confirm") after = soul::confirm(pins, op.at("a"), op.at("b"));
        else if (o == "ignore") after = soul::ignore(pins, r, A, B, op.at("key"));
        else if (o == "restore") after = soul::restore(pins, op.at("key"));
        res["pinsAfter"] = duo::pinsToJson(after);
        out.push_back(std::move(res));
    }
    std::cout << out.dump() << "\n";
    return 0;
}

// ── Duo: eigene Seite, Prüfen von außen, Zusammenführen, Paarbildung mit Nicos Regeln ──
static int checkDuo(const GameData& data, const char* savFile)
{
    int fails = 0;
    auto expect = [&](bool ok, const std::string& what) {
        std::cout << (ok ? "  ok      " : "  FEHLER  ") << what << "\n";
        fails += !ok;
    };
    using nlohmann::json;
    auto dump = [](const json& j) { return j.dump(); };

    if (savFile)
    {
        const std::vector<uint8_t> file = readFile(savFile);
        const auto blocks = findSaveFileBlocks(file.data(), file.size());
        expect(blocks.has_value(), std::string("Spielstand lesbar: ") + savFile);
        if (blocks)
        {
            const SaveContents live = readSaveBlocks(data, file.data() + blocks->general, file.data() + blocks->storage);
            size_t boxed = 0;
            for (const BoxInfo& b : live.boxes)
                for (const auto& m : b.mons)
                    boxed += m.has_value();
            const duo::Side side = duo::buildSide(live, nullptr);
            const size_t inSave = live.party.size() + boxed + live.daycare.size();
            expect(side.mons.size() == inSave && side.name == live.trainer.name && side.tid == live.trainer.tid,
                   "Seite aus der .sav: " + std::to_string(side.mons.size()) + " Pokémon (Team " + std::to_string(live.party.size())
                   + ", Boxen " + std::to_string(boxed) + ", Pension " + std::to_string(live.daycare.size()) + "), Trainer " + side.name);
            std::set<std::string> keys;
            bool order = true;
            for (size_t i = 0; i < side.mons.size(); i++)
            {
                keys.insert(side.mons[i].key);
                const std::string want = i < live.party.size() ? "team" : i < live.party.size() + boxed ? "box" : "daycare";
                order = order && side.mons[i].area == want && side.mons[i].fate == "alive";
            }
            expect(keys.size() == side.mons.size() && order, "Schlüssel eindeutig, Reihenfolge Team → Boxen → Pension, ohne Run alle lebendig");
            const RunSnapshot snap = makeSnapshot(live);
            bool sameIds = snap.mons.size() == side.mons.size();
            for (size_t i = 0; sameIds && i < side.mons.size(); i++)
                sameIds = snap.mons[i].id == side.mons[i].key;
            expect(sameIds, "Kennungen = Run-Kennungen (makeSnapshot)");

            const json sj = duo::sideToJson(side);
            const auto back = duo::sideFromJson(json::parse(sj.dump()));
            expect(back && dump(duo::sideToJson(*back)) == dump(sj), "Seite übersteht JSON hin und zurück unverändert");
            const size_t bytes = sj.dump().size();
            expect(bytes < 150000, "Seite klein genug für die Datenbank (" + std::to_string(bytes) + " Byte, Grenze 300 000 für beide)");
            // Gesperrte Arten (Phase 8): hin und zurück, Unsinn fällt weg, fehlt bei alten Apps
            {
                duo::Side withBlocked = side;
                withBlocked.blocked = {{399, "Dupe: Bidiza", {399, 400}}, {136, "Glücksrad (Verpasst auf Route 208)", {136}}};
                json bj = duo::sideToJson(withBlocked);
                bj["blocked"].push_back({{"rep", 0}, {"why", "x"}, {"covers", {1}}});           // Vertreter fehlt
                bj["blocked"].push_back({{"rep", 25}, {"why", "y"}, {"covers", {999, "a"}}});   // nichts Gültiges
                bj["blocked"].push_back({{"rep", 7}, {"why", std::string("Steuer\x01zeichen")}, {"covers", {7, 8, 9}}});
                const auto bb = duo::sideFromJson(bj);
                expect(bb && bb->blocked.size() == 3 && bb->blocked[0].rep == 399 && bb->blocked[0].covers.size() == 2
                           && bb->blocked[0].why == "Dupe: Bidiza" && bb->blocked[2].why.empty()
                           && duo::sideFromJson(sj)->blocked.empty(),
                       "Sperren: übertragen, Unsinn weg, Text mit Steuerzeichen leer, ohne Feld leer");
            }

            // Duo-Seite (views::duoPage, 7c)
            {
                duo::Shared sh;
                const json st = {{"state", "online"}};
                const json none = views::duoPage(data, st, sh, 0, nullptr);
                expect(none["me"].is_null() && none["partner"].is_null() && none["status"] == st && none["mySlot"] == 0,
                       "Duo-Seite ohne Session: me/partner null, Status durchgereicht");
                duo::Side other = side;
                other.name = "Partner";
                duo::Mon* firstTeam = nullptr;
                for (duo::Mon& m : other.mons)
                    if (m.area == "team" && !firstTeam)
                        firstTeam = &m;
                if (firstTeam && live.party.size() >= 3)
                {
                    other.mons[1].fate = "dead";
                    other.mons[1].deathLevel = 41;
                    sh.sides[0] = side;
                    sh.sides[1] = other;
                    duo::LiveTeam lt = duo::liveFromSide(other, true);
                    lt.party[0].hp = std::max(0, lt.party[0].hp - 7);
                    const json p = views::duoPage(data, st, sh, 1, &lt);
                    const json& me = p["me"];
                    const json& pa = p["partner"];
                    bool fields = me.is_object() && me["team"].size() == live.party.size();
                    for (size_t i = 0; fields && i < live.party.size(); i++)
                    {
                        const json& m = me["team"][i];
                        fields = m["key"] == side.mons[i].key && !m["nick"].get<std::string>().empty() && m["maxHp"].get<int>() > 0
                                 && m["level"] == live.party[i].level && m["fromBattle"] == false && m["dead"] == false;
                    }
                    expect(fields && me["slot"] == 1 && me["name"] == side.name && me["live"] == false && me["boxed"] == int(boxed),
                           "Duo-Seite: eigenes Team " + std::to_string(me["team"].size()) + " Pokémon in Team-Reihenfolge, "
                           + std::to_string(boxed) + " in Boxen");
                    expect(pa.is_object() && pa["slot"] == 2 && pa["name"] == "Partner" && pa["live"] == true && pa["battle"] == true
                               && pa["team"][0]["hp"] == lt.party[0].hp && pa["team"][0]["fromBattle"] == false,
                           "Duo-Seite: Partner-KP aus dem Broadcast (" + std::to_string(lt.party[0].hp) + "/"
                           + std::to_string(lt.party[0].maxHp) + "), Kampf läuft");
                    expect(pa["team"][1]["dead"] == true && pa["team"][1]["deathLevel"] == 41 && pa["dead"] == 1,
                           "Duo-Seite: Tod des Partners aus seiner Seite");
                    const json offline = views::duoPage(data, st, sh, 2, nullptr);
                    expect(offline["me"]["name"] == "Partner" && offline["partner"]["name"] == side.name
                               && offline["partner"]["live"] == false && offline["partner"]["team"][0]["hp"] == side.mons[0].hp,
                           "Duo-Seite als Platz 2, Partner ohne Broadcast: gespeicherte KP");
                }
                else
                    expect(false, "Duo-Seite: Spielstand hat zu wenig Team-Pokémon für den Test");
            }

            // Paare: Spielstand gegen sich selbst als anderer Trainer (wie duo-partner --other) → jedes eigene Pokémon
            // mit Fangort findet seinen Doppelgänger (gleiche PID)
            {
                duo::Side twin = side;
                const std::string oldTail = "-" + std::to_string(side.tid) + "-" + std::to_string(side.sid);
                twin.name = "Testpartner";
                twin.tid = 11111;
                twin.sid = 22222;
                size_t pairable = 0;
                for (duo::Mon& m : twin.mons)
                {
                    const size_t p = m.key.find(oldTail);
                    if (m.own && p != std::string::npos)
                        m.key.replace(p, oldTail.size(), "-11111-22222");
                    pairable += m.own && (m.eggMet || m.met) && !m.shiny;
                }
                duo::Shared sh;
                sh.sides[0] = side;
                sh.sides[1] = twin;
                const json lk = views::duoLinks(data, sh, 2);
                int twins = 0, rows = 0;
                for (const json& r : lk["rows"])
                {
                    rows++;
                    if (r["type"] == "pair")
                    {
                        const std::string a = r["me"]["key"], b = r["partner"]["key"];
                        twins += a.substr(0, a.find('-')) == b.substr(0, b.find('-'));
                    }
                }
                const size_t bytes = lk.dump().size();
                expect(lk["pairs"] == int(pairable) && twins == int(pairable) && lk["todo"] == 0,
                       "Testspiel gegen sich selbst: " + std::to_string(twins) + " Paare, alle mit dem Doppelgänger, "
                       + std::to_string(rows - twins) + " ohne Partner, nichts zu klären (" + std::to_string(bytes) + " Byte)");
            }

            // Mit Run: Tod, freigelassener Toter, Verschwundener, kurz am PC-Cursor
            RunTracker t;
            t.update(snap, 1000);
            expect(t.state() && t.state()->mons.size() == side.mons.size(), "Run-Grundstand aus der .sav");
            if (t.state() && side.mons.size() >= 8)
            {
                RunState run = *t.state();
                const std::string dead = side.mons[1].key;
                run.mons[dead].fate = MonFate::Dead;
                run.mons[dead].deathLevel = 42;
                auto extra = [&](const std::string& id, MonFate fate, int species, long long seen) {
                    RunMon m;
                    m.id = id;
                    m.species = species;
                    m.level = 30;
                    m.met = 20;
                    m.fate = fate;
                    m.deathLevel = fate == MonFate::Dead ? 33 : 0;
                    m.firstSeenPlayTime = seen;
                    run.mons[id] = m;
                };
                const std::string own = "-" + std::to_string(live.trainer.tid) + "-" + std::to_string(live.trainer.sid);
                extra("abc" + own, MonFate::Dead, 25, 20);       // tot und freigelassen
                extra("def" + own, MonFate::Gone, 26, 10);       // verschwunden (früher gesehen → steht vorne)
                extra("123-1-2", MonFate::Alive, 27, 30);        // getauscht, gerade nicht im Spielstand (z. B. PC-Cursor)
                const duo::Side s2 = duo::buildSide(live, &run);
                const auto find = [&](const duo::Side& s, const std::string& k) -> const duo::Mon* {
                    for (const auto& m : s.mons) if (m.key == k) return &m;
                    return nullptr;
                };
                const duo::Mon* d = find(s2, dead);
                expect(d && d->fate == "dead" && d->deathLevel == 42 && d->area == "team", "Tot laut Run bleibt tot (Team-Platz 2, Lv 42)");
                const size_t n = s2.mons.size();
                expect(n == side.mons.size() + 3 && s2.mons[n - 3].key == "def" + own && s2.mons[n - 2].key == "abc" + own
                           && s2.mons[n - 1].key == "123-1-2",
                       "Nur aus dem Run bekannte hinten, nach erstem Sehen sortiert");
                const duo::Mon* rel = find(s2, "abc" + own);
                const duo::Mon* trd = find(s2, "123-1-2");
                expect(rel && rel->area == "none" && rel->fate == "dead" && rel->level == 33 && rel->own,
                       "Freigelassener Toter: Bereich none, Level beim Tod, eigener Fang");
                expect(trd && !trd->own && trd->fate == "alive", "Fremder Schlüssel = getauscht");
                RunState other = run;
                other.name = "Andere";
                expect(duo::buildSide(live, &other).mons.size() == side.mons.size(), "Run eines anderen Trainers wird nicht benutzt");

                const auto entries = duo::linkEntries(s2);
                bool goneOut = true, deadIn = false;
                for (const auto& e : entries)
                {
                    goneOut = goneOut && e.key != "def" + own;
                    deadIn = deadIn || (e.key == dead && e.status == soul::Status::Dead);
                }
                expect(entries.size() == n - 1 && goneOut && deadIn, "Soul-Link-Einträge: Verschwundene fehlen, Tote zählen als tot");
            }
        }
    }

    // ── Prüfen von außen ──
    {
        const json bad = {
            {"name", "Kai\x01"}, {"tid", 12}, {"sid", 34}, {"badges", 5}, {"mons", json::array({
                {{"key", "a1-12-34"}, {"sp", 25}, {"lv", 12}, {"hp", 50}, {"maxHp", 30}, {"nick", "Pika"}},
                {{"key", "a1-12-34"}, {"sp", 26}},                       // doppelt → weg
                {{"key", "A1-12-34"}, {"sp", 25}},                       // Großbuchstaben → weg
                {{"key", "b2-12-34"}, {"sp", 999}},                      // Art unbekannt → weg
                {{"key", "c3-12-34#2"}, {"sp", 1}, {"area", "himmel"}, {"fate", "zombie"}, {"lv", 300},
                 {"nick", "Bad\nName"}, {"metDate", json::array({2026, 1})}},
                "kein Objekt",
            })},
        };
        const auto s = duo::sideFromJson(bad);
        expect(s && s->name.empty() && s->tid == 12 && s->badges[0] && !s->badges[1] && s->badges[2],
               "Fremde Seite: Name mit Steuerzeichen leer, Orden aus Bitmaske");
        expect(s && s->mons.size() == 2 && s->mons[0].hp == 30 && s->mons[0].nick == "Pika",
               "… nur gültige Pokémon (doppelt, falscher Schlüssel, Art 999 fallen weg), KP ≤ KP max");
        expect(s && s->mons.size() == 2 && s->mons[1].area == "none" && s->mons[1].fate == "alive" && s->mons[1].level == 0
                   && s->mons[1].nick.empty() && !s->mons[1].metDate.year,
               "… unbekannte Werte → Standard (Bereich, Schicksal, Level, Name, Datum)");
        expect(!duo::sideFromJson(json::array()) && !duo::sideFromJson({{"name", "x"}}), "Keine Seite ohne Objekt/Trainer");
        expect(duo::validKey("4fbba15c-13706-52857") && duo::validKey("0-0-0#12") && !duo::validKey("4fbba15c-13706")
                   && !duo::validKey("123456789-1-2") && !duo::validKey("1-1-1#") && !duo::validKey("1-1-1 "),
               "Schlüssel-Format PID-TID-SID[#n]");

        const json website = {{"team1", json::array()}, {"box1", json::array()}, {"game", "platin"}};
        expect(!duo::sharedFromJson(website) && !duo::sharedFromJson(json::array()), "Website-Session (team1 …) wird abgelehnt");
        const auto empty = duo::sharedFromJson(json::object());
        expect(empty && !empty->sides[0] && !empty->sides[1] && empty->pins.empty(), "Leerer Stand {} = frische Session");
    }

    // ── Paarbildung mit Nicos Regeln ──
    auto mon = [](const std::string& key, int met, const std::string& area, const std::string& fate = "alive", bool shiny = false) {
        duo::Mon m;
        m.key = key;
        m.species = 25;
        m.level = 10;
        m.met = met;
        m.metLevel = 5;
        m.metDate = {2026, 12, 1};
        m.area = area;
        m.fate = fate;
        m.shiny = shiny;
        return m;
    };
    duo::Side a, b;
    a.name = "Nico"; a.tid = 1; a.sid = 1;
    b.name = "Kai"; b.tid = 2; b.sid = 2;
    a.mons = {mon("a1-1-1", 16, "team"), mon("a2-1-1", 20, "team", "alive", true), mon("a3-1-1", 22, "none", "gone"),
              mon("a4-1-1", 24, "box", "dead"), mon("a5-1-1", 26, "box")};
    b.mons = {mon("b1-2-2", 16, "team"), mon("b2-2-2", 20, "box"), mon("b3-2-2", 22, "team"), mon("b4-2-2", 24, "team"),
              mon("b5-2-2", 26, "box")};
    duo::Shared sh;
    sh.sides[0] = a;
    sh.sides[1] = b;
    sh.pins["a5-1-1"] = {soul::Pin::Partner, "a3-1-1"};   // Unsinn-Pin auf ein Verschwundenes
    sh.pins["b5-2-2"] = {soul::Pin::Partner, "a3-1-1"};
    sh.pins["a3-1-1"] = {soul::Pin::Partner, "b5-2-2"};
    {
        const duo::Links l = duo::computeLinks(sh);
        auto pairOf = [&](const std::string& ka) -> const soul::Pair* {
            for (const auto& p : l.result.pairs) if (l.A[size_t(p.a)].key == ka) return &p;
            return nullptr;
        };
        auto reasonOf = [&](const std::vector<soul::Unpaired>& list, const std::vector<soul::Entry>& side, const std::string& k) {
            for (const auto& u : list) if (side[size_t(u.e)].key == k) return std::string(soul::reasonName(u.reason));
            return std::string("-");
        };
        const soul::Pair* p1 = pairOf("a1-1-1");
        expect(p1 && l.B[size_t(p1->b)].key == "b1-2-2" && p1->sure && !p1->manual, "Gleicher Ort, je einer → Paar „sicher“");
        expect(reasonOf(l.result.unpairedA, l.A, "a2-1-1") == "shiny" && reasonOf(l.result.unpairedB, l.B, "b2-2-2") == "noMatch",
               "Shiny wird nie automatisch verknüpft, der Partner-Kandidat bleibt frei");
        expect(l.A.size() == 4 && reasonOf(l.result.unpairedB, l.B, "b3-2-2") == "noMatch",
               "Verschwundenes fehlt ganz – Partner am gleichen Ort bleibt frei (kein Tod, kein Regelbruch)");
        const soul::Pair* p4 = pairOf("a4-1-1");
        bool deathWarn = false, soloWarn = false;
        for (const auto& w : l.result.warnings)
        {
            deathWarn = deathWarn || (w.type == soul::Warning::Death && p4 && &l.result.pairs[size_t(w.pair)] == p4 && w.sideA);
            soloWarn = soloWarn || (w.type == soul::Warning::Solo && !w.sideA && l.B[size_t(w.e)].key == "b3-2-2");
        }
        expect(p4 && deathWarn, "Partner tot, eigener lebt → Warnung „death“");
        expect(soloWarn, "b3 im Team ohne Partner → Warnung „solo“");
        const soul::Pair* p5 = pairOf("a5-1-1");
        expect(p5 && l.B[size_t(p5->b)].key == "b5-2-2" && !p5->manual && l.pins.empty(),
               "Pins von/auf Verschwundene zählen nicht → wieder automatisch (b5 mit a5 am gleichen Ort)");
    }

    // ── Gemeinsamer Stand: JSON und Zusammenführen ──
    {
        sh.lastWriter = "gerät-1";
        sh.locks.insert(soul::pairId("a2-1-1", "b2-2-2"));
        const json j = duo::sharedToJson(sh);
        const auto back = duo::sharedFromJson(json::parse(j.dump()));
        expect(back && dump(duo::sharedToJson(*back)) == dump(j) && j.at("app") == "pokehub-emu",
               "Gemeinsamer Stand übersteht JSON hin und zurück (app, Seiten, Pins, Locks)");

        duo::Shared base;
        base.sides[0] = a;
        base.sides[1] = b;
        base.pins["a1-1-1"] = {soul::Pin::Partner, "b1-2-2"};
        base.pins["b1-2-2"] = {soul::Pin::Partner, "a1-1-1"};
        base.pins["a5-1-1"] = {soul::Pin::Blocked, {}};
        duo::Shared local = base, server = base;
        local.lastWriter = "ich";
        local.sides[0]->mons[0].level = 11;                              // eigene Seite geändert
        local.pins["a2-1-1"] = {soul::Pin::Partner, "b2-2-2"};           // hier verknüpft
        local.pins["b2-2-2"] = {soul::Pin::Partner, "a2-1-1"};
        local.pins["a1-1-1"] = {soul::Pin::Blocked, {}};                 // beide ändern a1 → eigene Änderung gewinnt
        local.pins.erase("a5-1-1");                                      // hier zurück auf automatisch
        local.locks.insert(soul::pairId("a2-1-1", "b2-2-2"));
        server.sides[1]->mons[0].level = 15;                             // Partner hat seine Seite geändert
        server.sides[0]->mons[0].level = 99;                             // … und (falsch) meine – zählt nicht
        server.pins["a1-1-1"] = {soul::Pin::Ignored, {}};
        server.pins["b4-2-2"] = {soul::Pin::Ignored, {}};                // nur dort geändert
        server.lastWriter = "partner";
        const duo::Shared m = duo::merge(&base, local, server, 1);
        expect(m.sides[0]->mons[0].level == 11 && m.sides[1]->mons[0].level == 15 && m.lastWriter == "ich",
               "Zusammenführen: eigene Seite von hier, Partner-Seite aus der Datenbank");
        expect(m.pins.at("a2-1-1").partner == "b2-2-2" && m.pins.at("a1-1-1").kind == soul::Pin::Blocked
                   && m.pins.at("b4-2-2").kind == soul::Pin::Ignored && !m.pins.count("a5-1-1")
                   && m.pins.at("b1-2-2").partner == "a1-1-1",
               "… Pins: hier geändert → eigener, nur dort geändert → Datenbank, hier entfernt → weg");
        expect(m.locks.count(soul::pairId("a2-1-1", "b2-2-2")) == 1, "… Locks bleiben (Vereinigung)");
        const duo::Shared noBase = duo::merge(nullptr, local, server, 2);
        expect(noBase.sides[1]->mons[0].level == b.mons[0].level && noBase.sides[0]->mons[0].level == 99
                   && noBase.pins.at("a1-1-1").kind == soul::Pin::Ignored && !noBase.pins.count("a2-1-1"),
               "… ohne Ausgangsstand (Platz 2): eigene Seite von hier, Pins aus der Datenbank");
    }

    // ── Paare in der Ansicht und Paare ändern (7d, Reiter seit 08.12.2026) ──
    {
        duo::Shared x;
        x.sides[0] = a;
        x.sides[1] = b;
        auto row = [](const json& links, const std::string& id) {
            return links.is_object() && links["rows"].contains(id) ? links["rows"][id] : json();
        };
        auto list = [](const json& ids) {
            std::string out;
            for (const json& i : ids)
                out += (out.empty() ? "" : " ") + i.get<std::string>();
            return out;
        };
        auto keys = [](const json& chips) {
            std::string out;
            for (const json& c : chips)
                out += (out.empty() ? "" : " ") + c["key"].get<std::string>();
            return out;
        };
        auto boxes = [&](const json& links) {
            std::string out;
            for (const json& g : links["box"])
                out += (out.empty() ? "" : " | ") + g["title"].get<std::string>() + ": " + list(g["ids"]);
            return out;
        };
        auto issues = [&](const json& links) {
            std::string out;
            for (const json& i : links["open"])
                out += (out.empty() ? "" : " | ") + i["kind"].get<std::string>() + " " + keys(i["me"]) + " / " + keys(i["partner"]);
            return out;
        };
        auto marks = [](const json& links) {
            std::string out;
            for (auto it = links["marks"].begin(); it != links["marks"].end(); ++it)
                out += (out.empty() ? "" : " ") + it.key() + ":" + (*it)["text"].get<std::string>();
            return out;
        };
        auto apply = [](duo::Shared& s, const std::optional<duo::LinkEdit>& e) {
            if (!e)
                return false;
            s.pins = e->pins;
            s.locks = e->locks;
            return true;
        };
        // Knöpfe einer Zeile kurz: „act[:a][>b][!]“ (! = primary, † = danger)
        auto acts = [](const json& r) {
            std::string out;
            for (const json& x : r["acts"])
            {
                out += (out.empty() ? "" : " ") + x["act"].get<std::string>() + ":" + x["a"].get<std::string>();
                if (!x["b"].get<std::string>().empty())
                    out += ">" + x["b"].get<std::string>();
                if (x["kind"] == "primary") out += "!";
                if (x["kind"] == "danger") out += "†";
            }
            return out;
        };
        const std::string p11 = soul::pairId("a1-1-1", "b1-2-2"), p44 = soul::pairId("a4-1-1", "b4-2-2"),
                          p55 = soul::pairId("a5-1-1", "b5-2-2");

        expect(views::duoLinks(data, x, 0).is_null(), "Paare ohne Session: null");
        {
            duo::Shared alone = x;
            alone.sides[1].reset();
            expect(views::duoLinks(data, alone, 1).is_null(), "Paare ohne Partner-Seite: null");
        }

        const json l1 = views::duoLinks(data, x, 1);
        expect(l1["pairs"] == 3 && l1["todo"] == 1 && issues(l1) == "noPair a2-1-1 / b3-2-2"
                   && l1["open"][0]["act"]["act"] == "link" && l1["open"][0]["act"]["a"] == "a2-1-1"
                   && l1["open"][0]["act"]["b"] == "b3-2-2" && list(l1["open"][0]["rows"]) == "a2-1-1 b3-2-2"
                   && l1["open"][0]["me"][0]["sub"] == "Lv 10 · " + l1["open"][0]["me"][0]["place"].get<std::string>(),
               "Offen: eigenes Shiny und Partners b3 im Team ohne Partner = EINE Sache mit „Verknüpfen“ – " + issues(l1));
        expect(list(l1["graves"]) == p44 && boxes(l1) == "Box 1: " + p55 + " | Nur bei Kai: b2-2-2" && list(l1["check"]).empty()
                   && list(l1["byKey"]["a1-1-1"]) == p11 && keys(l1["partners"]["a1-1-1"]) == "b1-2-2"
                   && l1["partners"]["a1-1-1"][0]["link"] == "pair" && keys(l1["partners"]["b4-2-2"]) == "a4-1-1",
               "Reiter: Friedhof a4/b4, Box (eigene Box, dann „Nur bei Kai“), Partner an den Team-Kacheln – " + boxes(l1));
        const json death = row(l1, p44);
        expect(death["me"]["key"] == "a4-1-1" && death["partner"]["key"] == "b4-2-2" && death["state"] == "dead"
                   && death["note"].get<std::string>().rfind("Stirbt bei Kai automatisch mit", 0) == 0
                   && death["me"]["where"] == "Tot" && death["partner"]["dead"] == true
                   && death["partner"]["where"] == "Tot · Soul Link" && death["partner"]["linkDead"] == true,
               "Platz 1: eigenes tot, Partner lebt noch → Paar im Friedhof, Partner gilt als tot (Soul Link)");
        expect(row(l1, p11)["src"] == "auto" && row(l1, p11)["loc"] == "Starter" && row(l1, p11)["state"] == "ok",
               "Team-Paar „auto“, Starter beider Seiten → Ort „Starter“");
        expect(row(l1, "a2-1-1")["note"] == "Shiny – Partner frei wählen" && row(l1, "a2-1-1")["partner"].is_null()
                   && row(l1, "b3-2-2")["me"].is_null() && row(l1, "b3-2-2")["note"] == "Du hast hier nichts",
               "Ohne Partner: eigenes Shiny (links), Partners b3 (rechts, „Du hast hier nichts“)");
        expect(acts(row(l1, p11)) == "pick:a1-1-1 unlink:a1-1-1>b1-2-2 kill:a1-1-1†"
                   && acts(death) == "revive:a4-1-1>b4-2-2 pick:a4-1-1 unlink:a4-1-1>b4-2-2" && death["lockNote"] == "",
               "Knöpfe Paar: Partner ändern, Trennen, Als tot markieren; Friedhof: Tod zurücknehmen – "
                   + acts(row(l1, p11)) + " / " + acts(death));
        expect(row(l1, p11)["acts"][2]["confirm"]["text"].get<std::string>().find("Pikachu von Kai stirbt im Soul Link mit")
                       != std::string::npos
                   && death["acts"][0]["confirm"]["text"].get<std::string>().find("Dein Pikachu und Pikachu von Kai leben dann wieder") != std::string::npos,
               "… mit Rückfrage-Text (" + death["acts"][0]["confirm"]["text"].get<std::string>() + ")");
        expect(acts(row(l1, "a2-1-1")) == "pick:a2-1-1! ignore:a2-1-1 kill:a2-1-1†" && row(l1, "a2-1-1")["reason"] == "shiny"
                   && acts(row(l1, "b3-2-2")) == "pick:b3-2-2! ignore:b3-2-2",
               "Knöpfe ohne Partner: Partner wählen (hervorgehoben), Nicht im Run – auch für das des Partners");
        expect(marks(l1) == "a2-1-1:Kein Partner b3-2-2:Kein Partner",
               "Hinweise an den Kacheln: Team-Pokémon ohne Partner (beide Seiten) – " + marks(l1));

        const json l2 = views::duoLinks(data, x, 2);
        const json death2 = row(l2, p44);
        expect(death2["me"]["key"] == "b4-2-2" && death2["me"]["dead"] == true && death2["me"]["where"] == "Tot · Soul Link"
                   && death2["note"] == "" && row(l2, "b3-2-2")["note"] == "Nico hat hier nichts"
                   && issues(l2) == "noPair b3-2-2 / a2-1-1",
               "Platz 2: Partner tot → eigenes gilt als tot (Soul Link), Blickrichtung gedreht");
        expect(acts(death2) == "revive:b4-2-2>a4-1-1 pick:b4-2-2 unlink:b4-2-2>a4-1-1",
               "Knöpfe Friedhof: kein Bestätigen, nur zurücknehmen – " + acts(death2));

        // Soul-Link-Tod im eigenen Run (soulLinkFates)
        auto runOf = [](const duo::Side& side) {
            RunState r;
            r.name = side.name; r.tid = side.tid; r.sid = side.sid;
            for (const duo::Mon& m : side.mons)
            {
                RunMon rm;
                rm.id = m.key;
                rm.fate = m.fate == "dead" ? MonFate::Dead : m.fate == "gone" ? MonFate::Gone : MonFate::Alive;
                rm.linkPartner = m.linkDeath;
                rm.deathMs = m.deathMs;
                r.mons[m.key] = rm;
            }
            return r;
        };
        auto fates = [](const duo::LinkFates& f) {
            std::string out;
            for (const auto& k : f.kill) out += (out.empty() ? "" : " ") + std::string("kill:") + k.first + "<" + k.second;
            for (const auto& r : f.revive) out += (out.empty() ? "" : " ") + std::string("revive:") + r;
            return out;
        };
        {
            const RunState runB = runOf(b);
            expect(fates(duo::soulLinkFates(x, 2, runB)) == "kill:b4-2-2<a4-1-1",
                   "Soul Link: Partner a4 tot → eigenes b4 stirbt mit – " + fates(duo::soulLinkFates(x, 2, runB)));
            const RunState runA = runOf(a);
            expect(duo::soulLinkFates(x, 1, runA).kill.empty() && duo::soulLinkFates(x, 1, runB).kill.empty(),
                   "… Platz 1 (eigenes ist schon tot) nichts; fremder Run → nichts");
            RunState spared = runB;
            spared.mons["b4-2-2"].linkSpared = "a4-1-1";
            expect(fates(duo::soulLinkFates(x, 2, spared)).empty(), "… von Hand verschont → nicht nochmal");

            // b4 ist durch Soul Link tot (wegen a4). a4 lebt wieder → b4 lebt wieder; die Ansicht zeigt beide lebendig
            duo::Shared y = x;
            for (duo::Mon& m : y.sides[1]->mons)
                if (m.key == "b4-2-2") { m.fate = "dead"; m.linkDeath = "a4-1-1"; }
            const RunState linked = runOf(*y.sides[1]);
            expect(fates(duo::soulLinkFates(y, 2, linked)).empty() && views::duoLinks(data, y, 2)["graves"].size() == 1,
                   "… beide tot: nichts zu tun, Friedhof");
            for (duo::Mon& m : y.sides[0]->mons)
                if (m.key == "a4-1-1") m.fate = "alive";
            expect(fates(duo::soulLinkFates(y, 2, linked)) == "revive:b4-2-2" && fates(duo::soulLinkFates(y, 1, runOf(*y.sides[0]))).empty()
                       && views::duoLinks(data, y, 1)["graves"].empty(),
                   "… Partner a4 lebt wieder → b4 lebt automatisch wieder, a4 stirbt nicht durch b4, Paar nicht mehr im Friedhof");
            const auto back = duo::sideFromJson(duo::sideToJson(*y.sides[1]));
            bool ld = false;
            if (back) for (const duo::Mon& m : back->mons) if (m.key == "b4-2-2") ld = m.linkDeath == "a4-1-1";
            expect(ld, "… Todesursache (linkDeath) übersteht die Seite als JSON");

            // Tod im Duo (Knöpfe): als tot markieren nur eigenes; zurücknehmen für beide – Partner per Auftrag
            duo::Shared z = x;
            for (duo::Mon& m : z.sides[0]->mons)
                if (m.key == "a4-1-1") m.deathMs = 1700000000000LL;
            const auto kill = duo::fateAction(z, 2, "kill", "b1-2-2");
            expect(kill && kill->killOwn == std::vector<std::string>{"b1-2-2"} && kill->revives.empty()
                       && !duo::fateAction(z, 2, "kill", "a1-1-1") && !duo::fateAction(z, 2, "kill", "zzz"),
                   "fateAction kill: nur eigenes, lebendes Pokémon");
            const auto rev = duo::fateAction(z, 2, "revive", "b4-2-2", "a4-1-1");
            expect(rev && rev->reviveOwn.empty() && rev->revives.size() == 1 && rev->revives.at("a4-1-1") == 1700000000000LL
                       && !duo::fateAction(x, 2, "revive", "b4-2-2", "a4-1-1"),
                   "fateAction revive: Partner-Tod per Auftrag (mit Todeszeit), ohne Todeszeit geht es nicht");

            // Auftrag in den geteilten Stand, über JSON und Zusammenführen
            z.revives = rev->revives;
            const auto zj = duo::sharedFromJson(duo::sharedToJson(z));
            expect(zj && zj->revives.size() == 1 && zj->revives.at("a4-1-1") == 1700000000000LL,
                   "Aufträge (revives) überstehen JSON");
            duo::Shared serverZ = x;
            serverZ.revives["b1-2-2"] = 5;
            const duo::Shared mz = duo::merge(&x, z, serverZ, 2);
            expect(mz.revives.size() == 2 && mz.revives.at("a4-1-1") == 1700000000000LL && mz.revives.at("b1-2-2") == 5,
                   "… Zusammenführen: Vereinigung");

            // Die App des Besitzers (Platz 1) nimmt genau diesen Tod zurück
            RunState runA2 = runOf(a);
            runA2.mons["a4-1-1"].deathMs = 1700000000000LL;
            expect(fates(duo::soulLinkFates(z, 1, runA2)).empty() && duo::soulLinkFates(z, 1, runA2).reviveAsked
                       == std::vector<std::string>{"a4-1-1"},
                   "Auftrag → eigener Tod wird zurückgenommen (reviveAsked)");
            runA2.mons["a4-1-1"].deathMs = 1700000099999LL;   // später nochmal gestorben → anderer Tod
            expect(duo::soulLinkFates(z, 1, runA2).reviveAsked.empty(), "… ein späterer Tod bleibt");
        }

        // Partner wählen
        const json pick = views::duoPick(data, x, 2, "b2-2-2");
        expect(pick.is_object() && pick["self"]["mine"] == true && pick["current"].is_null() && pick["groups"].size() == 2
                   && pick["groups"][0]["title"] == "Gleicher Fangort" && keys(pick["groups"][0]["items"]) == "a2-1-1"
                   && pick["groups"][0]["items"][0]["lock"] == true
                   && keys(pick["groups"][1]["items"]) == "a1-1-1 a4-1-1 a5-1-1"
                   && pick["groups"][1]["items"][0]["sub"].get<std::string>().find("⇄") != std::string::npos,
               "Partner wählen für b2: gleicher Ort a2 (Shiny → Shiny-Link), dann schon verknüpfte (mit ⇄)");
        expect(views::duoPick(data, x, 1, "a3-1-1").empty() && views::duoPick(data, x, 1, "zzz").empty(),
               "Partner wählen: Verschwundene und Unbekannte → {}");

        // Shiny verknüpfen → Shiny-Link, fest
        duo::Shared s = x;
        expect(apply(s, duo::linkAction(s, "link", "b2-2-2", "a2-1-1")) && s.locks.count(soul::pairId("a2-1-1", "b2-2-2")),
               "Shiny frei verknüpft → Shiny-Link (locks)");
        const std::string s22 = "shiny:" + soul::pairId("a2-1-1", "b2-2-2");
        const json l3 = views::duoLinks(data, s, 1);
        expect(row(l3, s22)["type"] == "shiny" && row(l3, s22)["src"] == "shiny" && row(l3, s22)["srcText"] == "Shiny"
                   && row(l3, s22)["state"] == "team" && l3["todo"] == 2
                   && issues(l3) == "solo  / b3-2-2 | team a2-1-1 / b2-2-2",
               "Shiny-Link: Shiny im Team, Partner in der Box → „Partner nicht im Team“; b3 allein – " + issues(l3));
        expect(acts(row(l3, s22)) == "kill:a2-1-1†" && marks(l3) == "a2-1-1:Partner nicht im Team b3-2-2:Kein Partner"
                   && row(l3, s22)["lockNote"].get<std::string>().find("auch nicht von Kai") != std::string::npos,
               "Shiny-Link: nur noch „Als tot markieren“, Hinweis „lässt sich nicht mehr ändern“; Kachel – " + marks(l3));
        expect(!duo::linkAction(s, "unlink", "a2-1-1", "b2-2-2") && !duo::linkAction(s, "ignore", "a2-1-1")
                   && !duo::linkAction(s, "restore", "a2-1-1") && !duo::linkAction(s, "link", "b3-2-2", "a2-1-1")
                   && !duo::linkAction(s, "ignore", "b2-2-2") && views::duoPick(data, s, 1, "a2-1-1").empty(),
               "Shiny-Link: Shiny trennen/ändern/nicht im Run, Ziel nicht im Run – gesperrt");
        {
            duo::Shared race = s;   // Partner hat gleichzeitig (vor dem Link) etwas anderes eingetragen
            race.pins["a2-1-1"] = {soul::Pin::Ignored, {}};
            race.pins["b2-2-2"] = {soul::Pin::Ignored, {}};
            const duo::Links rl = duo::computeLinks(race);
            expect(rl.shiny.size() == 1 && rl.shinyOf.size() == 2 && rl.result.ignoredA.empty() && rl.result.ignoredB.empty(),
                   "Shiny-Link schlägt widersprechende Pins (nicht im Run)");
            race.sides[1]->mons[1].fate = "gone";
            expect(duo::computeLinks(race).shiny.empty(), "Shiny-Link gilt nicht mehr, wenn einer verschwunden ist");
        }

        // Normale Paare ändern
        expect(!duo::linkAction(s, "confirm", "a1-1-1", "b5-2-2") && !duo::linkAction(s, "link", "a1-1-1", "a5-1-1")
                   && !duo::linkAction(s, "link", "zzz", "b1-2-2") && !duo::linkAction(s, "tanzen", "a1-1-1"),
               "Ungültig: bestätigen ohne Paar, beide auf einer Seite, unbekannter Schlüssel, unbekannte Aktion");
        expect(apply(s, duo::linkAction(s, "unlink", "a1-1-1", "b1-2-2")), "Trennen a1/b1");
        json l4 = views::duoLinks(data, s, 1);
        expect(row(l4, "a1-1-1")["note"] == "Manuell getrennt" && row(l4, "a1-1-1")["reason"] == "blocked"
                   && acts(row(l4, "a1-1-1")) == "pick:a1-1-1! restore:a1-1-1 ignore:a1-1-1 kill:a1-1-1†"
                   && issues(l4).rfind("noPair a1-1-1 / b1-2-2 | solo  / b3-2-2", 0) == 0,
               "Getrennt → beide ohne Partner („Manuell getrennt“, Knopf „Automatisch“), in „Offen“ eine Sache – " + issues(l4));
        apply(s, duo::linkAction(s, "restore", "a1-1-1"));
        expect(row(views::duoLinks(data, s, 1), p11)["src"] == "auto" && !s.pins.count("b1-2-2"),
               "Automatisch auf einer Seite → wieder Paar (Gegenstück am gleichen Ort mit freigegeben)");
        expect(apply(s, duo::linkAction(s, "confirm", "a1-1-1", "b1-2-2")) && row(views::duoLinks(data, s, 1), p11)["src"] == "manual",
               "Bestätigt → „manuell“");
        expect(apply(s, duo::linkAction(s, "ignore", "b3-2-2")), "b3 nicht im Run");
        l4 = views::duoLinks(data, s, 1);
        expect(list(l4["ignored"]) == "x:b3-2-2" && row(l4, "x:b3-2-2")["partner"]["key"] == "b3-2-2"
                   && acts(row(l4, "x:b3-2-2")) == "restore:b3-2-2!" && l4["todo"] == 1,
               "Nicht im Run: eigene Zeile mit „Zurückholen“, nicht mehr zu klären");
        expect(apply(s, duo::linkAction(s, "link", "a5-1-1", "b3-2-2")) && s.pins.at("b5-2-2").kind == soul::Pin::Blocked
                   && !s.locks.count(soul::pairId("a5-1-1", "b3-2-2")),
               "Ändern: a5 mit b3 (vorher ignoriert) → alter Partner b5 ohne Partner, kein Lock");
        expect(apply(s, duo::linkAction(s, "none", "a5-1-1")) && s.pins.at("a5-1-1").kind == soul::Pin::Blocked
                   && s.pins.at("b3-2-2").kind == soul::Pin::Blocked,
               "Kein Partner: Paar a5/b3 getrennt");
        expect(apply(s, duo::linkAction(s, "none", "b5-2-2")) && s.pins.at("b5-2-2").kind == soul::Pin::Blocked,
               "Kein Partner ohne Paar: bewusst ohne Partner");
        expect(apply(s, duo::linkAction(s, "none", "b2-2-2")) && duo::computeLinks(s).shiny.size() == 1,
               "Ziel eines Shiny-Links darf seinen normalen Partner ändern – der Shiny-Link bleibt");
    }

    // ── Shiny mit zweitem Partner, Tod als Kette, Team-Regel (Nico, 08.12.2026) ──
    {
        auto mk = [&](const std::string& key, int met, const std::string& area, bool shiny = false, int box = -1, int slot = 0) {
            duo::Mon m = mon(key, met, area, "alive", shiny);
            m.box = box;
            m.slot = slot;
            return m;
        };
        duo::Side c, e;   // c = ich (Groudon c1, Turtok✦ c2, Shiny c3), e = Partner (Bisaflor e1, e2 ohne Partner)
        c.name = "Nico"; c.tid = 1; c.sid = 1;
        e.name = "Kai"; e.tid = 2; e.sid = 2;
        c.mons = {mk("c1-1-1", 30, "team", false, -1, 0), mk("c2-1-1", 31, "team", true, -1, 1), mk("c3-1-1", 32, "box", true, 0, 0)};
        e.mons = {mk("e1-2-2", 30, "team", false, -1, 0), mk("e2-2-2", 40, "box", false, 0, 0)};
        duo::Shared s;
        s.sides[0] = c;
        s.sides[1] = e;
        auto issues = [](const json& links) {
            std::string out;
            for (const json& i : links["open"])
            {
                out += (out.empty() ? "" : " | ") + i["kind"].get<std::string>() + ":";
                for (const char* side : {"me", "partner"})
                    for (const json& ch : i[side])
                        out += " " + ch["key"].get<std::string>() + (ch["warn"] == true ? "!" : "");
            }
            return out;
        };
        auto mark = [](const json& links, const std::string& k) {
            return links["marks"].contains(k) ? links["marks"][k]["text"].get<std::string>() : std::string("-");
        };
        auto apply = [](duo::Shared& sh, const std::optional<duo::LinkEdit>& ed) {
            if (!ed) return false;
            sh.pins = ed->pins;
            sh.locks = ed->locks;
            return true;
        };
        auto setArea = [](duo::Shared& sh, int side, const std::string& k, const std::string& area) {
            for (duo::Mon& m : sh.sides[size_t(side)]->mons)
                if (m.key == k) { m.area = area; m.box = area == "box" ? 0 : -1; }
        };

        expect(apply(s, duo::linkAction(s, "link", "c2-1-1", "e1-2-2")), "Turtok✦ (c2) mit Bisaflor (e1) verknüpft");
        const duo::Links l = duo::computeLinks(s);
        expect(soul::partnerOf(l.result, l.A, l.B, "c1-1-1") == "e1-2-2" && l.shiny.size() == 1 && l.shinyOf.at("e1-2-2") == "c2-1-1"
                   && duo::linkGroup(l, "c1-1-1") == std::vector<std::string>{"c1-1-1", "c2-1-1", "e1-2-2"},
               "Bisaflor behält Groudon (normales Paar) und hat dazu Turtok✦ – eine Gruppe aus dreien");
        json v = views::duoLinks(data, s, 1);
        const std::string n11 = soul::pairId("c1-1-1", "e1-2-2"), s21 = "shiny:" + soul::pairId("c2-1-1", "e1-2-2");
        std::string byE1;
        for (const json& id : v["byKey"]["e1-2-2"]) byE1 += (byE1.empty() ? "" : " ") + id.get<std::string>();
        std::string partnersE1;
        for (const json& ch : v["partners"]["e1-2-2"]) partnersE1 += (partnersE1.empty() ? "" : " ") + ch["key"].get<std::string>() + "/" + ch["link"].get<std::string>();
        expect(v["pairs"] == 2 && byE1 == n11 + " " + s21 && partnersE1 == "c1-1-1/pair c2-1-1/shiny",
               "Ansicht: Bisaflor in zwei Zeilen, an der Kachel beide Partner – " + partnersE1);
        expect(issues(v) == "both: c1-1-1! c2-1-1! e1-2-2" && mark(v, "c1-1-1") == "Nur einer erlaubt"
                   && mark(v, "c2-1-1") == "Nur einer erlaubt" && mark(v, "e1-2-2") == "-" && v["open"][0]["chain"] == "shiny"
                   && v["open"][0]["text"].get<std::string>().find("hat zwei Partner") != std::string::npos,
               "Beide Partner im Team → „Nur einer darf ins Team“ – " + issues(v));

        setArea(s, 0, "c2-1-1", "box");
        v = views::duoLinks(data, s, 1);
        bool inBox = false;
        for (const json& g : v["box"]) for (const json& id : g["ids"]) inBox = inBox || id == s21;
        expect(v["todo"] == 0 && inBox && mark(v, "c1-1-1") == "-", "Nur Groudon mit im Team → in Ordnung, Turtok✦-Link im Box-Reiter");
        setArea(s, 0, "c1-1-1", "box");
        setArea(s, 0, "c2-1-1", "team");
        expect(views::duoLinks(data, s, 1)["todo"] == 0, "… oder nur Turtok✦ mit im Team → auch in Ordnung");
        setArea(s, 0, "c2-1-1", "box");
        v = views::duoLinks(data, s, 1);
        expect(issues(v) == "team: c1-1-1! c2-1-1! e1-2-2" && mark(v, "e1-2-2") == "Partner nicht im Team"
                   && v["open"][0]["text"] == "Einer der beiden Partner muss mit ins Team.",
               "Keiner der beiden im Team → „Partner nicht im Team“ an Bisaflor – " + issues(v));
        setArea(s, 1, "e1-2-2", "box");
        setArea(s, 0, "c1-1-1", "team");
        v = views::duoLinks(data, s, 1);
        expect(issues(v) == "team: c1-1-1 c2-1-1! e1-2-2!" && mark(v, "c1-1-1") == "Partner nicht im Team",
               "Groudon im Team, Bisaflor nicht → „Partner nicht im Team“ an Groudon – " + issues(v));
        setArea(s, 1, "e1-2-2", "team");

        // Neues Shiny c3 darf nicht an Bisaflor (hat schon einen Shiny-Link), aber an e2
        const json pick = views::duoPick(data, s, 1, "c3-1-1");
        std::string cand;
        for (const json& g : pick["groups"]) for (const json& it : g["items"]) cand += (cand.empty() ? "" : " ") + it["key"].get<std::string>();
        expect(cand == "e2-2-2" && !duo::linkAction(s, "link", "c3-1-1", "e1-2-2"),
               "Je Pokémon höchstens ein Shiny-Link: c3 kann nur zu e2 – " + cand);
        {
            duo::Shared t = s;
            expect(apply(t, duo::linkAction(t, "link", "e2-2-2", "c1-1-1")) && duo::computeLinks(t).shiny.size() == 1
                       && soul::partnerOf(duo::computeLinks(t).result, duo::computeLinks(t).A, duo::computeLinks(t).B, "e1-2-2").empty(),
                   "Ziel ändert seinen normalen Partner (Groudon → e2): Bisaflor behält nur Turtok✦");
        }

        // Tod als Kette: Turtok✦ stirbt → Bisaflor → Groudon
        for (duo::Mon& m : s.sides[0]->mons)
            if (m.key == "c2-1-1") { m.fate = "dead"; m.deathMs = 1000; }
        v = views::duoLinks(data, s, 1);
        std::string graves;
        for (const json& id : v["graves"]) graves += (graves.empty() ? "" : " ") + id.get<std::string>();
        expect(v["todo"] == 0 && graves.find(n11) != std::string::npos && graves.find(s21) != std::string::npos
                   && v["rows"][n11]["me"]["dead"] == true,
               "Turtok✦ tot → beide Verknüpfungen im Friedhof, Groudon gilt schon als tot");
        RunState runE;
        runE.name = "Kai"; runE.tid = 2; runE.sid = 2;
        for (const duo::Mon& m : e.mons) { runE.mons[m.key].id = m.key; }
        auto fatesOf = [](const duo::LinkFates& f) {
            std::string out;
            for (const auto& k : f.kill) out += (out.empty() ? "" : " ") + k.first + "<" + k.second;
            return out;
        };
        expect(fatesOf(duo::soulLinkFates(s, 2, runE)) == "e1-2-2<c2-1-1", "… Kais App: Bisaflor stirbt mit (einmal)");
        for (duo::Mon& m : s.sides[1]->mons)
            if (m.key == "e1-2-2") { m.fate = "dead"; m.linkDeath = "c2-1-1"; m.deathMs = 2000; }
        RunState runC;
        runC.name = "Nico"; runC.tid = 1; runC.sid = 1;
        for (const duo::Mon& m : s.sides[0]->mons) { runC.mons[m.key].id = m.key; runC.mons[m.key].fate = m.fate == "dead" ? MonFate::Dead : MonFate::Alive; }
        expect(fatesOf(duo::soulLinkFates(s, 1, runC)) == "c1-1-1<e1-2-2", "… meine App: Groudon stirbt mit (Kette)");
        for (duo::Mon& m : s.sides[0]->mons)
            if (m.key == "c1-1-1") { m.fate = "dead"; m.linkDeath = "e1-2-2"; m.deathMs = 3000; }
        const auto rev = duo::fateAction(s, 1, "revive", "c1-1-1", "e1-2-2");
        std::string own;
        if (rev) for (const std::string& k : rev->reviveOwn) own += (own.empty() ? "" : " ") + k;
        expect(rev && own == "c1-1-1 c2-1-1" && rev->revives.size() == 1 && rev->revives.at("e1-2-2") == 2000,
               "Tod zurücknehmen an Groudon/Bisaflor nimmt die ganze Gruppe zurück (auch Turtok✦) – " + own);
        expect(views::duoLinks(data, s, 1)["rows"][n11]["acts"][0]["confirm"]["text"].get<std::string>().find(
                   "Dein Pikachu, dein Pikachu ✦ und Pikachu von Kai leben dann wieder") != std::string::npos,
               "… Rückfrage nennt alle drei");
    }

    std::cout << (fails ? "FEHLER: " + std::to_string(fails) : std::string("Alles ok")) << "\n";
    return fails ? 1 : 0;
}

// Spielmodule (S2/W2 Phase 1): Zuordnung Spielcode → Modul, Lesen über das Modul, Spielwechsel in der Session,
// Run-Dateiname je Spiel. dump = RAM-Dump mit einem Platin-Spielstand (z. B. fixtures/test-phase1.bin)
// S2/W2 Phase 3: PK5 und Spielstand Schwarz 2 / Weiß 2 (save_b2w2.h). savFile = Kopie von Nicos Weiß-2-Run
// (testspiel/w2/W2-Run-main.sav, Juni 2025: Nico 52661/49893, 3:56:23, 1 Orden, 4 Pokémon, Boxen leer).
// Gegenprobe Feld für Feld gegen PKHeX: tools/pokehub/check-save5.mjs.
static int checkSave5(const GameData& data, const char* savFile)
{
    int fails = 0;
    auto expect = [&](bool ok, const std::string& what) {
        std::cout << (ok ? "  ok      " : "  FEHLER  ") << what << "\n";
        fails += !ok;
    };
    auto put16 = [](uint8_t* b, size_t o, uint32_t v) { b[o] = uint8_t(v); b[o + 1] = uint8_t(v >> 8); };
    auto get16 = [](const uint8_t* b, size_t o) { return uint32_t(b[o]) | (uint32_t(b[o + 1]) << 8); };

    expect(data.generation == 5 && partyMonSize(data) == PK5_PARTY_SIZE, "Daten Gen 5 → Team-Eintrag 220 Byte");

    // Text: ♂/♀ aus der Halbbreite des Spiels, Umlaut, Ersatzzeichen-Paar, einzelne Hälfte, Ende 0xFFFF
    {
        const uint16_t w[] = {'A', 0x246D, 0x00FC, 0xD83D, 0xDE00, 0xD800, 'z', 0xFFFF, 'X'};
        uint8_t b[sizeof w];
        for (size_t i = 0; i < 9; i++) put16(b, i * 2, w[i]);
        const std::string t = decodeGen5String(b, sizeof b);
        expect(t == "A\u2642\u00FC\U0001F600\uFFFDz", "Gen-5-Text: ♂, ü, Emoji, kaputte Hälfte → �, Ende bei 0xFFFF");
        expect(decodePkString(data, b, 4) == "A\u2642", "decodePkString nimmt bei Gen 5 UTF-16");
    }

    std::vector<uint8_t> file = savFile ? readFile(savFile) : std::vector<uint8_t>();
    if (file.size() < b2w2::SAVE_RAW_SIZE)
    {
        expect(false, std::string("Spielstand lesbar: ") + (savFile ? savFile : "(keiner angegeben)"));
        return 1;
    }

    auto f = readSaveFileB2W2(file.data(), file.size());
    expect(f && f->valid && !f->fromBackup && f->badBlocks.empty() && f->count == 8 && f->save.size() == b2w2::AREA_SIZE,
           "Datei: gültig, Hauptkopie, Spar-Zähler 8");
    if (!f)
        return 1;
    const SaveContents s = readSaveB2W2(data, f->save.data());
    const TrainerInfo& t = s.trainer;
    expect(s.game == "b2w2" && t.name == "Nico" && t.tid == 52661 && t.sid == 49893 && t.gender == 1 && t.language == 5,
           "Trainer Nico 52661/49893, Spielerin, Deutsch");
    expect(t.playTime.hours == 3 && t.playTime.minutes == 56 && t.playTime.seconds == 23 && t.money == 5876
               && t.badges[0] && t.badgeCount == 1 && t.rival == "Melvin",
           "Spielzeit 3:56:23, 5876 Geld, 1 Orden, Rivale Melvin");
    std::vector<int> species, levels;
    for (const Pokemon& m : s.party)
    {
        species.push_back(m.species);
        levels.push_back(m.level);
    }
    expect(species == std::vector<int>{488, 122, 148, 564} && levels == std::vector<int>{15, 13, 14, 11},
           "Team: Cresselia 15, Pantimos 13, Dragonir 14, Galapaflos 11");
    if (s.party.size() == 4)
    {
        const Pokemon& p = s.party[1];
        const NamePair* met = data.metLocation(s.party[2].metLocation);
        expect(p.nickname == "Pantimos" && !p.nicknamed && p.otName == "Nico" && p.hp == 37 && p.stats[0] == 37
                   && p.ball == 12 && p.metDate.year == 2025 && p.metDate.month == 6 && p.metDate.day == 11
                   && p.key() == "2125a654-52661-49893",
               "Pantimos: Name, OT, KP, Premierball, Fang 11.06.2025, Schlüssel");
        expect(met && met->de == "Route 19" && s.party[2].nature == 14 && !s.party[2].hiddenAbility,
               "Dragonir: Fangort Route 19, Wesen aus 0x41");
        // Cresselia: Namensfeld kaputt (nicht umbenannt, das Spiel zeigt „퉤?????????“) – ungewollt der beste Test für
        // kaputte Namen: Hangul, CJK, Tamil-Vokalzeichen ohne Grundbuchstaben (0BC1), Privatbereich (E963), ungültiges
        // Zeichen → �, volle 10 Zeichen. Gleich wie PKHeX (check-save5.mjs); hier fest, damit es so bleibt.
        expect(s.party[0].nickname == "퉤遀脙ு嵇럨签�칲"
                   && !s.party[0].nicknamed,
               "Cresselia: kaputter Name genau wie PKHeX (Hangul, CJK, Tamil, Privatbereich, �)");
    }
    size_t boxed = 0;
    for (const BoxInfo& b : s.boxes)
        for (const auto& m : b.mons)
            boxed += m.has_value();
    expect(s.boxes.size() == 24 && boxed == 0 && s.boxes[0].name == "BOX 1" && s.currentBox == 1 && s.daycare.empty()
               && s.badSlots.empty(),
           "24 Boxen (leer, „BOX 1“), aktuelle Box 2, Pension leer, nichts kaputt");

    // Skript-Flags/-Variablen (EventWork, S2/W2 Phase 6) an Nicos Stand: genau die drei besuchten Orte „angekommen“,
    // Variablen der Geschichte bis Vapydro City (Nummern aus pokebw2 generated/flags.txt, vars.txt)
    {
        const uint8_t* sv = f->save.data();
        expect(readFlagB2W2(sv, 0x6A) && readFlagB2W2(sv, 0x961) && readFlagB2W2(sv, 0x962) && readFlagB2W2(sv, 0x9B8)
                   && readFlagB2W2(sv, 0x9B9) && readFlagB2W2(sv, 0x9BB) && !readFlagB2W2(sv, 0x9BA)
                   && !readFlagB2W2(sv, 0x9BC) && !readFlagB2W2(sv, b2w2::FLAG_GAME_CLEARED) && !t.gameClear,
               "Flags: Turbotreter, Menü Pokémon/Pokédex, angekommen Eventura/Vapydro/Dausing (nicht Abidaya/Ondula), "
               "nicht durchgespielt");
        expect(readVarB2W2(sv, 0x4030) == 2 && readVarB2W2(sv, 0x40A7) == 5 && readVarB2W2(sv, 0x40AC) == 2
                   && readVarB2W2(sv, 0x40B3) == 0 && readVarB2W2(sv, 0x3FFF) == 0 && !readFlagB2W2(sv, 0),
               "Variablen: Starter 2, Dausing-Hof 5, Vapydro City 2, Kanalisation 0; außerhalb 0");
    }
    // Story-Kämpfe: Daten, Fortschritt aus Orden/Liga-Flags/„durchgespielt“, Run-Seite
    {
        expect(data.fights.size() == 23 && data.fights[0].done.kind == StoryMarker::Party && data.fights[2].badge == 0
                   && data.fights[2].cap == 0 && data.fights[14].badge == 7 && data.fights[14].cap == 7
                   && data.fights[18].done.kind == StoryMarker::Flag && data.fights[18].done.id == 0x967
                   && data.fights[22].cap == 12
                   && data.levelCaps[8].cap == 58 && data.levelCaps[12].cap == 59 && data.fights[22].done.kind == StoryMarker::Flag
                   && data.fights[22].done.id == b2w2::FLAG_GAME_CLEARED && data.fights[10].partnerRival
                   && data.trainerImage(data.fights[2]) == "https://play.pokemonshowdown.com/sprites/trainers/cheren-gen5bw2.png"
                   && data.badgeImage(6).find("/badges/41.png") != std::string::npos,
               "Daten: 23 Kämpfe, Rivale 1 = Team, Cheren Orden 0/Cap 0, Benson Orden 7, Anissa Flag 0x967/Cap 58 (Spiel), Lilia "
               "„durchgespielt“/Cap 12, Tessera mit Rivale, Bilder");
        auto doneList = [](const std::vector<bool>& d) {
            std::string out;
            for (bool b : d) out += b ? '1' : '0';
            return out;
        };
        // Story-Marker (Zustands-Variablen der Orte, gen-data-b2w2.mjs): Nummern aus pokebw2 generated/vars.txt
        auto isVar = [&](size_t i, const char* key, int id, int min) {
            const Fight& x = data.fights[i];
            return x.key == key && x.done.kind == StoryMarker::Var && x.done.id == id && x.done.min == min;
        };
        expect(isVar(1, "RIVAL_FLOCCESY_RANCH", 0x40A7, 1) && isVar(5, "COLRESS_ROUTE_4", 0x40B6, 3)
                   && isVar(9, "RIVAL_UNDELLA_TOWN", 0x40CD, 1) && isVar(10, "ZINZOLIN_LACUNOSA_TOWN", 0x40CE, 3)
                   && isVar(12, "ZINZOLIN_OPELUCID_CITY", 0x40D7, 6) && isVar(13, "SHADOW_OPELUCID_CITY", 0x40D8, 2)
                   && isVar(15, "COLRESS_PLASMA_FRIGATE", 0x40F3, 3) && isVar(16, "GHETSIS_GIANT_CHASM", 0x4072, 4)
                   && isVar(17, "RIVAL_VICTORY_ROAD", 0x4124, 1) && data.fights[11].key == "LEADER_DRAYDEN",
               "Marker: Ranch ≥ 1, Achromas Route 4 ≥ 3, Ondula ≥ 1, Tessera ≥ 3, Lysander, dann vereiste Stadt: Violaceus "
               "≥ 6, Finstertyp ≥ 2, Fregatte ≥ 3, Riesengrotte ≥ 4, Siegesstraße ≥ 1");
        expect(doneList(s.fightsDone) == "11100000000000000000000" && nextFight(s.fightsDone) == 3
                   && capFrom(data, 3) && capFrom(data, 3)->cap == 18,
               "Nicos Stand: Rivale, Dausing-Hof (Variable 5), Cheren → nächster Kampf Mica, Cap 18");
        std::vector<uint8_t> b = f->save;
        auto setVar = [&](int nr, int v) {
            b[b2w2::EVENT_VARS + size_t(nr - b2w2::EVENT_VAR_FIRST) * 2] = uint8_t(v);
            b[b2w2::EVENT_VARS + size_t(nr - b2w2::EVENT_VAR_FIRST) * 2 + 1] = uint8_t(v >> 8);
        };
        b[b2w2::BADGES] = 0x7F;   // sieben Orden bis Lysander
        const SaveContents s7 = readSaveB2W2(data, b.data());
        expect(doneList(s7.fightsDone) == "11111011100100000000000" && nextFight(s7.fightsDone) == 5,
               "7 Orden ohne Variablen: Arenen geschafft, Achromas/Ondula/Tessera nicht (Orden zählen nicht mehr mit)");
        setVar(0x40B6, 3);   // Achromas Route 4
        setVar(0x40CD, 1);   // Rivale Ondula
        setVar(0x40CE, 3);   // Violaceus Tessera
        setVar(0x40D7, 5);   // vereiste Stadt: drei Rüpel besiegt
        expect(doneList(readSaveB2W2(data, b.data()).fightsDone) == "11111111111100000000000"
                   && nextFight(readSaveB2W2(data, b.data()).fightsDone) == 12,
               "Variablen gesetzt: alles bis Lysander, Rüpel allein reichen nicht → nächster Violaceus (Twindrake City)");
        setVar(0x40D7, 6);   // Violaceus besiegt
        expect(nextFight(readSaveB2W2(data, b.data()).fightsDone) == 13, "Violaceus ≥ 6 → nächster Finstertyp");
        setVar(0x40D8, 2);   // Schatten-Triade besiegt
        expect(nextFight(readSaveB2W2(data, b.data()).fightsDone) == 14
                   && capFrom(data, 14) && capFrom(data, 14)->cap == 51,
               "Finstertyp ≥ 2 → nächster Benson, Cap 51");
        b[b2w2::EVENT_FLAGS + 0x967 / 8] |= 1 << (0x967 % 8);   // Anissa besiegt (Liga-Flag)
        expect(doneList(readSaveB2W2(data, b.data()).fightsDone) == "11111111111111000010000",
               "Liga-Flag Anissa → nur sie geschafft (außer der Reihe)");
        b[b2w2::EVENT_FLAGS + b2w2::FLAG_GAME_CLEARED / 8] |= 1 << (b2w2::FLAG_GAME_CLEARED % 8);
        const SaveContents sc = readSaveB2W2(data, b.data());
        expect(sc.trainer.gameClear && doneList(sc.fightsDone) == std::string(23, '1'),
               "„Spiel durchgespielt“ → alle Kämpfe geschafft");

        const views::json rp = views::runPage(data, nullptr, &s);
        const views::json& fs = rp["fights"];
        expect(rp["next"] == 3 && rp["capLevel"] == 18 && rp["doneCount"] == 3 && fs.size() == 23
                   && fs[0]["name"] == "Melvin" && fs[0]["kind"] == "Rivale"
                   && fs[0]["sprite"] == "https://play.pokemonshowdown.com/sprites/trainers/hugh.png"
                   && fs[10]["partner"] == "Melvin" && fs[10]["name"] == "Violaceus" && fs[10]["place"] == "Tessera"
                   && !fs[11].contains("partner") && fs[3]["badgeImage"] == data.badgeImage(1)
                   && rp["badges"].size() == 8 && rp["badges"][0]["earned"] == true && rp["badges"][1]["earned"] == false
                   && rp["badges"][7]["image"] == data.badgeImage(7),
               "Run-Seite: Rivale heißt wie im Spielstand (Melvin), auch als Partner in Tessera; Bilder; Orden 1 von 8");
        const views::json rpNoSave = views::runPage(data, nullptr, nullptr);
        expect(rpNoSave["fights"][0]["name"] == "Matisse" && rpNoSave["fights"][10]["partner"] == "Matisse",
               "ohne Spielstand: Vorschlagsname Matisse");
    }

    // Team-Eintrag (220 Byte): entschlüsseln und wieder verschlüsseln ergibt die Bytes aus der Datei
    {
        const uint8_t* raw = f->save.data() + b2w2::PARTY_MONS;
        uint8_t dec[PK4_PARTY_SIZE] = {}, enc[PK4_PARTY_SIZE] = {};
        const bool ok = decodePk4(raw, PK5_PARTY_SIZE, dec) == Pk4Status::Ok;
        encryptPk4(dec, PK5_PARTY_SIZE, enc);
        expect(ok && std::memcmp(enc, raw, PK5_PARTY_SIZE) == 0 && partyStatsPlausible(dec),
               "PK5 220 Byte: entschlüsseln → verschlüsseln = Datei, Kampfwerte glaubhaft");
    }

    const std::vector<std::string> keys = [&] {
        std::vector<std::string> k;
        for (const Pokemon& m : s.party) k.push_back(m.key());
        return k;
    }();
    auto partyKeys = [&](const std::vector<uint8_t>& bytes) {
        std::vector<std::string> k;
        auto g = readSaveFileB2W2(bytes.data(), bytes.size());
        if (g)
            for (const Pokemon& m : readSaveB2W2(data, g->save.data()).party) k.push_back(m.key());
        return k;
    };

    // Hauptkopie: ein Byte im Team kaputt → Block aus der Sicherung
    {
        std::vector<uint8_t> b = file;
        b[b2w2::PARTY_MONS + 0x20] ^= 0x5A;
        auto g = readSaveFileB2W2(b.data(), b.size());
        expect(g && g->valid && g->fromBackup && partyKeys(b) == keys, "Team in der Hauptkopie kaputt → aus der Sicherung");
        // in beiden kaputt → gemeldet, Team-Platz 1 kaputt
        b[b2w2::BACKUP + b2w2::PARTY_MONS + 0x20] ^= 0x5A;
        auto h = readSaveFileB2W2(b.data(), b.size());
        bool slotBad = false;
        if (h)
            for (const BadSlot& x : readSaveB2W2(data, h->save.data()).badSlots)
                slotBad = slotBad || (x.area == BadSlot::Party && x.slot == 0);
        expect(h && !h->valid && h->badBlocks == std::vector<int>{b2w2::PARTY.index} && slotBad,
               "Team in beiden Kopien kaputt → Block 26 gemeldet, Platz 1 kaputt");
    }
    // Fußzeile der Hauptkopie kaputt → Tabelle der Sicherung; die Blöcke der Hauptkopie stimmen trotzdem
    {
        std::vector<uint8_t> b = file;
        b[b2w2::FOOTER + 8] ^= 1;
        auto g = readSaveFileB2W2(b.data(), b.size());
        expect(g && g->valid && !g->fromBackup && partyKeys(b) == keys, "Fußzeile der Hauptkopie kaputt → trotzdem lesbar");
        b[b2w2::BACKUP + b2w2::FOOTER + 8] ^= 1;
        expect(!readSaveFileB2W2(b.data(), b.size()), "beide Fußzeilen kaputt → kein Spielstand");
    }
    // Sicherung neuer (Spar-Zähler 9, Geld geändert, CRCs nachgezogen) → Geld aus der Sicherung
    {
        std::vector<uint8_t> b = file;
        uint8_t* bk = b.data() + b2w2::BACKUP;
        const size_t gi = b2w2::GAME_INFO.offset, end = gi + b2w2::GAME_INFO.size;
        bk[gi] = 0x39; bk[gi + 1] = 0x30; bk[gi + 2] = 0; bk[gi + 3] = 0;   // 12345
        const uint32_t crc = crc16Gen4(bk + gi, b2w2::GAME_INFO.size);
        put16(bk, end, get16(bk, end) + 1);
        put16(bk, end + 2, crc);
        put16(bk, b2w2::CRC_TABLE + size_t(b2w2::GAME_INFO.index) * 2, crc);
        bk[b2w2::FOOTER] = 9;
        put16(bk, b2w2::FOOTER + 14, crc16Gen4(bk + b2w2::CRC_TABLE, b2w2::CRC_TABLE_SIZE));
        auto g = readSaveFileB2W2(b.data(), b.size());
        expect(g && g->valid && g->fromBackup && g->count == 9 && readTrainerB2W2(data, g->save.data()).money == 12345,
               "Sicherung neuer → ihre Tabelle gilt, Geld 12345 aus der Sicherung");
        // Hauptkopie gleich neu, aber ohne den neuen Block → wieder die Hauptkopie (Spar-Zähler gleich → Haupt zuerst)
        b[b2w2::FOOTER] = 9;
        put16(b.data(), b2w2::FOOTER + 14, crc16Gen4(b.data() + b2w2::CRC_TABLE, b2w2::CRC_TABLE_SIZE));
        auto h = readSaveFileB2W2(b.data(), b.size());
        expect(h && h->valid && !h->fromBackup && readTrainerB2W2(data, h->save.data()).money == 5876,
               "gleicher Spar-Zähler → Hauptkopie zuerst, Geld 5876");
    }
    // Kein S2/W2: zu klein, leer
    {
        std::vector<uint8_t> empty(b2w2::SAVE_RAW_SIZE, 0xFF);
        expect(!readSaveFileB2W2(file.data(), b2w2::SAVE_RAW_SIZE - 1) && !readSaveFileB2W2(empty.data(), empty.size()),
               "zu klein oder leer → kein Spielstand");
    }
    // Action-Replay-Kopf (0xA4 Byte)
    {
        std::vector<uint8_t> ar(0xA4, 0);
        ar.insert(ar.end(), file.begin(), file.begin() + long(b2w2::SAVE_RAW_SIZE));
        expect(partyKeys(ar) == keys, "Action-Replay-Datei (0xA4 Byte Kopf)");
    }
    // Duo (S2/W2 Phase 8 Teil 3): Seite mit Arten über 493 übersteht das Teilen; Paare nur im selben Spiel
    {
        const auto g = readSaveFileB2W2(file.data(), file.size());
        const SaveContents live = readSaveB2W2(data, g->save.data());
        const duo::Side side = duo::buildSide(live, nullptr);
        const auto back = duo::sideFromJson(duo::sideToJson(side));
        bool high = false;
        for (const duo::Mon& m : side.mons)
            high = high || m.species > 493;
        expect(high && back && back->mons.size() == side.mons.size() && back->game == "b2w2",
               "Duo-Seite: alle " + std::to_string(side.mons.size()) + " Pokémon (auch Arten über 493) überstehen das Teilen, Spiel b2w2");
        // Partner: gleicher Spielstand mit anderer Kennung → gleiche Fangorte → Paare
        duo::Side partner = side;
        partner.name = "Testpartner";
        partner.tid = 11111;
        partner.sid = 22222;
        for (duo::Mon& m : partner.mons)
            m.key = m.key.substr(0, m.key.find('-')) + "-11111-22222";
        duo::Shared sh;
        sh.sides[0] = side;
        sh.sides[1] = partner;
        const size_t pairs = duo::computeLinks(sh).result.pairs.size();
        expect(duo::sameGame(sh) && pairs > 0 && views::duoPage(data, nlohmann::json::object(), sh, 1, nullptr)["mismatch"] == "",
               "Duo: beide S2/W2 → " + std::to_string(pairs) + " Paare, kein Hinweis");
        sh.sides[1]->game = "platinum";
        const nlohmann::json page = views::duoPage(data, nlohmann::json::object(), sh, 1, nullptr);
        expect(!duo::sameGame(sh) && duo::computeLinks(sh).result.pairs.empty() && views::duoLinks(data, sh, 1).is_null()
               && page["mismatch"].get<std::string>().find("Testpartner spielt Platin, du Schwarz 2 / Weiß 2") == 0,
               "Duo: Partner spielt Platin → keine Paare, Hinweis „" + page["mismatch"].get<std::string>().substr(0, 50) + " …“");
    }

    std::cout << (fails ? "FEHLER: " + std::to_string(fails) : std::string("Alles ok")) << "\n";
    return fails ? 1 : 0;
}

static int checkGames(const GameData& data, const char* dump)
{
    int fails = 0;
    auto expect = [&](bool ok, const std::string& what) {
        std::cout << (ok ? "  ok      " : "  FEHLER  ") << what << "\n";
        fails += !ok;
    };

    expect(moduleForCode("CPUD") == &PT && moduleForCode("CPUE") == &PT, "CPUD/CPUE → Platin-Modul");
    expect(moduleForCode("IRED") == &B2W2 && moduleForCode("IRDD") == &B2W2 && moduleForCode("IREO") == &B2W2,
           "IRED/IRDD/IREO → S2/W2-Modul");
    bool none = true;
    for (const char* code : {"IRBD", "IRAD", "IPKD", "ADAD", "APAD", "", "CP", "XXXX"})
        none = none && moduleForCode(code) == nullptr;
    expect(none, "S/W, HG/SS, D/P, leer, Unsinn → (noch) kein Modul");
    expect(moduleByKey("platinum") == &PT && moduleByKey("b2w2") == &B2W2 && moduleByKey("oras") == &orasModule()
               && !moduleByKey("black2") && allModules().size() == 3,
           "moduleByKey, allModules (Platin, S2/W2, ORAS)");
    expect(PT.starterMetLocation() == 16 && B2W2.starterMetLocation() == 117 && PT.mergesBattleParties()
               && !B2W2.mergesBattleParties() && PT.knowsBattleResult() && B2W2.knowsBattleResult(),
           "Starter-Ort, Kampf-Kopien, Kampfergebnis je Modul (S2/W2 seit Begegnungen Phase 2)");
    expect(PT.key() == data.game && PT.dataFile() == "pt-original.json", "Platin: Schlüssel = Daten (" + data.game + "), Datei");
    expect(PT.partyMonSize() == PK4_PARTY_SIZE && PT.partyOffset() == pt::PARTY_CAPACITY, "Platin: Team-Eintrag 236 Byte, Team-Kopf +0x98");

    // Run-Dateiname: Platin wie bisher, andere Spiele mit Spiel vorn
    {
        RunState r;
        r.name = "Nico";
        r.tid = 13706;
        r.sid = 52857;
        r.game = "platinum";
        const std::string pt = r.fileStem();
        r.game = "black2";
        const std::string b2 = r.fileStem();
        r.game = "";
        expect(pt == "Nico-13706-52857" && b2 == "black2-Nico-13706-52857" && r.fileStem() == pt,
               "Run-Datei: Platin „" + pt + "“, anderes Spiel „" + b2 + "“");
    }

    const std::vector<uint8_t> ram = readFile(dump);
    if (ram.size() != 0x400000)
    {
        expect(false, std::string("RAM-Dump (4 MB) lesbar: ") + dump);
        return 1;
    }

    // Locator mit Modul: Stand kommt mit Modul, readLive = readSaveBlocks
    {
        Locator loc(PT);
        loc.update(ram.data(), ram.size(), 1);
        loc.update(ram.data(), ram.size(), 2);
        const auto s = loc.save();
        expect(s && s->game == &PT, "Locator: Stand gefunden, trägt das Platin-Modul");
        if (s)
        {
            const SaveContents a = readLive(data, *s);
            const SaveContents b = readSaveBlocks(data, s->general.data(), s->storage.data());
            expect(a.game == "platinum" && a.trainer.name == b.trainer.name && a.party.size() == b.party.size()
                       && !a.party.empty() && a.party[0].key() == b.party[0].key() && makeSnapshot(a).game == "platinum",
                   "readLive = readSaveBlocks (Trainer " + a.trainer.name + ", " + std::to_string(a.party.size()) + " im Team)");
            LiveSave ohne = *s;
            ohne.game = nullptr;
            expect(readLive(data, ohne).trainer.name.empty(), "readLive ohne Modul: leer");

            const SaveRegions r1 = PT.saveRegions(s->general.data(), s->storage.data(), {});
            std::vector<uint8_t> storage = s->storage;
            storage[pt::BOXES + 3 * pt::BOX_SLOTS * PK4_BOX_SIZE + 10] ^= 1;   // ein Byte in Box 4
            const SaveRegions r2 = PT.saveRegions(s->general.data(), storage.data(), {});
            expect(r1 == r1 && describeChanges(r1, r1) == "nichts" && describeChanges(r1, r2) == "Box 4"
                       && r1.parts.size() == 1 + 1 + 6 + 1 + pt::BOX_COUNT + 1 + 1,
                   "Fingerabdruck: " + std::to_string(r1.parts.size()) + " Bereiche, Änderung in Box 4 erkannt");
        }
    }

    // Session: Spiel setzen → Daten holen und suchen; kein Modul → nichts; wieder Platin → neu gefunden
    {
        Session session;
        std::atomic<int> asked{0};
        session.setDataProvider([&](const GameModule& g) -> std::shared_ptr<const GameData> {
            asked++;
            return g.key() == data.game ? std::shared_ptr<const GameData>(&data, [](const GameData*) {}) : nullptr;
        });
        const uint32_t mask = uint32_t(ram.size() - 1);
        auto runUntil = [&](const std::function<bool()>& done) {
            for (int i = 0; i < 3000; i++)
            {
                if (done())
                    return true;
                session.onFrame(ram.data(), mask);
                if (i % 15 == 14)
                    std::this_thread::sleep_for(std::chrono::milliseconds(5));
            }
            return done();
        };
        auto found = [&] { const Session::Live l = session.live(); return l.save && l.status.state == LiveState::Live; };
        auto empty = [&] { const Session::Live l = session.live(); return !l.save && l.status.state == LiveState::Searching; };

        expect(runUntil([] { return false; }) == false && empty() && asked == 0, "Session ohne Spiel: sucht nicht, fragt keine Daten");
        session.setGame(&PT);
        expect(runUntil(found) && asked == 1, "setGame(Platin): Spielstand gefunden, Daten einmal geholt");
        expect(session.live().save && session.live().save->game == &PT, "Session-Stand trägt das Platin-Modul");
        session.setGame(nullptr);
        expect(runUntil(empty), "setGame(nullptr): Stand weg, keine Suche");
        session.setGame(&PT);
        expect(runUntil(found) && asked == 2, "wieder Platin: neu gefunden, Daten neu geholt");
    }

    std::cout << (fails ? std::to_string(fails) + " Fehler" : std::string("Alles ok")) << "\n";
    return fails ? 1 : 0;
}

// S2/W2-Daten (S2/W2 Phase 2): Laden je Edition, Formen, Gen-5-Fundorte (Methoden, Jahreszeiten, Editionen),
// versteckte Fähigkeit, Entwicklungstexte, Fangorte ab 30001. file = b2w2-original.json (all = ohne Edition geladen)
static int checkB2w2(const GameData& all, const std::string& file)
{
    int fails = 0;
    auto expect = [&](bool ok, const std::string& what) {
        std::cout << (ok ? "  ok      " : "  FEHLER  ") << what << "\n";
        fails += !ok;
    };
    std::ifstream in(file, std::ios::binary);
    std::stringstream buf;
    buf << in.rdbuf();
    std::string error;
    const auto b2 = GameData::fromJson(buf.str(), &error, "black2");
    const auto w2 = GameData::fromJson(buf.str(), &error, "white2");
    if (!b2 || !w2)
    {
        expect(false, "Daten je Edition lesbar: " + error);
        return 1;
    }

    const GameId idW = identifyGame("IRDD"), idB = identifyGame("IREO");
    expect(idW.key == "white2" && idB.key == "black2" && idW.dataFile == "b2w2-original.json" && idB.dataFile == idW.dataFile
               && identifyGame("CPUD").dataFile == "pt-original.json" && identifyGame("IRAD").dataFile.empty(),
           "Spielcode → Datendatei (S2/W2 eine Datei, S/W noch keine)");
    expect(all.game == "b2w2" && all.generation == 5 && w2->gameName == "Weiß 2" && b2->gameName == "Schwarz 2"
               && all.gameName == "Schwarz 2 / Weiß 2" && w2->variant == "white2",
           "Spiel, Generation, Name je Edition (" + w2->gameName + ", " + b2->gameName + ")");
    expect(all.speciesCount() == 649 && all.moveCount() == 559 && all.abilities.size() == 165 && all.types.size() == 17
               && all.typeChart.size() == 17 && all.natures.size() == 25 && all.machines.size() == 101,
           "649 Pokémon, 559 Attacken, 164 Fähigkeiten, 17 Typen, 25 Wesen, 101 TM/VM");
    expect(all.spriteBase.find("generation-v/black-white/") != std::string::npos, "Sprites aus Schwarz/Weiß: " + all.spriteBase);
    expect(all.species[1].de == "Bisasam" && all.species[494].de == "Victini" && all.species[29].de == "Nidoran♀"
               && all.species[649].categoryDe == "Paläozoikum" && all.moves[53].de == "Flammenwurf"
               && all.types[15].de == "Drachen" && all.items[576].de == "Traumball",
           "deutsche Namen aus der ROM (Victini, Nidoran♀, Drachen, Traumball, Kategorie Genesect „" + all.species[649].categoryDe + "“)");
    expect(all.moves[174].type == 7 && all.moves[237].varPower && all.moves[129].accuracy == 0,
           "Fluch ist Geist, Kraftreserve variabel, Sternschauer trifft immer");
    expect(all.species[1].hiddenAbility == 34 && all.abilities[34].de == "Chlorophyll",
           "versteckte Fähigkeit: Bisasam → Chlorophyll");

    // Formen in Spiel-Reihenfolge: Kyurem 1 = Weiß, 2 = Schwarz (eigene Werte); Arceus 17 Formen ohne „???“
    const SpeciesInfo& ky = all.species[646];
    expect(ky.forms.size() == 2 && ky.forms[0].key == "white" && ky.forms[1].key == "black" && !ky.forms[0].look
               && ky.forms[0].stats[3] == 170 && ky.forms[1].stats[1] == 170 && ky.forms[0].sprite == "10023",
           "Kyurem: Form 1 Weiß (SpAng 170), 2 Schwarz (Ang 170)");
    expect(all.species[493].forms.size() == 16 && all.formIndex(493, 9) == 8 && all.species[493].forms[8].key == "fire"
               && all.species[493].forms[8].types == std::vector<int>{9},
           "Arceus: 16 Formen, Form 9 = Feuer (kein „???“ mehr)");
    expect(all.species[585].forms.size() == 3 && all.species[585].forms[0].look && all.species[585].formDe == "Frühlingsform",
           "Sesokitz: Jahreszeiten als Aussehen-Formen");

    // Fundorte: Picochilla auf Route 4 nur in Weiß 2; Dusselgurr auf Route 20 je Jahreszeit
    auto places = [](const GameData& d, int sp) {
        std::string s;
        for (const EncounterPlace& p : encounterPlaces(d, sp))
        {
            s += p.location + ":";
            for (const EncounterRow& r : p.rows)
                s += " " + r.label + " " + r.detail + " " + r.levels + ";";
            s += "\n";
        }
        return s;
    };
    const std::string minW = places(*w2, 572), minB = places(*b2, 572);
    expect(minW.find("Route 4: Gras 25 % Lv. 14–17;") != std::string::npos && minB.find("Route 4") == std::string::npos,
           "Picochilla: Route 4 nur in Weiß 2");
    expect(places(*w2, 519).find("Route 20: Gras Frühling 25 % · Sommer 5 % · Herbst 25 % · Winter 25 % Lv. 2–4;") != std::string::npos,
           "Dusselgurr Route 20: Jahreszeiten");
    expect(places(*w2, 462).find("P2-Labor: Raschelndes Gras 5 % Lv. 59;") != std::string::npos, "Magnezone: raschelndes Gras im P2-Labor");
    expect(places(*w2, 550).find("Superangel (Blasen)") != std::string::npos, "Barschuft: Superangel (Blasen)");

    // Entwicklungstexte: Orte aus den Daten, Tausch gegen Art
    expect(describeEvolution(all, all.species[133].evolutions[0]) == "Lv.-Up am Moosfelsen (Ewigenwald)"
               && describeEvolution(all, all.species[82].evolutions[0]) == "Lv.-Up in der Elektrolithhöhle"
               && describeEvolution(all, all.species[588].evolutions[0]) == "Tausch gegen Schnuthelm"
               && describeEvolution(all, all.species[616].evolutions[0]) == "Tausch gegen Laukaps",
           "Entwicklungen: Moosfelsen (Ewigenwald), Elektrolithhöhle, Laukaps ↔ Schnuthelm");

    // Fangorte: 0–153, 30001+ (Linktausch), 40001+, 60001+
    const NamePair* l30 = all.metLocation(30002);
    const NamePair* l60 = all.metLocation(60002);
    expect(all.metLocation(17) && all.metLocation(17)->de == "Route 4" && l30 && l30->de == "Linktausch" && l60
               && l60->de == "Betreuerpärchen" && !all.metLocation(154) && !all.metLocation(3),
           "Fangorte: 17 Route 4, 30002 Linktausch, 60002 Betreuerpärchen, 154/3 unbekannt");
    expect(all.levelCaps.size() == 13 && all.levelCaps[1].de == "Mica" && all.levelCaps[12].de == "Champion Lilia"
               && all.levelCaps[7].cap == 51,
           "Level-Caps mit deutschen Namen (Mica, Benson … Champion Lilia)");

    // Seiten-Logik läuft auf den Daten (Pokédex, Typen)
    const nlohmann::json det = views::speciesDetail(*w2, 572, -1);
    expect(det["abilities"].size() == 3 && det["abilities"][2]["hidden"] == true && det["heldItems"] == "Maronbeere (50 %)",
           "Seite: versteckte Fähigkeit + Item mit Chance");
    expect(views::types(*w2).size() == 17 && views::searchSpecies(*w2, "victini").size() == 1, "Typen-Seite, Suche „victini“");

    // ── Rechner Gen 5 (Werte gegen tools/pokehub/check-catch.mjs --gen5 bzw. check-damage.mjs --gen5 geprüft) ──
    {
        CatchInput ci;
        ci.species = 10;   // Raupy, Fangrate 255, Lv 5, volle KP
        ci.level = 5;
        const std::vector<BallChance> balls = catchChances(*w2, ci);
        auto chance = [&](const std::vector<BallChance>& list, const char* key) {
            for (const BallChance& b : list)
                if (b.key == key) return b.probability;
            return -1.0;
        };
        bool safari = false;
        for (const BallChance& b : balls) safari = safari || b.key == "safari-ball";
        expect(balls.size() == 14 && !safari && std::abs(chance(balls, "poke-ball") - 0.4388342945475472) < 1e-12
                   && chance(balls, "nest-ball") == 1.0 && chance(balls, "net-ball") == 1.0,
               "Fang Gen 5: 14 Bälle ohne Safariball, Raupy Lv 5 Pokéball 43,9 % (3 Wackler), Nest-/Netzball sicher");
        ci.species = 570;  // Zorua, Lv 30, halbe KP, schläft, dunkles Gras
        ci.level = 30;
        ci.hpPercent = 50;
        ci.status = CatchStatus::SleepFreeze;
        ci.darkGrass = true;
        const double none = chance(catchChances(*w2, ci), "poke-ball");
        ci.dexCaught = 151;
        const double some = chance(catchChances(*w2, ci), "poke-ball");
        expect(std::abs(none - 0.23749630600500282) < 1e-12 && std::abs(some - 0.46559813825657237) < 1e-12,
               "Fang Gen 5: dunkles Gras + Kritischer Fang hängen an den gefangenen Arten (23,7 % → 46,6 %)");
        // Platin daneben (gleicher Ordner) – dort bleibt alles Gen 4
        std::ifstream ptIn(std::filesystem::path(file).parent_path() / "pt-original.json", std::ios::binary);
        std::stringstream ptBuf;
        ptBuf << ptIn.rdbuf();
        const auto pt = GameData::fromJson(ptBuf.str(), &error);
        CatchInput raupy;
        raupy.species = 10;
        raupy.level = 5;
        expect(pt && catchChances(*pt, raupy).size() == 15 && catchDexSteps(*pt).empty() && catchConditions(*pt).size() == 4
                   && catchDexSteps(*w2).size() == 6 && catchConditions(*w2).size() == 5
                   && catchConditions(*w2)[0].hint == "Flottball ×5" && catchConditions(*pt)[0].hint == "Flottball ×4",
               "Fang: Gen 5 mit Stufen „gefangene Arten“, dunklem Gras, Flottball ×5 – Platin unverändert");

        auto moveId = [&](const char* key) {
            for (const MoveInfo& m : w2->moves)
                if (m.key == key) return m.id;
            return 0;
        };
        const nlohmann::json psyshock = views::damageMove(*w2, moveId("psyshock"));
        const nlohmann::json foul = views::damageMove(*w2, moveId("foul-play"));
        expect(psyshock.value("atkStat", "") == "spa" && psyshock.value("defStat", "") == "def"
                   && foul.value("atkStat", "") == "foeAtk" && foul.value("defStat", "") == "def",
               "Schaden Gen 5: Psychoschock trifft die Verteidigung, Schmarotzer nimmt den Angriff des Ziels");
        auto hasItem = [&](const nlohmann::json& list, const char* key) {
            for (const auto& o : list)
                if (o.value("value", "") == key) return true;
            return false;
        };
        expect(hasItem(views::itemOptions(*w2, 25, false), "eviolite") && !hasItem(views::itemOptions(*w2, 26, false), "eviolite")
                   && hasItem(views::itemOptions(*w2, 26, true), "gem") && pt && !hasItem(views::itemOptions(*pt, 25, true), "gem")
                   && !hasItem(views::itemOptions(*pt, 25, false), "eviolite"),
               "Schaden Gen 5: Evolith nur bei Pikachu (entwickelt sich), Juwel nur in Gen 5");

        DamageInput di;
        di.atk.species = 149;  // Dragoran gegen Dragoran
        di.def.species = 149;
        di.def.ability = "multiscale";
        di.atk.item = "gem";
        di.move = moveId("dragon-claw");
        const DamageResult r = calculateDamage(*w2, di);
        // erster Treffer: Juwel ×1,5 und Multischuppe ×0,5; danach beides weg
        expect(r.ok && r.firstOnly.size() == 2 && r.rolls.back() < r.later.back() && r.later.back() > 0,
               "Schaden Gen 5: Juwel und Multischuppe nur beim ersten Treffer");
        di.atk.item.clear();
        di.def.ability.clear();
        di.def.species = 26;   // Raichu kann sich nicht entwickeln → Evolith wirkt nicht
        const int plain = calculateDamage(*w2, di).rolls.back();
        di.def.item = "eviolite";
        const int raichu = calculateDamage(*w2, di).rolls.back();
        di.def.species = 25;
        const int pikachuEvio = calculateDamage(*w2, di).rolls.back();
        di.def.item.clear();
        expect(raichu == plain && pikachuEvio < calculateDamage(*w2, di).rolls.back(), "Schaden Gen 5: Evolith nur bei Pokémon, die sich entwickeln");
    }

    std::cout << (fails ? std::to_string(fails) + " Fehler" : std::string("Alles ok")) << "\n";
    return fails ? 1 : 0;
}

// ORAS (Gen 6, ORAS Phase 3): Nicos Test-Spielstand „main“ (testspiel/oras/OR-nach-arena2-2026-12-11.main, 2 Orden,
// 5:08) fest geprüft, dazu PK6-Verschlüsselung, Gen-6-Text, Modul-Erkennung, Formen. Feld für Feld gegen PKHeX prüft
// tools/pokehub/check-save5.mjs (auch Zufalls-Spielstände).
static int checkSave6(const GameData& data, const char* mainFile)
{
    int fails = 0;
    auto expect = [&](bool ok, const std::string& what) {
        std::cout << (ok ? "  ok      " : "  FEHLER  ") << what << "\n";
        fails += !ok;
    };
    auto put16 = [](uint8_t* b, size_t o, uint32_t v) { b[o] = uint8_t(v); b[o + 1] = uint8_t(v >> 8); };

    expect(data.generation == 6 && partyMonSize(data) == PK6_PARTY_SIZE && boxMonSize(data) == PK6_BOX_SIZE
               && data.speciesCount() == 721 && data.types.size() == 18 && data.types[17].de == "Fee",
           "Daten Gen 6: 721 Arten, 18 Typen (Fee), Team 260 / Box 232 Byte");
    expect(data.moves.size() > 1 && data.moves[1].de == "Pfund" && data.species[700].de == "Feelinara",
           "Namen wie in ORAS (Pfund, nicht das spätere „Klaps“), Feelinara");
    expect(data.species[646].forms.size() == 2 && data.species[646].forms[0].de == "Weißes Kyurem"
               && data.species[25].forms.size() == 6 && data.species[25].forms[5].key == "cosplay"
               && data.species[6].forms.size() == 2 && data.species[6].forms[0].battleOnly,
           "Formen in Spiel-Reihenfolge: Kyurem 1 = Weiß, Pikachu 6 = Cosplay, Glurak-Mega nur im Kampf");
    const NamePair* home = data.metLocation(170);
    const NamePair* trade = data.metLocation(30001);
    expect(home && home->de == "Wurzelheim" && trade && trade->de == "Linktausch" && !data.metLocation(30000),
           "Fangorte: 170 Wurzelheim, 30001 Linktausch, 30000 leer");

    // Text: ♂/♀ im Privatbereich, Umlaut, Ende 0 (0xFFFF ist kein Ende, sondern Ersatzzeichen)
    {
        const uint16_t w[] = {'N', 0xE08E, 0x00E4, 0xE08F, 0, 'X'};
        uint8_t b[sizeof w];
        for (size_t i = 0; i < 6; i++) put16(b, i * 2, w[i]);
        expect(decodeGen6String(b, sizeof b) == "N\u2642\u00E4\u2640" && decodePkString(data, b, 4) == "N\u2642",
               "Gen-6-Text: ♂/♀ aus 0xE08E/0xE08F, ü/ä, Ende bei 0");
    }

    // Modul und Spiel an der Title-ID
    {
        const GameModule* or1 = moduleForCode("000400000011C400");
        const GameModule* as1 = moduleForCode("000400000011c500");
        const GameId id = identifyGame("000400000011C500");
        expect(or1 && or1 == as1 && or1->key() == "oras" && or1->dataFile() == "oras-original.json"
                   && or1->partyMonSize() == PK6_PARTY_SIZE && !moduleForCode("000400000011C600")
                   && oras::titleCode(0x000400000011C400ULL) == "000400000011C400",
               "Modul „oras“ für OR und AS (auch klein geschrieben), nicht für andere Title-IDs");
        expect(id.key == "alphasapphire" && id.generation == 6 && id.dataFile == "oras-original.json"
                   && identifyGame("CPUD").key == "platinum" && identifyGame("0004000000055D00").key == "x",
               "identifyGame: Alpha Saphir, X; DS-Codes wie bisher");
    }

    std::vector<uint8_t> file = mainFile ? readFile(mainFile) : std::vector<uint8_t>();
    const auto f = checkSaveFileORAS(file.data(), file.size());
    expect(f && f->valid, std::string("Datei gültig (BEEF, alle 58 Block-CRCs): ") + (mainFile ? mainFile : "(keine)"));
    if (!f)
        return 1;
    {
        std::vector<uint8_t> broken = file;
        broken[oras::PARTY + 0x30] ^= 1;
        const auto g = checkSaveFileORAS(broken.data(), broken.size());
        expect(g && !g->valid && g->badBlocks == std::vector<int>{18}, "Ein Byte im Team geändert → Block 18 kaputt");
        expect(!checkSaveFileORAS(file.data(), file.size() - 1), "Falsche Größe → kein ORAS-Spielstand");
    }

    const SaveContents s = readSaveORAS(data, file.data());
    const TrainerInfo& t = s.trainer;
    expect(s.game == "oras" && t.name == "Stelltgeein" && t.tid == 14006 && t.sid == 53701 && t.gender == 0
               && t.language == 5 && file[oras::TRAINER_GAME] == oras::VERSION_OR,
           "Trainer Stelltgeein 14006/53701, Deutsch, Omega Rubin");
    expect(t.playTime.hours == 5 && t.playTime.minutes == 8 && t.playTime.seconds == 26 && t.money == 6202
               && t.badgeCount == 2 && t.badges[0] && t.badges[1],
           "Spielzeit 5:08:26, 6202 Geld, 2 Orden");
    std::vector<int> species, levels;
    for (const Pokemon& m : s.party)
    {
        species.push_back(m.species);
        levels.push_back(m.level);
    }
    expect(species == std::vector<int>{471, 60, 241, 597, 145, 681} && levels == std::vector<int>{14, 13, 14, 15, 17, 14},
           "Team: Glaziola 14, Quapsel 13, Miltank 14, Kastadur 15, Zapdos „Patzer“ 17, Durengard 14");
    if (s.party.size() == 6)
    {
        const Pokemon& g = s.party[0];
        const NamePair* met = data.metLocation(g.metLocation);
        expect(g.key() == "babf624e-14006-53701" && g.nickname == "Glaziola" && !g.nicknamed && g.hp == 20
                   && g.stats[0] == 45 && g.ball == 4 && g.metLevel == 10 && met && met->de == "Faustauhaven"
                   && g.metDate.year == 2026 && g.metDate.month == 11 && g.metDate.day == 16 && g.version == 27,
               "Glaziola: Schlüssel, KP 20/45 (wie Nicos Bild), Pokéball, Faustauhaven Lv. 10, 16.11.2026");
        const Pokemon& z = s.party[4];
        expect(z.nickname == "Patzer" && z.nicknamed && z.metLocation == orasModule().starterMetLocation()
                   && z.metLevel == 5 && !z.eggLocation,
               "Starter (gewürfelt Zapdos „Patzer“): Route 101, Lv. 5 = starterMetLocation");

        // PK6-Verschlüsselung: zurück verschlüsseln ergibt genau die Bytes der Datei
        uint8_t dec[PK6_PARTY_SIZE], enc[PK6_PARTY_SIZE];
        const uint8_t* raw = file.data() + oras::PARTY;
        expect(decodePk6(raw, PK6_PARTY_SIZE, dec) == Pk4Status::Ok, "Team 1: entschlüsselt, Prüfsumme stimmt");
        encryptPk6(dec, PK6_PARTY_SIZE, enc);
        expect(std::memcmp(enc, raw, PK6_PARTY_SIZE) == 0, "Team 1: wieder verschlüsselt = Datei (260 Byte)");
        // Zwischenstände im RAM (offen gelesen) klärt Phase 4 an Nicos Dumps – hier nur leer und kaputt
        uint8_t zero[PK6_PARTY_SIZE] = {}, bad[PK6_PARTY_SIZE];
        std::memcpy(bad, raw, PK6_PARTY_SIZE);
        bad[0x40] ^= 0x55;
        expect(decodePk6(zero, PK6_PARTY_SIZE, enc) == Pk4Status::Empty
                   && decodePk6(bad, PK6_PARTY_SIZE, enc) == Pk4Status::BadChecksum,
               "Leerer Platz → leer, ein Byte geändert → Prüfsumme falsch");
        std::vector<uint8_t> copy(file);
        orasModule().putPartyMon(dec, 2, copy);
        const SaveContents s2 = readSaveORAS(data, copy.data());
        expect(s2.party.size() == 6 && s2.party[2].key() == g.key(), "putPartyMon: Glaziola an Platz 3 eingesetzt");
    }
    std::vector<std::string> boxed;
    for (size_t b = 0; b < s.boxes.size(); b++)
        for (size_t sl = 0; sl < s.boxes[b].mons.size(); sl++)
            if (s.boxes[b].mons[sl])
                boxed.push_back(std::to_string(b + 1) + "/" + std::to_string(sl + 1) + ":" + std::to_string(s.boxes[b].mons[sl]->species));
    std::string boxText;
    for (const std::string& b : boxed) boxText += b + " ";
    expect(s.boxes.size() == 31 && boxText == "1/1:122 1/13:466 1/14:294 2/1:8 3/1:421 " && s.boxes[1].name == "Box 2"
               && s.currentBox == 0 && s.daycare.empty() && s.badSlots.empty(),
           "31 Boxen, 5 Pokémon (Pantimos, Elevoltek, Krakeelo, Schillok, Kinoso), Pension leer (" + boxText + ")");

    // ── ORAS Phase 9: Run-Seite (Orden, Level-Caps, Bosse, Rivale nach Geschlecht, Ruhmeshalle) ──
    {
        const size_t wantFights = data.variant.empty() ? 35 : 27;
        expect(data.levelCaps.size() == 13 && data.fights.size() == wantFights && !data.trainerSprites.empty()
                   && !data.badgeImages[0].empty() && !data.badgeImages[7].empty(),
               "Run-Daten: 13 Level-Caps, " + std::to_string(data.fights.size()) + " Kämpfe, Trainer- & Orden-Bilder");
        if (data.variant == "omegaruby")
            expect(std::none_of(data.fights.begin(), data.fights.end(),
                                [](const Fight& f) { return f.key.find("ARCHIE") != std::string::npos || f.key.find("SHELLY") != std::string::npos; }),
                   "Edition Omega Rubin: nur Team Magma (kein Team Aqua)");
        else if (data.variant == "alphasapphire")
            expect(std::none_of(data.fights.begin(), data.fights.end(),
                                [](const Fight& f) { return f.key.find("MAXIE") != std::string::npos || f.key.find("TABITHA") != std::string::npos; }),
                   "Edition Alpha Saphir: nur Team Aqua (kein Team Magma)");

        const nlohmann::json rp = views::runPage(data, nullptr, &s);
        const nlohmann::json rs = views::runSummary(data, nullptr, &s);
        expect(!t.gameClear && t.rival == "Maike" && rp["next"] == 3 && rp["capLevel"] == 21
                   && rp["fights"][3]["kind"] == "Rivalin" && rp["fights"][3]["name"] == "Maike"
                   && rp["fights"][3]["sprite"].get<std::string>().find("may.png") != std::string::npos
                   && rp["badges"].size() == 8 && rp["badges"][0]["earned"] == true && rp["badges"][1]["earned"] == true
                   && rp["badges"][2]["earned"] == false && rs["cap"]["level"] == 21 && rs["cap"]["name"] == "Walter",
               "Stand nach Arena 2: 2 Orden, nächster Kampf Rivalin Maike (Route 110), Level-Cap 21 (Walter)");

        // Spielerin (gender = 1) → Rivale Brix mit brendan.png
        std::vector<uint8_t> girl(file);
        girl[oras::TRAINER_GENDER] = 1;
        const SaveContents sg = readSaveORAS(data, girl.data());
        const nlohmann::json rpg = views::runPage(data, nullptr, &sg);
        expect(sg.trainer.rival == "Brix" && rpg["fights"][3]["kind"] == "Rivale" && rpg["fights"][3]["name"] == "Brix"
                   && rpg["fights"][3]["sprite"].get<std::string>().find("brendan.png") != std::string::npos,
               "Spielerin: Rivale heißt Brix (brendan.png)");

        // Ruhmeshalle belegt → Champ geschafft, alle Story-Kämpfe erledigt, kein Level-Cap mehr
        std::vector<uint8_t> champ(file);
        champ[oras::BADGES] = 0xFF;
        put16(champ.data(), oras::HALL_OF_FAME, 254);   // Gewaldro in der Ruhmeshalle
        const SaveContents sc = readSaveORAS(data, champ.data());
        const nlohmann::json rpc = views::runPage(data, nullptr, &sc);
        expect(sc.trainer.gameClear && rpc["next"] == int(data.fights.size()) && rpc["capLevel"] == 0,
               "Ruhmeshalle belegt → Champ geschafft, alle " + std::to_string(data.fights.size()) + " Kämpfe erledigt");
    }

    std::cout << (fails ? std::to_string(fails) + " FEHLER\n" : "Alles ok\n");
    return fails ? 1 : 0;
}

// 3DS-RAM-Dump (Azahar-Fork, ram3ds.h) ansehen: Bereichsliste, optional suchen – Text (UTF-16 wie in Gen-6-Spielständen)
// oder mit 0x… ein u32-Wert (z. B. Zeiger auf eine Adresse). Braucht keine Spieldaten:
//   nuzlocke_check dump3ds <datei.ram3ds> [text | 0xWERT]
int dump3ds(const char* file, const char* needle)
{
    ram3ds::Dump dump;
    std::string error;
    if (!ram3ds::read(file, dump, &error))
    {
        std::cerr << error << "\n";
        return 1;
    }
    char line[160];
    std::snprintf(line, sizeof(line), "Title-ID %016llX, %zu Bereiche, %.1f MB", (unsigned long long)dump.titleId,
                  dump.regions.size(), dump.totalBytes() / 1048576.0);
    std::cout << line << "\n";
    for (const ram3ds::Region& r : dump.regions)
    {
        std::snprintf(line, sizeof(line), "  %08X-%08X  %8.2f MB  %-10s %c%c%c", r.base, r.base + r.size() - 1,
                      r.size() / 1048576.0, ram3ds::stateName(r.state), r.perms & 1 ? 'r' : '-', r.perms & 2 ? 'w' : '-',
                      r.perms & 4 ? 'x' : '-');
        std::cout << line << "\n";
    }
    if (!needle)
        return 0;

    // Suchmuster: 0x… = u32 Little Endian (4-Byte-ausgerichtet), sonst Text als UTF-16LE (nur BMP)
    std::vector<uint8_t> pattern;
    const std::string n = needle;
    const bool value = n.size() > 2 && n[0] == '0' && (n[1] == 'x' || n[1] == 'X');
    if (value)
    {
        const uint32_t v = uint32_t(std::stoul(n.substr(2), nullptr, 16));
        for (int i = 0; i < 4; i++)
            pattern.push_back(uint8_t(v >> (8 * i)));
    }
    else
    {
        for (size_t i = 0; i < n.size();)
        {
            const uint8_t c = uint8_t(n[i]);
            uint32_t cp = c;
            int extra = c >= 0xE0 ? 2 : c >= 0xC0 ? 1 : 0;
            cp = extra == 2 ? c & 0x0F : extra == 1 ? c & 0x1F : c;
            for (int k = 1; k <= extra && i + k < n.size(); k++)
                cp = cp << 6 | (uint8_t(n[i + k]) & 0x3F);
            i += 1 + extra;
            pattern.push_back(uint8_t(cp));
            pattern.push_back(uint8_t(cp >> 8));
        }
    }
    int hits = 0;
    for (const ram3ds::Region& r : dump.regions)
    {
        const size_t step = value ? 4 : 2;
        for (size_t off = 0; off + pattern.size() <= r.data.size(); off += step)
        {
            if (std::memcmp(r.data.data() + off, pattern.data(), pattern.size()) != 0)
                continue;
            if (++hits <= 200)
            {
                std::snprintf(line, sizeof(line), "  Treffer %08X (%s +0x%zX)", uint32_t(r.base + off),
                              ram3ds::stateName(r.state), off);
                std::cout << line << "\n";
            }
        }
    }
    std::cout << hits << " Treffer" << (hits > 200 ? " (nur die ersten 200 gezeigt)" : "") << "\n";
    return 0;
}

int main(int argc, char** argv)
{
    if (argc >= 3 && std::string(argv[1]) == "dump3ds")
        return dump3ds(argv[2], argc >= 4 ? argv[3] : nullptr);
    if (argc < 3)
    {
        std::cerr << "Aufruf: nuzlocke_check <daten.json> types\n";
        return 2;
    }
    // <daten.json>#<edition> lädt nur die wilden Pokémon einer Edition (S2/W2: b2w2-original.json#white2)
    std::string dataFile = argv[1], variant;
    if (const size_t hash = dataFile.rfind('#'); hash != std::string::npos)
    {
        variant = dataFile.substr(hash + 1);
        dataFile.resize(hash);
    }
    std::ifstream in(dataFile, std::ios::binary);
    if (!in)
    {
        std::cerr << "Datei nicht lesbar: " << dataFile << "\n";
        return 2;
    }
    std::stringstream buf;
    buf << in.rdbuf();

    std::string error;
    auto data = GameData::fromJson(buf.str(), &error, variant);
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
    if (what == "damage" && argc >= 4)
        return checkDamage(*data, argv[3]);
    if (what == "rom" && argc >= 4)
        return checkRom(*data, argv[3]);
    if (what == "sav" && argc >= 4)
        return checkSave(*data, argv[3], argc >= 5 ? argv[4] : nullptr);
    if (what == "ram" && argc >= 4)
        return checkRam(*data, argv[3]);
    if (what == "scan5" && argc >= 4)
        return scanRam5(*data, argv[3]);
    if (what == "kampf6-test" && argc >= 4)
        return checkKampf6(*data, argv[3]);
    if (what == "live6-test" && argc >= 4)
        return checkLive6(*data, argv[3], argc >= 5 ? argv[4] : nullptr);
    if (what == "scan6" && argc >= 4)
        return scanRam6(*data, argv[3], argc - 4, argv + 4);
    if (what == "record" && argc >= 4)
        return recordDumps(*data, argc - 3, argv + 3);
    if (what == "locator-test" && argc >= 4)
        return checkLocator(argv[3]);
    if (what == "battle-test" && argc >= 4)
        return checkBattle(*data, argv[3]);
    if (what == "tracker-test")
        return checkTracker(*data, argc >= 4 ? argv[3] : nullptr);
    if (what == "run-test")
        return checkRun(*data, argc >= 4 ? argv[3] : nullptr);
    if (what == "encounter-test")
        return checkEncounterRules(*data, argc >= 4 ? argv[3] : nullptr);
    if (what == "kampf-test" && argc >= 4)
        return checkBattles(*data, argv[3]);
    if (what == "map-test")
        return checkMaps(*data, argc >= 4 ? argv[3] : nullptr, argc >= 5 ? argv[4] : nullptr);
    if (what == "fights-test")
        return checkFights(*data, argc >= 4 ? argv[3] : nullptr, argc >= 5 ? argv[4] : nullptr);
    if (what == "soullink" && argc >= 4)
        return checkSoulLink(argv[3]);
    if (what == "duo-test")
        return checkDuo(*data, argc >= 4 ? argv[3] : nullptr);
    if (what == "duoclient-test")
        return checkDuoClient();
    if (what == "b2w2-test")
        return checkB2w2(*data, dataFile);
    if (what == "rom5-test" && argc >= 5)
        return checkRom5(*data, argv[3], argv[4]);
    if (what == "save5-test")
        return checkSave5(*data, argc >= 4 ? argv[3] : nullptr);
    if (what == "save6-test")
        return checkSave6(*data, argc >= 4 ? argv[3] : nullptr);
    if (what == "kampf5-test" && argc >= 4)
        return checkKampf5(*data, argv[3]);
    if (what == "live5-test" && argc >= 4)
        return checkLive5(*data, argv[3], argc >= 5 ? argv[4] : nullptr);
    if (what == "games-test" && argc >= 4)
        return checkGames(*data, argv[3]);
    if (what == "duo-pipe" && argc >= 4)
        return duoPipe(*data, argv[3], argc >= 5 ? argv[4] : nullptr);
    if (what == "duo-preview" && argc >= 5)
        return duoPreview(*data, argv[3], argv[4], argc - 5, argv + 5);
    if (what == "view" && argc >= 4)
    {
        const nlohmann::json args = argc >= 5 ? nlohmann::json::parse(argv[4], nullptr, false) : nlohmann::json::object();
        if (args.is_discarded())
        {
            std::cerr << "Argumente sind kein JSON: " << argv[4] << "\n";
            return 2;
        }
        const nlohmann::json out = views::call(*data, argv[3], args);
        std::cout << out.dump(2) << "\n";
        return out.is_object() && out.contains("error") ? 1 : 0;
    }

    std::cerr << "Unbekannte Prüfung: " << what << "\n";
    return 2;
}
