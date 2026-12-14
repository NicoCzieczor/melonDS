// PokéHub Emu – Teil des melonDS-Forks, GPL-3.0
//
// S2/W2 Phase 5: Live-Spielstand Schwarz 2 / Weiß 2 an Nicos Dumps (fixtures/w2-*.bin, Inhalt CLAUDE.md 14
// „Forschungsnotizen“ 14.12.2026): Spielmodul, Locator (Spielzeit/Zone aus GameData, Titelbild läuft nicht), KP im
// Kampf aus den BattleMons, Kampf erkennen, Run (Starter, Tod mit Ort, Box), Seiten-JSON mit Cresselias kaputtem Namen,
// Session. Aufruf: nuzlocke_check <b2w2-original.json> live5-test <fixtures> [<W2-Run-main.sav>]

#include <atomic>
#include <chrono>
#include <fstream>
#include <functional>
#include <iostream>
#include <map>
#include <string>
#include <thread>
#include <vector>

#include "nuzlocke/core/battle.h"
#include "nuzlocke/core/encounters.h"
#include "nuzlocke/core/game_b2w2.h"
#include "nuzlocke/core/game_data.h"
#include "nuzlocke/core/game_module.h"
#include "nuzlocke/core/game_platinum.h"
#include "nuzlocke/core/hub_views.h"
#include "nuzlocke/core/locator.h"
#include "nuzlocke/core/run_state.h"
#include "nuzlocke/core/save_b2w2.h"
#include "nuzlocke/core/session.h"
#include "nuzlocke/core/tracker.h"
#include "nuzlocke/third_party/nlohmann/json.hpp"

using namespace nuzlocke;

namespace {

std::vector<uint8_t> readAll(const std::string& file)
{
    std::ifstream in(file, std::ios::binary);
    return std::vector<uint8_t>((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
}

std::string hp(const Pokemon& m) { return std::to_string(m.hp) + "/" + std::to_string(m.stats[0]); }

} // namespace

int checkLive5(const GameData& data, const char* dir, const char* savFile)
{
    int fails = 0;
    auto expect = [&](bool ok, const std::string& what) {
        std::cout << (ok ? "  ok      " : "  FEHLER  ") << what << "\n";
        fails += !ok;
    };
    const GameModule& M = b2w2Module();
    expect(M.key() == data.game && M.dataFile() == "b2w2-original.json" && data.generation == 5,
           "Modul passt zu den Daten (" + data.game + ", Gen " + std::to_string(data.generation) + ")");

    const char* names[] = {"titel", "spiel", "route", "kampf-start", "kampf-schaden", "kampf-ko", "nach-kampf", "box"};
    std::map<std::string, std::vector<uint8_t>> dump;
    for (const char* n : names)
    {
        dump[n] = readAll(std::string(dir) + "/w2-" + n + ".bin");
        if (dump[n].size() != 0x400000)
        {
            expect(false, std::string("Dump w2-") + n + ".bin (4 MB) lesbar");
            return 1;
        }
    }
    auto ram = [&](const char* n) { return dump[n].data(); };
    const size_t SIZE = 0x400000;

    // ── Strukturen ──
    {
        const auto t = b2w2::findSaveData(ram("titel"), SIZE);
        expect(t && MAIN_RAM_BASE + t->area == 0x02205544 && MAIN_RAM_BASE + t->saveData == 0x02204FA4,
               "Titelbild: SaveData 0x02204FA4 → Spielstand 0x02205544");
        expect(t && !b2w2::findGameData(ram("titel"), SIZE, *t), "Titelbild: noch keine GameData");
        const auto s = b2w2::findSaveData(ram("spiel"), SIZE);
        const auto g = s ? b2w2::findGameData(ram("spiel"), SIZE, *s) : std::nullopt;
        const auto pt = g ? b2w2::gameDataPlayTime(ram("spiel"), SIZE, *g) : std::nullopt;
        expect(g && MAIN_RAM_BASE + *g == 0x0223B290 && pt && pt->totalSeconds() == 3 * 3600 + 57 * 60 + 23
                   && b2w2::gameDataZone(ram("spiel"), SIZE, *g) == 448,
               "Im Spiel: GameData 0x0223B290, Spielzeit 3:57:23, Zone 448");
        const auto parties = b2w2::findParties(ram("kampf-ko"), SIZE);
        expect(b2w2::findBattleSetup(ram("kampf-ko"), SIZE, *g, parties).has_value()
                   && !b2w2::findBattleSetup(ram("nach-kampf"), SIZE, *g, b2w2::findParties(ram("nach-kampf"), SIZE)),
               "BattleSetup im Kampf da, danach weg");
        // Platin-Dump mit dem S2/W2-Modul (und umgekehrt): nichts gefunden, kein Absturz
        const std::vector<uint8_t> pt4 = readAll(std::string(dir) + "/test-phase1.bin");
        if (pt4.size() == SIZE)
            expect(M.saveBlocksFrom(M.findParties(pt4.data(), SIZE), pt4.data(), SIZE).empty()
                       && platinumModule().saveBlocksFrom(platinumModule().findParties(ram("spiel"), SIZE), ram("spiel"),
                                                          SIZE).empty(),
                   "Platin-Dump mit S2/W2-Modul und umgekehrt: kein Spielstand");
    }

    // ── Locator + BattleWatch über die Reihe (jeder Dump mindestens zweimal gelesen, wie im Spiel) ──
    Locator loc(M);
    loc.watchGeneralBytes(M.watchedBytes(data));   // wie Session: Ortswechsel ist ein neuer Stand
    BattleWatch watch(M);
    uint64_t frame = 0;
    std::shared_ptr<const LiveBattle> started, ended;
    double slowest = 0;
    auto read = [&](const char* n, int times = 2) {
        for (int i = 0; i < times; i++)
        {
            loc.update(ram(n), SIZE, ++frame);
            slowest = std::max(slowest, loc.status().scanMs);
            if (watch.update(ram(n), SIZE, loc.parties()))
            {
                if (watch.current()) started = watch.current();
                if (watch.ended()) ended = watch.ended();
            }
        }
        return loc.save();
    };
    auto contents = [&](const std::shared_ptr<const LiveSave>& s) { return s ? readLive(data, *s) : SaveContents{}; };
    std::vector<std::shared_ptr<const LiveSave>> forRun;   // was Session an den Run gäbe (runSave)
    auto keepRun = [&] {
        if (auto r = loc.runSave(); r && (forRun.empty() || forRun.back() != r))
            forRun.push_back(r);
    };

    auto s = read("titel");
    SaveContents c = contents(s);
    expect(s && s->game == &M && loc.status().state == LiveState::Live && !loc.status().ticking && !loc.runSave(),
           "Titelbild: Spielstand live, Spielzeit steht → kein Run");
    expect(c.game == "b2w2" && c.trainer.name == "Nico" && c.trainer.tid == 52661 && c.trainer.sid == 49893
               && c.party.size() == 4 && c.trainer.playTime.totalSeconds() == 3 * 3600 + 56 * 60 + 23 && c.map == 448,
           "Titelbild: Nico 52661/49893, 4 im Team, gespeicherte Spielzeit 3:56:23, gespeicherte Zone 448");

    s = read("spiel");
    keepRun();
    c = contents(s);
    const NamePair* here = data.mapLocation(c.map);
    expect(loc.status().ticking && loc.runSave() && loc.status().playTime == 3 * 3600 + 57 * 60 + 23,
           "Weiter: Spielzeit aus GameData läuft (3:57:23) → Run zählt");
    expect(c.map == 448 && here && here->de == "Vapydro City", "Ort: Zone 448 = " + (here ? here->de : std::string("?")));
    // Story-Kämpfe aus dem Live-Stand (Orden + Skript-Flags im RAM, S2/W2 Phase 6): wie in der .sav
    {
        std::string done;
        for (bool b : c.fightsDone) done += b ? '1' : '0';
        expect(done == "11100000000000000000000" && !c.trainer.gameClear && c.trainer.rival == "Melvin",
               "Live: Rivale, Dausing-Hof, Cheren geschafft, nicht durchgespielt, Rivale Melvin");
    }

    s = read("route");
    keepRun();
    c = contents(s);
    here = data.mapLocation(c.map);
    expect(c.map == 446 && here && here->de == "Route 20", "Ortswechsel: Zone 446 = " + (here ? here->de : std::string("?")));

    s = read("kampf-start");
    keepRun();
    c = contents(s);
    bool anyBattle = false;
    for (bool b : s->partyFromBattle)
        anyBattle = anyBattle || b;
    expect(c.party.size() == 4 && c.party[0].hp == 64 && !anyBattle, "Kampfbeginn: Cresselia 64/64, nichts aus dem Kampf");
    expect(started && started->wild() && !started->doubles() && started->map == 446 && started->enemies.size() == 1,
           "Kampf erkannt: Wildkampf, einzeln, Zone 446, 1 Gegner");
    if (started && !started->enemies.empty())
    {
        auto foe = readPokemon(data, started->enemies[0].data(), partyMonSize(data));
        expect(foe && data.species[size_t(foe->species)].de == "Lampi" && foe->level == 3
                   && foe->tid == 52661 && started->firstKey && foe->key() == "8af161bf-52661-49893",
               "Gegner: Lampi Lv 3 mit TID/SID des Spielers (Fang-Schlüssel schon im Kampf)");
        expect(describeBattle(data, *started) == "Wildkampf: Lampi (Lv 3) auf Route 20",
               "Log: „" + describeBattle(data, *started) + "“");
    }

    s = read("kampf-schaden");
    keepRun();
    c = contents(s);
    expect(c.party[0].hp == 63 && s->partyFromBattle[0] && !s->partyFromBattle[1],
           "Treffer: Cresselia " + hp(c.party[0]) + " live aus dem BattleMon (Kampf-Kopien laufen nicht mit)");
    {
        const nlohmann::json v = views::live(data, "live", s.get(), &c);
        bool dumps = true;
        try { (void)v.dump(); } catch (...) { dumps = false; }
        expect(dumps && v.value("location", "") == "Route 20" && v.value("inBattle", false)
                   && v["party"][0].value("hp", -1) == 63,
               "Seiten-JSON: Route 20, „Kampf läuft“, KP 63, kaputter Name lässt sich als JSON schreiben");
    }

    s = read("kampf-ko");
    keepRun();
    c = contents(s);
    expect(c.party[1].hp == 0 && c.party[1].stats[0] == 37 && s->partyFromBattle[1],
           "K.O.: Pantimos " + hp(c.party[1]) + " (nicht 1/37 aus der umsortierten Kampf-Kopie)");
    expect(c.party[0].hp == 63 && c.party[2].hp == 41 && c.party[3].hp == 32,
           "übrige KP: Cresselia " + hp(c.party[0]) + ", Dragonir " + hp(c.party[2]) + ", Galapaflos " + hp(c.party[3]));

    // Nach dem Kampf: Ende spätestens nach 4 Lesevorgängen ohne BattleSetup (Ergebnis kennt S2/W2 nicht mehr)
    for (int i = 0; i < 6 && !ended; i++)
        s = read("nach-kampf", 1);
    keepRun();
    c = contents(s);
    expect(ended && ended->result == battle::Unknown && !watch.current(), "Kampfende erkannt (Ergebnis unbekannt)");
    anyBattle = false;
    for (bool b : s->partyFromBattle)
        anyBattle = anyBattle || b;
    expect(c.party[1].hp == 0 && c.party[0].hp == 63 && !anyBattle, "nach dem Kampf: Spielstand hat das Ergebnis (Pantimos 0/37)");

    s = read("box");
    keepRun();
    c = contents(s);
    bool boxed = false;
    if (!c.boxes.empty())
        for (const auto& m : c.boxes[0].mons)
            boxed = boxed || (m && m->key() == "ffd7af41-52661-49893");
    here = data.mapLocation(c.map);
    expect(c.party.size() == 3 && boxed && here && here->de == "Vapydro City",
           "PC: Galapaflos in Box 1, Team 3, Ort Vapydro City (Pokémon-Center)");
    expect(slowest < 25, "Lesen schnell genug: langsamster Lesevorgang " + std::to_string(slowest) + " ms");

    // Reset → Titelbild: gleicher Spielstand an derselben Stelle, Spielzeit lief dort schon – gilt trotzdem nicht als
    // laufend (sonst bekäme der Run den neu geladenen, älteren Stand vom Titelbild)
    {
        Locator again(M);
        uint64_t f = 0;
        for (const char* n : {"route", "route", "box", "box", "titel", "titel"})
            again.update(ram(n), SIZE, ++f);
        expect(again.status().state == LiveState::Live && !again.status().ticking && !again.runSave(),
               "Reset aufs Titelbild: Spielstand bleibt live, zählt aber nicht für den Run");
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
        expect(run && run->game == "b2w2" && run->fileStem() == "b2w2-Nico-52661-49893" && run->mons.size() == 4,
               "Run: b2w2-Nico-52661-49893, 4 Pokémon im Grundstand");
        const RunMon* cres = nullptr;
        if (run)
            if (auto it = run->mons.find("e3497d03-52661-49893"); it != run->mons.end())
                cres = &it->second;
        expect(cres && cres->origin == MonOrigin::Starter, "Cresselia (Eventura City, Lv 5) ist der Starter");
        int deaths = 0, others = 0;
        const RunLogEntry* death = nullptr;
        for (const RunLogEntry& e : log)
            if (e.type == "death") { deaths++; death = &e; }
            else if (e.type != "start" && e.type != "level") others++;
        expect(deaths == 1 && death && death->id == "2125a654-52661-49893" && death->map == 446,
               "genau ein Tod: Pantimos, auf Zone 446");
        if (death)
            expect(describeEntry(*death, data).find("auf Route 20") != std::string::npos,
                   "Log: „" + describeEntry(*death, data) + "“");
        expect(others == 0, "keine weiteren Ereignisse (Box-Umzug ist kein Fang/Verlust)");
        if (run && cres)
        {
            RunState back;
            const bool ok = runFromJson(runToJson(*run), back);
            const auto b = back.mons.find("e3497d03-52661-49893");
            // Cresselia hat das Spitznamen-Bit nicht (der Zeichensalat steht im Namensfeld, wie im Spiel) → im Run
            // heißt es nach der Art; der Salat erscheint nur auf der Team-Seite (wie im Spiel)
            expect(ok && b != back.mons.end() && b->second.nick == cres->nick && back.game == "b2w2"
                       && back.log.size() == 0 && back.mons.size() == run->mons.size(),
                   "Run-Datei: speichern/laden (Protokoll steht in events.jsonl), Cresselia ohne Spitzname");
            const nlohmann::json sum = views::runSummary(data, run, &c);
            expect(sum.contains("cap") && sum["cap"].value("level", 0) == 18 && sum["cap"].value("name", "") == "Mica",
                   "Level-Cap nach 1 Orden: Mica, Lv 18");
        }
    }

    // ── .sav: gespeicherte Zone ──
    if (savFile)
    {
        const std::vector<uint8_t> file = readAll(savFile);
        const auto f = readSaveFileB2W2(file.data(), file.size());
        const SaveContents sc = f ? readSaveB2W2(data, f->save.data()) : SaveContents{};
        const NamePair* at = data.mapLocation(sc.map);
        expect(f && f->valid && sc.map == 448 && at && at->de == "Vapydro City",
               ".sav: gespeichert in Zone 448 (Vapydro City), alle gelesenen Blöcke gültig");
    }

    // ── Session: Titelbild → Weiter → Route, Kampf ──
    {
        Session session;
        std::atomic<int> asked{0};
        session.setDataProvider([&](const GameModule& g) -> std::shared_ptr<const GameData> {
            asked++;
            return g.key() == data.game ? std::shared_ptr<const GameData>(&data, [](const GameData*) {}) : nullptr;
        });
        session.setGame(&M);
        const uint32_t mask = SIZE - 1;
        auto runUntil = [&](const char* n, const std::function<bool()>& done) {
            for (int i = 0; i < 3000; i++)
            {
                if (done())
                    return true;
                session.onFrame(ram(n), mask);
                if (i % 15 == 14)
                    std::this_thread::sleep_for(std::chrono::milliseconds(5));
            }
            return done();
        };
        auto live = [&] { const Session::Live l = session.live(); return l.save && l.status.state == LiveState::Live; };
        expect(runUntil("titel", live) && !session.live().status.ticking && asked == 1,
               "Session: Titelbild gefunden, Spielzeit steht, Daten einmal geholt");
        expect(runUntil("spiel", [&] { return session.live().status.playTime == 3 * 3600 + 57 * 60 + 23; })
                   && runUntil("route", [&] { return session.live().status.ticking; }),
               "Session: nach „Weiter“ läuft die Spielzeit");
        expect(runUntil("kampf-schaden", [&] { return session.battle() != nullptr; })
                   && session.battle()->map == 446,
               "Session: Kampf erkannt");
        expect(runUntil("kampf-schaden", [&] {
                   const auto l = session.live();
                   return l.save && l.save->partyFromBattle[0];
               }),
               "Session: KP aus dem Kampf im Live-Stand");
        expect(session.run() && session.run()->game == "b2w2", "Session: Run läuft (ohne Ordner, nur im Speicher)");
    }

    std::cout << (fails ? std::to_string(fails) + " Fehler" : std::string("Alles ok")) << "\n";
    return fails ? 1 : 0;
}
