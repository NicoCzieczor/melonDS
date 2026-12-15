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

    // Nach dem Kampf: Ende spätestens nach 4 Lesevorgängen ohne BattleSetup
    for (int i = 0; i < 6 && !ended; i++)
        s = read("nach-kampf", 1);
    keepRun();
    c = contents(s);
    expect(ended && ended->result == battle::Unknown && !watch.current(),
           "Kampfende erkannt (die Flucht ist in keinem Dump zu sehen → Ergebnis unbekannt)");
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

// Begegnungen S2/W2 Phase 2: Kampfausgang und Begegnungsarten an Nicos Mitschnitt vom 15.12.2026 (CLAUDE.md 8.5
// „Kampfausgang“; fixtures/w2-fang|sieg|flucht|trainer-start|ergebnis|weg.bin – Chaneira gefangen, Azumarill besiegt,
// vor Reshiram geflohen, Trainer Kramurx). Aufruf: nuzlocke_check <b2w2-original.json> kampf5-test <fixtures>
int checkKampf5(const GameData& data, const char* dir)
{
    int fails = 0;
    auto expect = [&](bool ok, const std::string& what) {
        std::cout << (ok ? "  ok      " : "  FEHLER  ") << what << "\n";
        fails += !ok;
    };
    const GameModule& M = b2w2Module();
    const size_t SIZE = 0x400000;
    expect(M.knowsBattleResult(), "S2/W2 kennt den Kampfausgang");
    expect(data.map(b2w2::ZONE_HIDDEN_GROTTO) && data.map(b2w2::ZONE_HIDDEN_GROTTO)->key == "hidden_grotto",
           "Zone 518 = hidden_grotto (Verborgene Lichtung)");

    std::map<std::string, std::vector<uint8_t>> dump;
    for (const char* n : {"fang-start", "fang-ergebnis", "fang-weg", "sieg-start", "sieg-weg", "flucht-start",
                          "flucht-ergebnis", "flucht-weg", "trainer-start", "trainer-weg"})
    {
        dump[n] = readAll(std::string(dir) + "/w2-" + n + ".bin");
        if (dump[n].size() != SIZE)
        {
            expect(false, std::string("Dump w2-") + n + ".bin (4 MB) lesbar");
            return 1;
        }
    }

    // ── Wie im Spiel: Locator + BattleWatch über die ganze Reihe, jeder Dump mehrmals gelesen ──
    Locator loc(M);
    BattleWatch watch(M);
    uint64_t frame = 0;
    std::vector<std::shared_ptr<const LiveBattle>> ended;
    std::shared_ptr<const LiveSave> lastSave, tracked;
    RunTracker run;   // wie Session::trackRun: neuer Stand → Run, beendeter Wildkampf → Begegnung
    int64_t ms = 1000;
    auto read = [&](const char* n, int times) {
        for (int i = 0; i < times; i++)
        {
            loc.update(dump[n].data(), SIZE, frame += 15);
            if (watch.update(dump[n].data(), SIZE, loc.parties()) && watch.ended())
                ended.push_back(watch.ended());
            if (auto r = loc.runSave(); r && r != tracked)
            {
                tracked = r;
                run.update(makeSnapshot(readLive(data, *r)), ms += 1000, &data);
            }
            if (watch.ended())
                if (auto e = encounterFromBattle(data, *watch.ended(), ms += 1000))
                    run.encounter(std::move(*e));
        }
        lastSave = loc.save();
    };
    for (const char* n : {"fang-start", "fang-ergebnis", "fang-weg", "sieg-start", "sieg-weg", "flucht-start",
                          "flucht-ergebnis", "flucht-weg", "trainer-start", "trainer-weg"})
        read(n, std::string(n).find("weg") != std::string::npos ? 6 : 2);

    expect(ended.size() == 4, "vier Kämpfe erkannt und beendet (" + std::to_string(ended.size()) + ")");
    if (ended.size() == 4)
    {
        const LiveBattle& fang = *ended[0];
        const LiveBattle& sieg = *ended[1];
        const LiveBattle& flucht = *ended[2];
        const LiveBattle& trainer = *ended[3];
        expect(fang.result == battle::Captured, std::string("Chaneira: gefangen (") + battle::resultName(fang.result) + ")");
        // Den Sieg sieht man nur, solange Azumarills KP (0) noch in den BattleMons stehen – in keinem Dump
        expect(sieg.result == battle::Unknown, std::string("Azumarill: im Dump kein Ergebnis zu sehen (")
                                                   + battle::resultName(sieg.result) + ")");
        expect(flucht.result == battle::PlayerFled,
               std::string("Reshiram: geflohen (") + battle::resultName(flucht.result) + ")");
        expect(!trainer.wild() && encounterKind(trainer).empty(), "Kramurx: Trainerkampf, keine Begegnung");

        const auto e = encounterFromBattle(data, fang, 1000);
        const NamePair* place = e ? data.metLocation(e->loc) : nullptr;
        expect(e && e->kind == "wild" && e->result == "captured" && e->map == 446 && place && place->de == "Route 20"
                   && e->foes.size() == 1 && e->foes[0].id == "77791928-52661-49893",
               "Begegnung: wild, gefangen, Route 20, Chaneira 77791928-52661-49893");
        const auto f = encounterFromBattle(data, flucht, 2000);
        expect(f && f->result == "fled" && describeBattle(data, flucht) == "Wildkampf: Reshiram (Lv 2) auf Route 20 – geflohen",
               "Log: „" + describeBattle(data, flucht) + "“");
        const SaveContents c = lastSave ? readLive(data, *lastSave) : SaveContents{};
        bool chaneira = false;
        for (const Pokemon& m : c.party)
            chaneira = chaneira || m.key() == "77791928-52661-49893";
        expect(chaneira, "Chaneira steht danach im Team");

        // ── Begegnungen im Run (Phase 3: Ortsliste) ──
        const RunState* r = run.state();
        expect(r && r->encounters.size() == 3, "Run: drei Wildkämpfe als Begegnung (Trainer nicht) – "
                                                   + std::to_string(r ? r->encounters.size() : 0));
        const int route20 = data.routeOfLoc(125);
        expect(route20 >= 0 && data.routes[size_t(route20)].name == "Route 20" && data.routeOfLoc(117) == 0
                   && data.routeOfLoc(40) == data.routeOfLoc(134) && data.routeOfLoc(40) >= 0,
               "Ortsliste: Route 20 da, Eventura City zuerst, Siegesstraße 40 und 134 sind ein Ort");
        if (r && route20 >= 0)
        {
            const EncounterEval ev = evaluateEncounters(data, *r);
            const RouteResult& rr = ev.routes[size_t(route20)];
            expect(rr.state == RouteResult::Caught && rr.monId == "77791928-52661-49893" && rr.later == 2,
                   "Route 20: Erstbegegnung Chaneira gefangen, 2 Begegnungen danach egal (Zustand "
                       + std::to_string(int(rr.state)) + ", " + rr.monId + ", danach " + std::to_string(rr.later)
                       + ", übersprungen " + std::to_string(rr.skipped.size()) + ")");
            expect(ev.blocked.count(113) && blockKind(ev.blocked.at(113)) == "dupe" && !ev.blocked.count(643),
                   "Chaneira-Familie gesperrt (Dupe), Reshiram nicht (nur spätere Begegnung)");
            const BattleVerdict v = judgeBattle(data, ev, flucht);
            expect(v.kind == BattleVerdict::RouteDone, "Kampf auf Route 20 jetzt: „" + v.text + "“");
            const nlohmann::json page = views::routes(data, r, &c, nullptr);
            expect(page.value("here", -1) == route20 && page["rows"].size() == data.routes.size()
                       && page["counts"].value("caught", 0) >= 1,
                   "Seite Begegnungen: „hier“ = Route 20, " + std::to_string(page["rows"].size()) + " Orte");
        }
    }

    // ── Gezielt geänderte Kopien: Ergebnis-Feld, Flags, Stil, Zone (BattleSetup aus dem Fang-Dump) ──
    {
        const std::vector<uint8_t>& base = dump["fang-ergebnis"];
        const auto cands = M.findBattles(base.data(), SIZE, M.findParties(base.data(), SIZE));
        expect(cands.size() == 1 && cands[0].active && cands[0].rawResult == battle::Captured,
               "Fang-Dump: laufender Kampf, Ergebnis-Feld 5 → gefangen");
        const size_t bs = cands.empty() ? 0 : cands[0].battle.address - MAIN_RAM_BASE;
        auto patched = [&](const std::function<void(uint8_t*)>& change) {
            std::vector<uint8_t> r = base;
            change(r.data());
            const auto cs = M.findBattles(r.data(), SIZE, M.findParties(r.data(), SIZE));
            return cs.size() == 1 ? cs[0] : BattleCandidate{};
        };
        auto put32 = [](uint8_t* p, uint32_t v) { for (int i = 0; i < 4; i++) p[i] = uint8_t(v >> (8 * i)); };
        auto result = [&](uint32_t v) { return patched([&](uint8_t* r) { put32(r + bs + b2w2::BS_RESULT, v); }).rawResult; };
        expect(result(3) == battle::PlayerFled && result(4) == battle::EnemyFled && result(0) == battle::Lose
                   && result(2) == battle::Draw && result(7) == battle::Unknown,
               "Ergebnis-Feld 3/4/0/2/7 → geflohen / Gegner geflohen / verloren / unentschieden / offen");
        expect(result(1) == battle::Unknown, "Ergebnis-Feld 1 bei Chaneira 9/22 → noch offen (steht ab Kampfbeginn drin)");
        // Sieg: Chaneiras KP im BattleMon auf 0 (BattleMon = zeigt auf Chaneira in der Kampf-Kopie, gleiche Art)
        const BattleCandidate win = patched([&](uint8_t* r) {
            put32(r + bs + b2w2::BS_RESULT, 1);
            const auto parties = M.findParties(r, SIZE);
            for (const PartyCopy& p : parties)
                for (int k = 0; k < p.count; k++)
                    if (p.mons[size_t(k)].valid && p.mons[size_t(k)].key == cands[0].battle.firstKey)
                    {
                        const uint32_t at = MAIN_RAM_BASE + uint32_t(p.offset + 8 + size_t(k) * PK5_PARTY_SIZE);
                        for (size_t o = 0; o + b2w2::BM_SIZE <= SIZE; o += 4)
                            if (r[o] == uint8_t(at) && r[o + 1] == uint8_t(at >> 8) && r[o + 2] == uint8_t(at >> 16)
                                && r[o + 3] == uint8_t(at >> 24) && r[o + b2w2::BM_SPECIES] == 113)
                                r[o + b2w2::BM_HP] = r[o + b2w2::BM_HP + 1] = 0;
                    }
        });
        expect(win.rawResult == battle::Win, "Ergebnis-Feld 1 und Chaneira 0 KP → gewonnen");

        auto kind = [&](uint32_t flags, uint32_t style, int zone) {
            const BattleCandidate c = patched([&](uint8_t* r) {
                put32(r + bs + b2w2::BS_FLAGS, flags);
                put32(r + bs + b2w2::BS_STYLE, style);
                r[bs + b2w2::BS_ZONE] = uint8_t(zone);
                r[bs + b2w2::BS_ZONE + 1] = uint8_t(zone >> 8);
            });
            return encounterKind(c.battle);
        };
        expect(kind(0, 0, 446) == "wild", "normaler Wildkampf: zählt");
        expect(kind(b2w2::SETUP_FLAG_FISHING, 0, 446) == "wild" && kind(b2w2::SETUP_FLAG_EFFECT_ENCOUNTER, 0, 446) == "wild"
                   && kind(b2w2::SETUP_FLAG_DARK_GRASS, 0, 446) == "wild",
               "Angeln, Phänomen, dunkles Gras einzeln: zählen normal (Nico 15.12.)");
        expect(kind(b2w2::SETUP_FLAG_DARK_GRASS, 1, 446) == "double", "Doppelkampf im dunklen Gras: zählt nicht");
        expect(kind(b2w2::SETUP_FLAG_LEGENDARY, 0, 446) == "static" && kind(b2w2::SETUP_FLAG_N_POKEMON, 0, 446) == "static"
                   && kind(b2w2::SETUP_FLAG_DREAM, 0, 446) == "static" && kind(b2w2::SETUP_FLAG_DISGUISED, 0, 446) == "static",
               "Legendär, N, Traum, getarnt: frei wie Statics");
        expect(kind(0, 0, b2w2::ZONE_HIDDEN_GROTTO) == "static", "Verborgene Lichtung: frei wie Statics (Nico 15.12.)");
        expect(kind(b2w2::SETUP_FLAG_ROAMING, 0, 446) == "roamer", "Wanderer: frei");
    }

    std::cout << (fails ? std::to_string(fails) + " Fehler" : std::string("Alles ok")) << "\n";
    return fails ? 1 : 0;
}
