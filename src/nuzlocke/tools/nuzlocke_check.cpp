// PokéHub Emu – Teil des melonDS-Forks, GPL-3.0
//
// Prüfwerkzeug ohne Oberfläche: rechnet mit nuzlocke-core und gibt Ergebnisse als JSON aus.
// Ein Node-Skript (tools/pokehub/check-*.mjs) vergleicht sie mit der Logik des Hubs.
//
//   nuzlocke_check <daten.json> types   → Wirkung jedes Angriffstyps gegen jede Typ-Kombination
//   nuzlocke_check <daten.json> sav <datei.sav | ram.bin offset>   → Trainer, Team, Boxen, Pension als JSON

#include <cstdio>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>

#include "nuzlocke/core/catch_calc.h"
#include "nuzlocke/core/damage_calc.h"
#include "nuzlocke/core/game_data.h"
#include "nuzlocke/core/pk4.h"
#include "nuzlocke/core/rom_data.h"
#include "nuzlocke/core/save_block.h"
#include "nuzlocke/core/type_calc.h"

#include <cstdlib>
#include <iterator>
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
    }
    std::cout << "{\"code\":\"" << rep.gameCode << "\",\"species\":" << rep.speciesChanged << ",\"learnsets\":" << rep.learnsetsChanged
              << ",\"evolutions\":" << rep.evolutionsChanged << ",\"moves\":" << rep.movesChanged << ",\"wild\":" << rep.wildChanged
              << ",\"evYield\":" << ev << ",\"heldItems\":" << held << ",\"hatch\":" << hatch << ",\"friendship\":" << friend_
              << ",\"forms\":" << forms << ",\"firstWildDiff\":" << firstWild << "}\n";
    return 0;
}

// Pokémon als JSON – Feldnamen wie readPK4 in Hub pt-save.js, damit check-save.mjs direkt vergleichen kann
static nlohmann::json monJson(const GameData& data, const Pokemon& m)
{
    auto date = [](const Pk4Date& d) { return d.year ? nlohmann::json{d.year, d.month, d.day} : nlohmann::json(); };
    auto loc = [&](int id) { const NamePair* n = data.metLocation(id); return n ? n->de : std::string(); };
    return {
        {"key", m.key()}, {"pid", m.pid}, {"species", m.species}, {"form", m.form}, {"item", m.item}, {"tid", m.tid},
        {"sid", m.sid}, {"exp", m.exp}, {"friendship", m.friendship}, {"ability", m.ability}, {"language", m.language},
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
    if (offsetText)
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

    const SaveContents s = readSaveBlocks(data, bytes.data() + general, bytes.data() + storage);
    const TrainerInfo& t = s.trainer;
    nlohmann::json out = {
        {"generalOffset", general}, {"storageOffset", storage}, {"checksums", checks}, {"currentBox", s.currentBox},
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
        for (const auto& m : b.slots)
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
    if (what == "damage" && argc >= 4)
        return checkDamage(*data, argv[3]);
    if (what == "rom" && argc >= 4)
        return checkRom(*data, argv[3]);
    if (what == "sav" && argc >= 4)
        return checkSave(*data, argv[3], argc >= 5 ? argv[4] : nullptr);

    std::cerr << "Unbekannte Prüfung: " << what << "\n";
    return 2;
}
