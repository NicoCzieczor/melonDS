// PokéHub Emu – Teil des melonDS-Forks, GPL-3.0
//
// ORAS Phase 4 Teil 2: Live-Spielstand Omega Rubin an Nicos Dumps (azahar/fixtures/oras-*.ram3ds, CLAUDE.md 8.6):
// Spielstand aus den Block-Objekten, Team/Spielzeit/Zone aus GameData, KP im Kampf aus den BattleMons, Locator
// (Titelbild läuft nicht), Run (Fang Trasla, Box-Umzug ist kein Ereignis).
// Aufruf: nuzlocke_check <oras-original.json> live6-test <azahar/fixtures> [<main des Test-Spielstands>]

#include <algorithm>
#include <chrono>
#include <cstdio>
#include <fstream>
#include <iostream>
#include <map>
#include <set>
#include <string>
#include <vector>

#include "nuzlocke/core/game_data.h"
#include "nuzlocke/core/game_module.h"
#include "nuzlocke/core/game_oras.h"
#include "nuzlocke/core/game_platinum.h"
#include "nuzlocke/core/locator.h"
#include "nuzlocke/core/ram3ds.h"
#include "nuzlocke/core/run_state.h"
#include "nuzlocke/core/save_oras.h"
#include "nuzlocke/core/tracker.h"

using namespace nuzlocke;

namespace {

std::vector<uint8_t> readFile6(const std::string& file)
{
    std::ifstream in(file, std::ios::binary);
    return std::vector<uint8_t>((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
}

std::string hpText(const Pokemon& m) { return std::to_string(m.hp) + "/" + std::to_string(m.stats[0]); }

std::string hex8(uint32_t v)
{
    char b[16];
    std::snprintf(b, sizeof b, "0x%08X", v);
    return b;
}

} // namespace

int checkLive6(const GameData& data, const char* dir, const char* mainFile)
{
    int fails = 0;
    auto expect = [&](bool ok, const std::string& what) {
        std::cout << (ok ? "  ok      " : "  FEHLER  ") << what << "\n";
        fails += !ok;
    };
    const GameModule& M = orasModule();
    expect(M.key() == data.game && data.generation == 6 && M.ramBase() == ram3ds::HEAP_BASE,
           "Modul passt zu den Daten (" + data.game + ", Gen " + std::to_string(data.generation) + "), ram[0] = 0x08000000");

    const char* names[] = {"titel", "spiel", "spiel-2", "kampf-start", "kampf-schaden", "fang", "box"};
    std::map<std::string, std::vector<uint8_t>> heap;
    for (const char* n : names)
    {
        ram3ds::Dump d;
        std::string error;
        if (!ram3ds::read(std::string(dir) + "/oras-" + n + ".ram3ds", d, &error))
        {
            expect(false, std::string("Dump oras-") + n + ".ram3ds lesbar: " + error);
            return 1;
        }
        heap[n] = ram3ds::heapImage(d);
    }
    expect(heap["titel"].size() == 0xDF0000 && heap["box"].size() == 0xDF0000,
           "Heap-Abbild 0x08000000–0x08DEFFFF am Stück (" + std::to_string(heap["titel"].size() / 1024) + " KB)");
    auto ram = [&](const char* n) { return heap[n].data(); };
    auto size = [&](const char* n) { return heap[n].size(); };
    const uint32_t B = oras::RAM_BASE;

    // ── Strukturen ──
    {
        const auto s = oras::findSave(ram("titel"), size("titel"));
        const auto g = s ? oras::findGameData(ram("titel"), size("titel"), *s) : std::nullopt;
        const auto p = g ? oras::gameDataParty(ram("titel"), size("titel"), *g) : std::nullopt;
        const auto t = g ? oras::gameDataPlayTime(ram("titel"), size("titel"), *g) : std::nullopt;
        expect(s && B + s->saveData == 0x08C6A9A8 && B + s->beef == 0x08CDCDA8 && s->myStatusObject == 0x08C7D348,
               "Titelbild: SaveData 0x08C6A9A8, „BEEF“ 0x08CDCDA8, MyStatus-Objekt 0x08C7D348");
        expect(s && B + s->blocks[17] == 0x08C7D350 && B + s->blocks[18] == 0x08C7D4CC && B + s->blocks[56] == 0x08C9A144,
               "Blöcke: Trainer 0x08C7D350 (+8), Team 0x08C7D4CC (+4), Boxen 0x08C9A144 (+4)");
        expect(g && B + *g == 0x08C6A770 && p && B + *p == 0x08CF71F0 && t && t->totalSeconds() == 5 * 3600 + 10 * 60 + 48
                   && oras::gameDataZone(ram("titel"), size("titel"), *g) == 0x1D,
               "GameData 0x08C6A770: Team 0x08CF71F0, Spielzeit 5:10:48 (wie gespeichert), Zone 0x1D");
        const auto party = p ? oras::readPokeParty(ram("titel"), size("titel"), *p) : std::nullopt;
        expect(party && party->count == 6 && party->allValid(), "Live-Team: 6 Pokémon, alle lesbar");
        expect(!oras::findBattleSetup(ram("titel"), size("titel"), *s)
                   && oras::findBattleSetup(ram("kampf-start"), size("kampf-start"), *s)
                   && oras::findBattleSetup(ram("kampf-schaden"), size("kampf-schaden"), *s)
                   && !oras::findBattleSetup(ram("fang"), size("fang"), *s),
               "BattleSetup läuft nur in kampf-start/-schaden (nach dem Fang: Team-Zeiger 0)");
        if (auto bs = oras::findBattleSetup(ram("kampf-schaden"), size("kampf-schaden"), *s))
            std::cout << "          BattleSetup bei " << hex8(B + uint32_t(bs->offset)) << "\n";

        // Platin-Dump mit dem ORAS-Modul und umgekehrt: nichts gefunden, kein Absturz
        const std::vector<uint8_t> pt4 = readFile6(std::string(dir) + "/../../melonDS/fixtures/test-phase1.bin");
        if (pt4.size() == 0x400000)
            expect(M.saveBlocksFrom(M.findParties(pt4.data(), pt4.size()), pt4.data(), pt4.size()).empty()
                       && platinumModule()
                              .saveBlocksFrom(platinumModule().findParties(ram("spiel"), size("spiel")), ram("spiel"),
                                              size("spiel"))
                              .empty(),
                   "Platin-Dump mit ORAS-Modul und umgekehrt: kein Spielstand");
    }

    // ── Spielstand zusammensetzen: Titelbild = Datei „main“ (außer Block 10, Figuren auf der Karte) ──
    if (mainFile)
    {
        const std::vector<uint8_t> file = readFile6(mainFile);
        const auto parties = M.findParties(ram("titel"), size("titel"));
        const auto cands = M.saveBlocksFrom(parties, ram("titel"), size("titel"));
        std::vector<uint8_t> general, storage;
        const bool cut = cands.size() == 1 && M.cutSave(ram("titel"), size("titel"), cands[0], general, storage);
        const auto ref = oras::findSave(ram("titel"), size("titel"));
        std::set<int> differ;
        if (cut && ref && file.size() == oras::SAVE_SIZE)
            for (int i = 0; i < oras::BLOCK_COUNT; i++)
                if (!std::equal(general.begin() + long(ref->fileOffsets[size_t(i)]),
                                general.begin() + long(ref->fileOffsets[size_t(i)] + ref->lengths[size_t(i)]),
                                file.begin() + long(ref->fileOffsets[size_t(i)])))
                    differ.insert(i);
        std::string list;
        for (int i : differ)
            list += " " + std::to_string(i);
        expect(cut && file.size() == oras::SAVE_SIZE && differ == std::set<int>{10},
               "Titelbild zusammengesetzt = Datei „main“ in 57 von 58 Blöcken (anders:" + list + ")");
        const auto f = checkSaveFileORAS(general.data(), general.size());
        expect(f && f->badBlocks == std::vector<int>{10}, "Verzeichnis mitkopiert, CRC stimmt außer Block 10");
    }

    // ── Locator über die Reihe (jeder Dump zweimal gelesen, wie im Spiel) ──
    Locator loc(M);
    loc.watchGeneralBytes(M.watchedBytes(data));
    uint64_t frame = 0;
    double slowest = 0;
    auto read = [&](const char* n, int times = 2) {
        for (int i = 0; i < times; i++)
        {
            loc.update(ram(n), size(n), ++frame);
            slowest = std::max(slowest, loc.status().scanMs);
        }
        return loc.save();
    };
    auto contents = [&](const std::shared_ptr<const LiveSave>& s) { return s ? readLive(data, *s) : SaveContents{}; };
    std::vector<std::shared_ptr<const LiveSave>> forRun;
    auto keepRun = [&] {
        if (auto r = loc.runSave(); r && (forRun.empty() || forRun.back() != r))
            forRun.push_back(r);
    };
    auto boxKey = [](const SaveContents& c, int box, int slot) {
        if (box >= int(c.boxes.size()) || slot >= int(c.boxes[size_t(box)].mons.size()) || !c.boxes[size_t(box)].mons[size_t(slot)])
            return std::string();
        return c.boxes[size_t(box)].mons[size_t(slot)]->key();
    };

    auto s = read("titel");
    SaveContents c = contents(s);
    expect(s && s->game == &M && s->address == 0x08C6A9A8 && loc.status().state == LiveState::Live
               && !loc.status().ticking && !loc.runSave(),
           "Titelbild: Spielstand live (0x08C6A9A8), Spielzeit steht → kein Run");
    expect(c.game == "oras" && c.trainer.name == "Stelltgeein" && c.trainer.tid == 14006 && c.trainer.sid == 53701
               && c.party.size() == 6 && c.trainer.playTime.totalSeconds() == 5 * 3600 + 10 * 60 + 48 && c.map == 0x1D,
           "Titelbild: Stelltgeein 14006/53701, 6 im Team, Spielzeit 5:10:48, Zone 0x1D");

    s = read("spiel");
    keepRun();
    c = contents(s);
    expect(loc.status().ticking && loc.runSave() && loc.status().playTime == 5 * 3600 + 10 * 60 + 56,
           "Im Spiel: Spielzeit läuft (5:10:56, aus GameData) → Run zählt");
    s = read("spiel-2");
    keepRun();
    c = contents(s);
    expect(loc.status().playTime == 5 * 3600 + 11 * 60 + 18 && c.party.size() == 6 && c.party[0].species == 471
               && c.party[0].hp == 20,
           "20 s später: 5:11:18, Glaziola " + (c.party.empty() ? std::string("?") : hpText(c.party[0])));

    s = read("kampf-start");
    keepRun();
    c = contents(s);
    bool anyBattle = false;
    for (bool b : s->partyFromBattle)
        anyBattle = anyBattle || b;
    expect(c.party.size() == 6 && c.party[0].hp == 20 && !anyBattle && c.map == 0x4E,
           "Kampfbeginn: Glaziola 20/45, nichts aus dem Kampf, Zone 0x4E (Granithöhle)");
    {
        const auto parties = M.findParties(ram("kampf-start"), size("kampf-start"));
        bool trasla = false;
        for (const PartyCopy& p : parties)
            for (int i = 0; i < p.count; i++)
                if (p.mons[size_t(i)].valid)
                {
                    uint8_t enc[PK6_PARTY_SIZE];   // dec ist entschlüsselt – readPokemon will die Form wie gespeichert
                    encryptPk6(p.mons[size_t(i)].dec.data(), PK6_PARTY_SIZE, enc);
                    auto m = readPokemon(data, enc, PK6_PARTY_SIZE);
                    trasla = trasla || (m && m->species == 280 && m->level == 10 && m->key() == "2086f95f-14006-53701");
                }
        expect(parties.size() == 3 && trasla,
               "Im Kampf 3 Teams (Live, Kampf-Kopie, Gegner): wildes Trasla Lv 10 mit TID/SID des Spielers");
    }

    s = read("kampf-schaden");
    keepRun();
    c = contents(s);
    expect(c.party.size() == 6 && c.party[0].hp == 16 && c.party[0].stats[0] == 45 && s->partyFromBattle[0]
               && !s->partyFromBattle[1],
           "Treffer: Glaziola " + (c.party.empty() ? std::string("?") : hpText(c.party[0]))
               + " aus dem BattleMon (Live-Team steht im Kampf noch auf 20)");
    expect(c.party.size() == 6 && c.party[1].hp == 16 && c.party[3].hp == 12 && c.party[5].hp == 41,
           "übrige KP unverändert: Quapsel 16, Kastadur 12, Durengard 41");

    s = read("fang");
    keepRun();
    c = contents(s);
    anyBattle = false;
    for (bool b : s->partyFromBattle)
        anyBattle = anyBattle || b;
    expect(c.party.size() == 6 && c.party[0].hp == 16 && !anyBattle,
           "Nach dem Kampf: Glaziola 16/45 live im Team (Team-Block selbst steht noch auf 20)");
    expect(boxKey(c, 0, 1) == "2086f95f-14006-53701" && c.boxes[0].mons[1]->metLocation == 280,
           "Gefangen: Trasla in Box 1, Platz 2, Fangort 280");

    s = read("box");
    keepRun();
    c = contents(s);
    expect(c.party.size() == 5 && c.party[0].species == 60 && boxKey(c, 0, 10) == "babf624e-14006-53701",
           "PC: Glaziola in Box 1 (Platz 11), Team 5 (Quapsel vorn)");
    expect(slowest < 25, "Lesen: langsamster Lesevorgang " + std::to_string(slowest) + " ms (14 MB Heap)");
    {
        // Zeiten der Teilschritte im Kampf (nur Info)
        const uint8_t* r = ram("kampf-schaden");
        const size_t n = size("kampf-schaden");
        auto ms = [](auto f) {
            const auto t0 = std::chrono::steady_clock::now();
            for (int i = 0; i < 5; i++)
                f();
            return std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count() / 5;
        };
        const auto save = oras::findSave(r, n);
        char line[200];
        std::snprintf(line, sizeof line,
                      "          Zeiten: findSave %.1f ms, findGameData %.1f, findBattleSetup %.1f, findBattleMons %.1f, "
                      "findParties %.1f",
                      ms([&] { (void)oras::findSave(r, n); }), ms([&] { (void)oras::findGameData(r, n, *save); }),
                      ms([&] { (void)oras::findBattleSetup(r, n, *save); }), ms([&] { (void)oras::findBattleMons(r, n); }),
                      ms([&] { (void)M.findParties(r, n); }));
        std::cout << line << "\n";
    }

    // Neustart aufs Titelbild: Spielstand bleibt live, zählt aber nicht für den Run
    {
        Locator again(M);
        uint64_t f = 0;
        for (const char* n : {"spiel", "spiel", "spiel-2", "spiel-2", "titel", "titel"})
            again.update(ram(n), size(n), ++f);
        expect(again.status().state == LiveState::Live && !again.runSave(),
               "Zurück aufs Titelbild: gilt nicht für den Run");
    }

    // ── Run über die Reihe ──
    {
        RunTracker t;   // ohne Ordner: nichts speichern
        std::vector<RunLogEntry> log;
        int64_t ms = 1000;
        for (const auto& r : forRun)
            for (RunLogEntry& e : t.update(makeSnapshot(readLive(data, *r)), ms += 1000, &data))
                log.push_back(std::move(e));
        const RunState* run = t.state();
        expect(run && run->game == "oras" && run->fileStem() == "oras-Stelltgeein-14006-53701",
               "Run: " + (run ? run->fileStem() : std::string("?")));
        int catches = 0, others = 0;
        const RunLogEntry* caught = nullptr;
        for (const RunLogEntry& e : log)
            if (e.type == "catch") { catches++; caught = &e; }
            else if (e.type != "start" && e.type != "level") others++;
        expect(catches == 1 && caught && caught->id == "2086f95f-14006-53701",
               "genau ein Fang: Trasla (" + (caught ? caught->id : std::string("-")) + ")");
        expect(others == 0, "keine weiteren Ereignisse (kein Tod, Box-Umzug ist kein Verlust)");
    }

    // ── K.O. (Nicos zweite Dump-Reihe, 15.12.2026): Glaziola fällt gegen ein wildes Thanathora ──
    {
        std::map<std::string, std::vector<uint8_t>> h2;
        for (const char* n : {"trainer-sieg", "ko", "ko-danach"})
        {
            ram3ds::Dump d;
            if (ram3ds::read(std::string(dir) + "/oras-" + n + ".ram3ds", d))
                h2[n] = ram3ds::heapImage(d);
        }
        if (h2.size() == 3)
        {
            Locator l2(M);
            l2.watchGeneralBytes(M.watchedBytes(data));
            uint64_t f = 0;
            std::vector<std::shared_ptr<const LiveSave>> runs;
            auto read2 = [&](const char* n) {
                for (int i = 0; i < 2; i++)
                {
                    l2.update(h2[n].data(), h2[n].size(), ++f);
                    if (auto r = l2.runSave(); r && (runs.empty() || runs.back() != r))
                        runs.push_back(r);
                }
                return l2.save() ? readLive(data, *l2.save()) : SaveContents{};
            };
            SaveContents k = read2("trainer-sieg");
            expect(!k.party.empty() && k.party[0].hp == 3 && k.party[0].stats[0] == 47 && k.party[0].level == 15,
                   "Nach dem Trainerkampf: Glaziola Lv 15, " + (k.party.empty() ? std::string("?") : hpText(k.party[0])));
            k = read2("ko");
            expect(!k.party.empty() && k.party[0].hp == 0 && l2.save()->partyFromBattle[0] && k.map == 27,
                   "K.O. im Kampf: Glaziola " + (k.party.empty() ? std::string("?") : hpText(k.party[0]))
                       + " aus dem BattleMon, Zone 27");
            k = read2("ko-danach");
            expect(!k.party.empty() && k.party[0].hp == 0 && !l2.save()->partyFromBattle[0],
                   "Nach dem Kampf: Glaziola 0/47 im Live-Team");
            RunTracker t;
            std::vector<RunLogEntry> log;
            int64_t ms = 1000;
            for (const auto& r : runs)
                for (RunLogEntry& e : t.update(makeSnapshot(readLive(data, *r)), ms += 1000, &data))
                    log.push_back(std::move(e));
            const RunLogEntry* death = nullptr;
            int deaths = 0;
            for (const RunLogEntry& e : log)
                if (e.type == "death")
                {
                    deaths++;
                    death = &e;
                }
            expect(deaths == 1 && death && death->id == "babf624e-14006-53701" && death->map == 27,
                   "Run: genau ein Tod – Glaziola, Zone 27");
        }
        else
            std::cout << "  (K.O.-Dumps fehlen – übersprungen)\n";
    }

    std::cout << (fails ? std::to_string(fails) + " Fehler" : std::string("Alles ok")) << "\n";
    return fails ? 1 : 0;
}
