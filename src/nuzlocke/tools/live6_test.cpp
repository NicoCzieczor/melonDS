// PokéHub Emu – Teil des melonDS-Forks, GPL-3.0
//
// ORAS Phase 4 Teil 2: Live-Spielstand Omega Rubin an Nicos Dumps (azahar/fixtures/oras-*.ram3ds, CLAUDE.md 8.6):
// Spielstand aus den Block-Objekten, Team/Spielzeit/Zone aus GameData, KP im Kampf aus den BattleMons, Locator
// (Titelbild läuft nicht), Run (Fang Trasla, Box-Umzug ist kein Ereignis).
// Aufruf: nuzlocke_check <oras-original.json> live6-test <azahar/fixtures> [<main des Test-Spielstands>]

#include <algorithm>
#include <chrono>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <iostream>
#include <map>
#include <set>
#include <string>
#include <thread>
#include <vector>

#include "nuzlocke/core/battle.h"
#include "nuzlocke/core/duo_state.h"
#include "nuzlocke/core/encounters.h"
#include "nuzlocke/core/game_data.h"
#include "nuzlocke/core/game_module.h"
#include "nuzlocke/core/game_oras.h"
#include "nuzlocke/core/game_platinum.h"
#include "nuzlocke/core/hub_views.h"
#include "nuzlocke/core/locator.h"
#include "nuzlocke/core/ram3ds.h"
#include "nuzlocke/core/run_state.h"
#include "nuzlocke/core/save_oras.h"
#include "nuzlocke/core/session.h"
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
            const NamePair* z27 = data.mapLocation(27);
            const NamePair* z29 = data.mapLocation(29);
            const NamePair* z78 = data.mapLocation(78);
            expect(z27 && z27->de == "Route 104" && z29 && z29->de == "Route 106" && z78 && z78->de == "Granithöhle",
                   "Zonen → Ortsnamen: 27 Route 104, 29 Route 106, 78 Granithöhle");
            expect(death && describeEntry(*death, data) == "Tod: Glaziola (Lv 15) auf Route 104",
                   "Tod mit Ort: " + (death ? describeEntry(*death, data) : std::string("?")));
        }
        else
            std::cout << "  (K.O.-Dumps fehlen – übersprungen)\n";
    }

    std::cout << (fails ? std::to_string(fails) + " Fehler" : std::string("Alles ok")) << "\n";
    return fails ? 1 : 0;
}

// ORAS Phase 4 Teil 3: Kampfart, Ort und Ergebnis an Nicos Kampf-Dumps (CLAUDE.md 8.6 „Kampf“). Zwei Reihen: die alte
// (Trasla gefangen, Granithöhle) und die neue vom selben Spielstand aus (Flucht, Sieg, Trainer, K.O. + Flucht).
// Aufruf: nuzlocke_check <oras-original.json> kampf6-test <azahar/fixtures>
int checkKampf6(const GameData& data, const char* dir)
{
    int fails = 0;
    auto expect = [&](bool ok, const std::string& what) {
        std::cout << (ok ? "  ok      " : "  FEHLER  ") << what << "\n";
        fails += !ok;
    };
    const GameModule& M = orasModule();
    expect(M.knowsBattleResult(), "ORAS kennt den Kampfausgang");

    std::map<std::string, std::vector<uint8_t>> heap;
    for (const char* n : {"titel", "spiel", "kampf-start", "kampf-schaden", "fang", "flucht", "sieg", "trainer",
                          "trainer-sieg", "ko", "ko-danach"})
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

    // ── Reste nach dem Kampf: Ergebnis und Ort direkt ──
    auto rest = [&](const char* n) {
        const auto cands = M.findBattles(heap[n].data(), heap[n].size(), M.findParties(heap[n].data(), heap[n].size()));
        return cands.size() == 1 && !cands[0].active ? cands[0] : BattleCandidate{};
    };
    {
        const BattleCandidate f = rest("fang"), l = rest("flucht"), s = rest("sieg"), t = rest("trainer-sieg");
        expect(f.rawResult == battle::Captured && l.rawResult == battle::PlayerFled && s.rawResult == battle::Win
                   && t.rawResult == battle::Win,
               "Reste nach dem Kampf: Fang → gefangen, Flucht → geflohen, Sieg → gewonnen, Trainer → gewonnen");
        const NamePair* cave = data.metLocation(f.battle.label);
        expect(f.battle.label == 280 && l.battle.label == 280 && s.battle.label == 280 && cave,
               "Ort im Kampf: 280 = " + std::string(cave ? cave->de : "?"));
        expect(f.battle.wild() && !t.battle.wild(), "Wild/Trainer auch im Rest zu erkennen");
    }

    // ── Wie im Spiel: Locator + BattleWatch + Run, jeder Dump mehrmals gelesen ──
    auto series = [&](const std::vector<std::pair<const char*, int>>& steps) {
        Locator loc(M);
        BattleWatch watch(M);
        uint64_t frame = 0;
        std::vector<std::shared_ptr<const LiveBattle>> started, ended;
        for (const auto& [n, times] : steps)
            for (int i = 0; i < times; i++)
            {
                loc.update(heap[n].data(), heap[n].size(), frame += 15);
                if (watch.update(heap[n].data(), heap[n].size(), loc.parties()))
                {
                    if (watch.current() && (started.empty() || started.back() != watch.current()))
                        started.push_back(watch.current());
                    if (watch.ended())
                        ended.push_back(watch.ended());
                }
            }
        return std::make_pair(started, ended);
    };
    auto foe = [&](const LiveBattle& b, size_t i) -> std::optional<Pokemon> {
        return i < b.enemies.size() ? readPokemon(data, b.enemies[i].data(), PK6_PARTY_SIZE) : std::nullopt;
    };

    {
        const auto [started, ended] = series({{"spiel", 2}, {"kampf-start", 2}, {"kampf-schaden", 2}, {"fang", 6}});
        expect(started.size() == 1 && ended.size() == 1, "Reihe 1: ein Kampf begonnen und beendet");
        if (ended.size() == 1)
        {
            const LiveBattle& b = *ended[0];
            const auto m = foe(b, 0);
            expect(b.wild() && !b.doubles() && b.enemies.size() == 1 && m && m->species == 280 && m->level == 10
                       && m->key() == "2086f95f-14006-53701" && b.result == battle::Captured && b.map == 0x4E,
                   "Wildkampf: Trasla Lv 10 (Fang-Schlüssel), Zone 0x4E, gefangen");
            expect(describeBattle(data, b) == "Wildkampf: Trasla (Lv 10) auf Granithöhle – gefangen",
                   "Log: „" + describeBattle(data, b) + "“");
            const auto e = encounterFromBattle(data, b, 1000);
            expect(e && e->kind == "wild" && e->result == "captured" && e->loc == 280 && e->foes.size() == 1
                       && e->foes[0].id == "2086f95f-14006-53701",
                   "Begegnung: wild, gefangen, Ort 280, Trasla");
        }
    }
    {
        const auto [started, ended] = series({{"flucht", 2}, {"sieg", 2}, {"trainer", 2}, {"trainer-sieg", 6},
                                              {"ko", 2}, {"ko-danach", 6}});
        expect(started.size() == 2 && ended.size() == 2,
               "Reihe 2: Reste von Flucht/Sieg zählen nicht, Trainer und K.O.-Kampf begonnen und beendet ("
                   + std::to_string(started.size()) + "/" + std::to_string(ended.size()) + ")");
        if (ended.size() == 2)
        {
            const LiveBattle& t = *ended[0];
            const LiveBattle& k = *ended[1];
            const auto mt = foe(t, 0), mk = foe(k, 0);
            expect(!t.wild() && t.label == 214 && mt && mt->species == 428 && mt->level == 13
                       && t.result == battle::Win && encounterKind(t).empty(),
                   "Trainerkampf (Ort 214): Schlapor Lv 13, gewonnen, keine Begegnung [Ort " + std::to_string(t.label) + ", Art "
                       + std::to_string(mt ? mt->species : -1) + ", " + battle::resultName(t.result) + ", Art „"
                       + encounterKind(t) + "“]");
            expect(k.wild() && k.label == 210 && mk && mk->level == 5 && mk->key() == "c3582b60-14006-53701"
                       && k.result == battle::PlayerFled,
                   "K.O.-Kampf (Ort 210): wildes Pokémon Lv 5, danach geflohen – „" + describeBattle(data, k) + "“");
        }
    }

    // ── Live-Übergang am Kampfende (Nicos Mitschnitt 15.12.): Team-Zeiger 0 bei BS_STATE = 1 + BattleMons vor Live-Team weg ──
    {
        // 1. Rest mit BS_STATE = 1 (ORAS nullt erst die Team-Zeiger, BS_STATE wird erst ≈ 0,5 s später 2)
        std::vector<uint8_t> fangEarly = heap["fang"];
        const auto s = oras::findSave(fangEarly.data(), fangEarly.size());
        const auto rests = s ? oras::findBattleSetups(fangEarly.data(), fangEarly.size(), *s) : std::vector<oras::BattleSetupRef>{};
        if (rests.size() == 1)
            fangEarly[rests[0].offset + oras::BS_STATE] = uint8_t(oras::BS_STATE_RUNNING);
        Locator loc(M);
        BattleWatch watch(M);
        uint64_t frame = 0;
        std::shared_ptr<const LiveBattle> ended;
        auto feed = [&](const std::vector<uint8_t>& buf, int times) {
            for (int i = 0; i < times; i++)
            {
                loc.update(buf.data(), buf.size(), frame += 15);
                if (watch.update(buf.data(), buf.size(), loc.parties()) && watch.ended())
                    ended = watch.ended();
            }
        };
        feed(heap["spiel"], 2);
        feed(heap["kampf-schaden"], 2);
        feed(fangEarly, 2);
        expect(ended && ended->result == battle::Captured,
               "Kampfende mit BS_STATE=1 (Team-Zeiger 0): Ergebnis sofort „gefangen“ statt unbekannt");

        // 2. Kampfende-Übergang: BattleMons schon abgeräumt, BattleSetup steht noch, Live-Team noch auf 20/45 → KP springen nicht zurück
        std::vector<uint8_t> gap = heap["kampf-schaden"];
        // Alle BattleMon-Strukturen im Abbild entfernen (wie ORAS kurz vor der Rückkopie ins Live-Team)
        for (size_t o = 0; o + oras::BM_LEVEL + 1 <= gap.size(); o += 4)
        {
            const uint32_t p = uint32_t(gap[o]) | (uint32_t(gap[o + 1]) << 8) | (uint32_t(gap[o + 2]) << 16)
                               | (uint32_t(gap[o + 3]) << 24);
            const uint16_t sp = uint16_t(gap[o + oras::BM_SPECIES] | (gap[o + oras::BM_SPECIES + 1] << 8));
            const uint16_t maxHp = uint16_t(gap[o + oras::BM_MAX_HP] | (gap[o + oras::BM_MAX_HP + 1] << 8));
            if (p >= oras::RAM_BASE && p - oras::RAM_BASE < gap.size() && sp == 471 && maxHp == 45)
                gap[o + oras::BM_MAX_HP] = 0;
        }
        Locator loc2(M);
        uint64_t f2 = 0;
        for (int i = 0; i < 2; i++) loc2.update(heap["spiel"].data(), heap["spiel"].size(), f2 += 15);
        for (int i = 0; i < 2; i++) loc2.update(heap["kampf-schaden"].data(), heap["kampf-schaden"].size(), f2 += 15);
        for (int i = 0; i < 2; i++) loc2.update(gap.data(), gap.size(), f2 += 15);
        const auto afterGap = loc2.save() ? std::optional<SaveContents>(readLive(data, *loc2.save())) : std::nullopt;
        expect(afterGap && afterGap->party.size() == 6 && afterGap->party[0].hp == 16 && loc2.save()->partyFromBattle[0],
               "Kampfende-Übergang ohne BattleMons: Glaziola bleibt bei 16/45 (kein Rücksprung auf 20/45)");
        for (int i = 0; i < 2; i++) loc2.update(heap["fang"].data(), heap["fang"].size(), f2 += 15);
        const auto afterFang = loc2.save() ? std::optional<SaveContents>(readLive(data, *loc2.save())) : std::nullopt;
        expect(afterFang && afterFang->party[0].hp == 16 && !loc2.save()->partyFromBattle[0],
               "Nach dem Kampf: Glaziola 16/45 direkt aus dem Live-Team");
    }

    // ── Session::onFrameCopy: kopiert nur alle READ_EVERY Frames und findet ORAS im Hintergrund-Thread ──
    {
        Session sess;
        sess.setDataProvider([&](const GameModule&) {
            return std::shared_ptr<const GameData>(&data, [](const GameData*) {});
        });
        sess.setGame(&M);
        int copies = 0;
        auto push = [&](const std::vector<uint8_t>& buf, int reads) {
            for (int r = 0; r < reads; r++)
            {
                const uint64_t before = sess.live().status.reads;
                for (uint64_t f = 0; f < Session::READ_EVERY; f++)
                    sess.onFrameCopy(buf.size(), [&](uint8_t* dst) {
                        copies++;
                        std::memcpy(dst, buf.data(), buf.size());
                    });
                for (int w = 0; w < 200 && sess.live().status.reads == before; w++)
                    std::this_thread::sleep_for(std::chrono::milliseconds(5));
            }
        };
        push(heap["spiel"], 2);
        push(heap["kampf-start"], 2);
        push(heap["fang"], 2);
        for (int w = 0; w < 200 && !sess.run(); w++)
            std::this_thread::sleep_for(std::chrono::milliseconds(5));
        const auto live = sess.live();
        const auto run = sess.run();
        expect(copies == 6, "Session::onFrameCopy kopiert nur bei Lese-Frames (" + std::to_string(copies) + "/6)");
        expect(live.status.state == LiveState::Live && live.save && run && run->fileStem() == "oras-Stelltgeein-14006-53701",
               "Session::onFrameCopy findet ORAS live + legt Run an");

        auto fut = sess.requestRamCopy();
        sess.onFrameCopy(heap["spiel"].size(), [&](uint8_t* dst) {
            copies++;
            std::memcpy(dst, heap["spiel"].data(), heap["spiel"].size());
        });
        const bool got = fut.wait_for(std::chrono::milliseconds(500)) == std::future_status::ready
                         && fut.get().size() == heap["spiel"].size();
        expect(got, "Session::requestRamCopy funktioniert über onFrameCopy");
    }

    // ── ORAS Phase 6: Begegnungen (Ortsliste, Erstbegegnung, Horde, gesperrte Familien, Ansicht) ──
    {
        expect(data.routes.size() == 66 && data.placeAnchors.size() == 26,
               "ORAS-Ortsliste: " + std::to_string(data.routes.size()) + " Routen, "
                   + std::to_string(data.placeAnchors.size()) + " Anker");
        const int r101 = data.routeOfLoc(204), r104 = data.routeOfLoc(210), rCave = data.routeOfLoc(280),
                  rFaust = data.routeOfLoc(174), rVic = data.routeOfLoc(298);
        expect(r101 == 0 && rCave >= 0 && data.routes[size_t(rCave)].name == "Granithöhle"
                   && rVic >= 0 && data.routes[size_t(rVic)].name == "Siegesstraße"
                   && data.routeOfLoc(104) == -1,
               "Routen-Zuordnung: Route 101 vorne, Granithöhle, Hoenn-Siegesstraße (298, nicht Kalos 104)");
        const PlaceAnchor* aRoot = data.anchorOfLoc(170);
        const PlaceAnchor* aLiga = data.anchorOfLoc(202);
        expect(aRoot && aRoot->name == "Wurzelheim" && aRoot->after == -1
                   && aLiga && aLiga->name == "Pokémon Liga" && !data.anchorOfLoc(106),
               "Anker: Wurzelheim vor Route 101, Hoenn-Liga (202, nicht Kalos 106)");

        // Gen 6 Evoli-Familie hat 8 Entwicklungen (inkl. Feelinara 700)
        const Families fams(data);
        const Family* eevee = fams.of(133);
        expect(eevee && eevee->eevee && eevee->ends.size() == 8 && eevee->isEnd(700),
               "Evoli-Familie Gen 6: 8 Endstufen inkl. Feelinara (700)");

        // Echte Dump-Reihe 1 (titel → spiel → kampf-start → fang): Grundstand aus Nicos Run + Trasla-Fang Granithöhle
        Locator loc(M);
        BattleWatch watch(M);
        RunTracker rt;
        uint64_t frame = 0;
        int64_t ms = 1000;
        std::shared_ptr<const LiveBattle> battleStart;
        std::optional<SaveContents> liveAtStart;
        auto step = [&](const char* n, int times) {
            for (int i = 0; i < times; i++)
            {
                loc.update(heap[n].data(), heap[n].size(), frame += 15);
                if (auto rs = loc.runSave())
                {
                    const SaveContents sc = readLive(data, *rs);
                    rt.update(makeSnapshot(sc), ms += 1000, &data);
                    if (std::string(n) == "kampf-start")
                        liveAtStart = sc;
                }
                if (watch.update(heap[n].data(), heap[n].size(), loc.parties()))
                {
                    if (watch.current() && !battleStart)
                        battleStart = watch.current();
                    if (auto e = watch.ended())
                        if (auto enc = encounterFromBattle(data, *e, ms))
                            rt.encounter(*enc);
                }
            }
        };
        step("titel", 2);
        step("spiel", 2);
        // Im Grundstand von Nicos Run: 10 Routen schon vor der App gefangen (u. a. Route 101 Kinoso, Granithöhle Quapsel,
        // Faustauhaven Glaziola), Starter Zapdos „Patzer“ getrennt davon, Route 102 offen
        const int r102 = data.routeOfLoc(206);
        const RunState* runBefore = rt.state();
        expect(runBefore != nullptr, "Run angelegt aus Nicos ORAS-Stand");
        if (runBefore)
        {
            const EncounterEval ev0 = evaluateEncounters(data, *runBefore);
            int caught0 = 0;
            for (const RouteResult& rr : ev0.routes)
                caught0 += rr.state == RouteResult::Caught;
            expect(caught0 == 10 && ev0.routes[size_t(r101)].state == RouteResult::Caught
                       && ev0.routes[size_t(rFaust)].state == RouteResult::Caught
                       && ev0.routes[size_t(rCave)].state == RouteResult::Caught
                       && r102 >= 0 && ev0.routes[size_t(r102)].state == RouteResult::Open,
                   "Grundstand: 10 Orte gefangen (u. a. Route 101, Faustauhaven, Granithöhle), Route 102 offen ("
                       + std::to_string(caught0) + ")");
        }
        step("kampf-start", 2);
        if (rt.state() && liveAtStart && battleStart)
        {
            const auto v = views::routes(data, rt.state(), &*liveAtStart, battleStart.get());
            expect(v["here"] == rCave && v["starter"].is_object() && v["starter"]["species"] == 145
                       && v["battle"].is_object() && v["battle"]["kind"] == "done",
                   "Im Kampf Granithöhle (Quapsel schon im Grundstand): here=Granithöhle, Starter Zapdos, Urteil „schon erledigt“");
        }
        step("kampf-schaden", 2);
        step("fang", 6);
        if (const RunState* runAfter = rt.state())
        {
            const EncounterEval ev1 = evaluateEncounters(data, *runAfter);
            expect(ev1.blocked.count(280) && ev1.blocked.count(282) && ev1.blocked.count(475),
                   "Nach Fang Trasla: Trasla-Familie (inkl. Guardevoir/Galagladi) gesperrt");
        }

        // Frischer Run (Granithöhle noch offen): Erstbegegnung zählt → nach Fang „erledigt“
        if (battleStart)
        {
            RunState fresh;
            fresh.game = "oras";
            const EncounterEval evOpen = evaluateEncounters(data, fresh);
            const BattleVerdict vOpen = judgeBattle(data, evOpen, *battleStart);
            expect(vOpen.kind == BattleVerdict::Counts && vOpen.route == rCave,
                   "Offene Granithöhle: Erstbegegnung Trasla zählt („" + vOpen.text + "“)");
            LiveBattle caught = *battleStart;
            caught.ended = true;
            caught.result = battle::Captured;
            if (auto enc = encounterFromBattle(data, caught, 1500))
            {
                enc->playTime = 50;
                fresh.encounters.push_back(*enc);
            }
            const EncounterEval evDone = evaluateEncounters(data, fresh);
            expect(evDone.routes[size_t(rCave)].state == RouteResult::Caught
                       && judgeBattle(data, evDone, *battleStart).kind == BattleVerdict::RouteDone,
                   "Nach Erstbegegnungs-Fang: Granithöhle gefangen, nächster Kampf „schon erledigt“");
        }

        // Horde (5 Wilde auf Route 101): zählt nicht, Route bleibt offen für den nächsten Einzelkampf
        if (battleStart && !battleStart->enemies.empty())
        {
            LiveBattle horde;
            horde.type = battle::DOUBLES;
            horde.map = 23;   // Route 101
            horde.label = 204;
            horde.enemies.assign(5, battleStart->enemies[0]);
            horde.ended = true;
            horde.result = battle::Win;
            expect(encounterKind(horde) == "horde"
                       && describeBattle(data, horde).rfind("Horde: ", 0) == 0,
                   "Horde (5 Wilde): Art „horde“, Log „Horde: …“");
            RunState rHorde;
            rHorde.game = "oras";
            if (auto enc = encounterFromBattle(data, horde, 2000))
            {
                enc->playTime = 100;
                rHorde.encounters.push_back(*enc);
            }
            const EncounterEval evH = evaluateEncounters(data, rHorde);
            const BattleVerdict vh = judgeBattle(data, evH, horde);
            expect(vh.kind == BattleVerdict::Double && vh.text == "Horde – zählt nicht"
                       && evH.routes[size_t(r101)].state == RouteResult::Open
                       && evH.routes[size_t(r101)].skipped.size() == 1
                       && evH.routes[size_t(r101)].skipped[0].why == "Horde",
                   "Horde auf Route 101 übersprungen → Route 101 bleibt offen");
        }

        // Angeln fehlgeschlagen (Nico 16.12.): BattleSetup + Gegner-Team ohne BattleMons (Kampf startet nie) →
        // darf keinen Kampf und keine verpasste Begegnung auslösen; sobald BattleMons da sind, zählt der Kampf,
        // und in der Abbau-Lücke am Ende (BattleMons vor BattleSetup weg) läuft er sauber weiter bis zum Ergebnis.
        {
            std::vector<uint8_t> preBattle = heap["kampf-start"];
            // Alle BattleMons entfernen (wie ORAS beim Angeln vor dem Kampf bzw. kurz vor Kampfende)
            for (size_t o = 0; o + oras::BM_LEVEL + 1 <= preBattle.size(); o += 4)
            {
                const uint32_t p = uint32_t(preBattle[o]) | (uint32_t(preBattle[o + 1]) << 8)
                                   | (uint32_t(preBattle[o + 2]) << 16) | (uint32_t(preBattle[o + 3]) << 24);
                const uint16_t sp = uint16_t(preBattle[o + oras::BM_SPECIES] | (preBattle[o + oras::BM_SPECIES + 1] << 8));
                const uint16_t maxHp = uint16_t(preBattle[o + oras::BM_MAX_HP] | (preBattle[o + oras::BM_MAX_HP + 1] << 8));
                if (p >= oras::RAM_BASE && p - oras::RAM_BASE < preBattle.size() && sp >= 1 && sp <= data.speciesCount()
                    && maxHp >= 1 && maxHp <= 999)
                    preBattle[o + oras::BM_MAX_HP] = 0;
            }
            Locator lFish(M);
            BattleWatch wFish(M);
            uint64_t fFish = 0;
            int fishStarted = 0, fishEnded = 0, lastRes = battle::Unknown;
            auto feedFish = [&](const std::vector<uint8_t>& buf, int times) {
                for (int i = 0; i < times; i++)
                {
                    lFish.update(buf.data(), buf.size(), fFish += 15);
                    if (wFish.update(buf.data(), buf.size(), lFish.parties()))
                    {
                        if (wFish.current())
                            fishStarted++;
                        if (auto e = wFish.ended())
                        {
                            fishEnded++;
                            lastRes = e->result;
                        }
                    }
                }
            };
            feedFish(heap["spiel"], 2);
            feedFish(preBattle, 6);     // Angel ausgeworfen, Gegner in BattleSetup, aber noch keine BattleMons
            feedFish(heap["spiel"], 6); // Pokémon entkommen → BattleSetup weg, ohne dass ein Kampf lief
            expect(fishStarted == 0 && fishEnded == 0 && !wFish.current(),
                   "Angeln fehlgeschlagen (BattleSetup ohne BattleMons): kein Kampf gestartet, keine verpasste Begegnung");

            // Zweiter Versuch klappt: erst ohne BattleMons (gleiche Team-Signatur!), dann BattleMons da → Kampf startet,
            // übersteht die Abbau-Lücke (ohne BattleMons) und endet sauber mit „gefangen“
            feedFish(preBattle, 4);
            feedFish(heap["kampf-start"], 2);
            const bool runningNow = wFish.current() != nullptr;
            feedFish(preBattle, 6);
            const bool survivedGap = wFish.current() != nullptr && fishEnded == 0;
            feedFish(heap["fang"], 4);
            expect(runningNow && survivedGap && fishStarted == 1 && fishEnded == 1 && lastRes == battle::Captured,
                   "Angeln klappt: Kampf startet erst mit BattleMons, übersteht Abbau-Lücke, endet mit „gefangen“");
        }

        // Reihe 2: K.O.-Kampf auf Route 104 (Thanathora geflohen) → Route 104 verpasst, Familie gesperrt
        {
            const auto [st2, en2] = series({{"ko", 2}, {"ko-danach", 6}});
            RunState r2;
            r2.game = "oras";
            if (en2.size() == 1)
                if (auto enc = encounterFromBattle(data, *en2[0], 3000))
                {
                    enc->playTime = 200;
                    r2.encounters.push_back(*enc);
                }
            const EncounterEval ev2 = evaluateEncounters(data, r2);
            expect(r104 >= 0 && ev2.routes[size_t(r104)].state == RouteResult::Missed
                       && ev2.blocked.count(688) && ev2.blocked.count(689),
                   "Reihe 2 (Thanathora Route 104 geflohen): Route 104 verpasst, Bithora/Thanathora gesperrt");
        }

        // ── ORAS Phase 7: Duo / Soul Link (gleiches Spiel „oras“, Paarbildung nach Hoenn-Fangort, Partner-Tod) ──
        if (const auto ref = oras::findSave(heap["spiel"].data(), heap["spiel"].size()))
        {
            const auto parties = M.findParties(heap["spiel"].data(), heap["spiel"].size());
            const auto cands = M.saveBlocksFrom(parties, heap["spiel"].data(), heap["spiel"].size());
            std::vector<uint8_t> gen, st;
            if (cands.size() == 1 && M.cutSave(heap["spiel"].data(), heap["spiel"].size(), cands[0], gen, st))
            {
                const SaveContents live = readSaveORAS(data, gen.data());
                duo::Side s1 = duo::buildSide(live, nullptr);
                duo::Side s2 = s1;
                s2.name = "Freund";
                s2.tid = 11111;
                s2.sid = 22222;
                for (duo::Mon& m : s2.mons)
                {
                    const size_t dash = m.key.find('-');
                    if (dash != std::string::npos)
                        m.key = m.key.substr(0, dash) + "-11111-22222";
                }
                duo::Shared sh;
                sh.sides[0] = s1;
                sh.sides[1] = s2;
                const duo::Links links = duo::computeLinks(sh);
                const auto page = views::duoPage(data, nlohmann::json{{"state", "connected"}, {"code", "ORAS01"}}, sh, 1, nullptr);
                const auto lv = views::duoLinks(data, sh, 1);
                expect(duo::sameGame(sh) && s1.game == "oras" && page["mismatch"].get<std::string>().empty()
                           && links.result.pairs.size() == s1.mons.size() && lv["pairs"] == int(s1.mons.size())
                           && lv["todo"] == 0,
                       "ORAS Duo: gleiches Spiel „oras“, " + std::to_string(links.result.pairs.size())
                           + " Soul-Link-Paare, 0 offen, kein Mismatch");
                // Partner stirbt (Glaziola Faustauhaven) → Soul-Link-Tod auf eigener Seite
                RunTracker rtDuo;
                rtDuo.update(makeSnapshot(live), 1000, &data);
                sh.sides[1]->mons[0].fate = "dead";
                const duo::LinkFates fates = rtDuo.state() ? duo::soulLinkFates(sh, 1, *rtDuo.state()) : duo::LinkFates{};
                expect(fates.kill.size() == 1 && fates.kill[0].first == s1.mons[0].key
                           && fates.kill[0].second == s2.mons[0].key,
                       "ORAS Duo: Partner-Tod (Faustauhaven) löst Soul-Link-Tod beim eigenen Glaziola aus");
                // Gen-6-Grenzen (Durengard #681, Box 30) + Moveset/Wesen/Fähigkeit/Item überstehen JSON-Roundtrip
                {
                    duo::Side round = s1;
                    if (!round.mons.empty())
                    {
                        round.mons.back().box = 30;
                        round.mons[0].nature = 8;    // Pfiffig (+Vert. −Sp.Ang.)
                    }
                    const auto parsed = duo::sideFromJson(duo::sideToJson(round));
                    bool hasDurengard = false;
                    bool hasBox30 = false;
                    if (parsed)
                    {
                        for (const duo::Mon& m : parsed->mons)
                        {
                            if (m.species == 681)
                                hasDurengard = true;
                            if (m.box == 30)
                                hasBox30 = true;
                        }
                    }
                    expect(parsed && parsed->mons.size() == round.mons.size() && hasDurengard && hasBox30
                               && !parsed->mons[0].moves.empty() && parsed->mons[0].ability > 0 && parsed->mons[0].nature == 8,
                           "ORAS Duo JSON-Roundtrip: Durengard (#681), Box 30, Attacken, Fähigkeit & Wesen erhalten");
                    if (parsed)
                    {
                        duo::Shared sh2;
                        sh2.sides[0] = *parsed;
                        sh2.sides[1] = s2;
                        sh2.sides[1]->mons[0].nature = 0;   // Robust (Neutral)
                        const auto pv = views::duoPage(data, nlohmann::json{{"state", "connected"}}, sh2, 1, nullptr);
                        const auto& my0 = pv["me"]["team"][0];
                        const auto& pt0 = pv["partner"]["team"][0];
                        expect(my0["nature"] == "Pfiffig" && my0["natureEffect"] == "+Vert. −Sp.Ang."
                                   && pt0["natureEffect"] == "Neutral" && !my0["moves"].empty()
                                   && my0["moves"][0].contains("cat") && !my0["ability"].get<std::string>().empty(),
                               "ORAS Duo-Ansicht: Moveset + Kategorie, Fähigkeit und Wesen-Wirkung (+Vert. −Sp.Ang. / Neutral)");
                    }
                }
                // Anderes Spiel (Platin) → Mismatch, keine Paare
                sh.sides[1]->game = "platinum";
                const auto mis = views::duoPage(data, nlohmann::json{{"state", "connected"}}, sh, 1, nullptr);
                expect(!duo::sameGame(sh) && mis["mismatch"].get<std::string>().find("Omega Rubin / Alpha Saphir") != std::string::npos,
                       "ORAS vs. Platin → Mismatch erkannt („" + mis["mismatch"].get<std::string>() + "“)");
            }
            (void)ref;
        }
    }

    std::cout << (fails ? std::to_string(fails) + " Fehler" : std::string("Alles ok")) << "\n";
    return fails ? 1 : 0;
}
