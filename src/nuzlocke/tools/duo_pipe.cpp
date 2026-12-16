// PokéHub Emu – Teil des melonDS-Forks, GPL-3.0
//
// nuzlocke_check <daten.json> duo-pipe <store.json | -> [<spielstand.sav>]
//   Der echte Duo-Client (core/duo_client) ohne Oberfläche: Eingaben als JSON-Zeilen auf stdin, Anfragen als
//   JSON-Zeilen auf stdout. Netz macht tools/pokehub/duo-partner.mjs (fetch + WebSocket) – so läuft derselbe Code wie
//   in den Apps echt gegen Supabase, z. B. als Testpartner für die Android-App (Schritt 7c).
//
//   stdin:  {"t":"tick","now":ms} · {"t":"http","id":n,"status":s,"body":"…"} · {"t":"wsOpened","conn":n}
//           {"t":"wsMsg","conn":n,"text":"…"} · {"t":"wsClosed","conn":n}
//           {"t":"create"} · {"t":"join","code":"…"} · {"t":"leave"} · {"t":"quit"}
//           {"t":"hp","slot":i,"hp":n,"battle":true|false}   KP eines Team-Pokémon setzen
//           {"t":"heal"}                                      alle KP voll, Kampf vorbei
//           {"t":"faint","slot":i}                             KP 0 (Kampf läuft)
//           {"t":"hit","slot":i,"dmg":n}                       KP um n senken (Kampf läuft)
//           {"t":"as","name":"…","tid":n,"sid":n}              als anderer Trainer auftreten (Schlüssel der eigenen Fänge
//                                                             werden umgeschrieben) – der Testpartner benutzt sonst
//                                                             denselben Spielstand wie die App = gleiche Schlüssel (7d)
//           {"t":"demo"}                                      eigenes Hoenn-Testteam einsetzen (Gewaldro, Brutalanda,
//                                                             Magnayen, Pelipper, Stolloss, Guardevoir) – Fangorte
//                                                             bleiben aus dem Spielstand für echte Soul-Link-Paare
//           {"t":"dead","slot":i} · {"t":"box","slot":i}      Team-Pokémon tot · in Box 1 legen
//           {"t":"release","slot":i} · {"t":"shiny","slot":i} Team-Pokémon freilassen (verschwunden) · Shiny machen
//           {"t":"revive","slot":i}                            Tod zurücknehmen (wie „Zurücknehmen“ in der App)
//           {"t":"block","species":n}                          Art n als gesperrt melden (Phase 8, „Test-Sperre“)
//   Soul-Link-Tod wie in der App (duo::soulLinkFates): stirbt beim Partner ein verknüpftes Pokémon, stirbt das eigene
//   mit; lebt es wieder, lebt das eigene wieder mit; nimmt der Partner einen Tod im Duo zurück, lebt es wieder.
//   stdout: {"a":"http",…} · {"a":"wsOpen","conn","url"} · {"a":"wsSend","conn","text"} · {"a":"wsClose","conn"}
//           {"a":"status",…} bei jeder sichtbaren Änderung · {"a":"log","text"}

#include <fstream>
#include <optional>
#include <iostream>
#include <sstream>
#include <string>

#include "nuzlocke/core/duo_client.h"
#include "nuzlocke/core/encounters.h"
#include "nuzlocke/core/tracker.h"
#include "nuzlocke/core/game_data.h"
#include "nuzlocke/core/hub_views.h"
#include "nuzlocke/core/log.h"
#include "nuzlocke/core/run_state.h"
#include "nuzlocke/core/save_b2w2.h"
#include "nuzlocke/core/save_block.h"
#include "nuzlocke/core/save_oras.h"

using json = nlohmann::json;
using namespace nuzlocke;

namespace {

void out(const json& j)
{
    std::cout << j.dump() << std::endl;   // sofort raus (Node liest zeilenweise)
}

// Spielstand der Daten lesen (Gen 6: ORAS „main“, Gen 5: S2/W2, sonst Platin). nullopt = kein Spielstand dieses Spiels
std::optional<SaveContents> readSavFile(const GameData& data, const char* savFile)
{
    std::ifstream in(savFile, std::ios::binary);
    const std::vector<uint8_t> file((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
    if (data.generation >= 6)
    {
        const auto f = checkSaveFileORAS(file.data(), file.size());
        if (!f || !f->valid)
            return std::nullopt;
        return readSaveORAS(data, file.data());
    }
    if (data.generation >= 5)
    {
        const auto f = readSaveFileB2W2(file.data(), file.size());
        if (!f)
            return std::nullopt;
        return readSaveB2W2(data, f->save.data());
    }
    const auto blocks = findSaveFileBlocks(file.data(), file.size());
    if (!blocks)
        return std::nullopt;
    return readSaveBlocks(data, file.data() + blocks->general, file.data() + blocks->storage);
}

json statusJson(const duo::Client& c)
{
    json sides = json::array();
    for (const auto& s : c.shared().sides)
    {
        if (!s)
        {
            sides.push_back(nullptr);
            continue;
        }
        json team = json::array();
        for (const duo::Mon& m : s->mons)
            if (m.area == "team")
                team.push_back(std::to_string(m.species) + " " + std::to_string(m.hp) + "/" + std::to_string(m.maxHp));
        sides.push_back({{"name", s->name}, {"mons", s->mons.size()}, {"team", team}});
    }
    const duo::Links l = duo::computeLinks(c.shared());
    return {{"a", "status"}, {"status", c.status()}, {"sides", sides}, {"pairs", l.result.pairs.size()},
            {"pins", c.shared().pins.size()},
            {"partnerLive", c.partnerLive() ? duo::liveToJson(*c.partnerLive()) : json()}};
}

} // namespace

int duoPipe(const GameData& data, const char* store, const char* savFile)
{
    Log::setEcho([](const std::string& text) { std::cout << json{{"a", "log"}, {"text", text}}.dump() << std::endl; });

    duo::Side side;
    bool haveSide = false;
    if (savFile)
    {
        const auto read = readSavFile(data, savFile);
        if (!read)
        {
            std::cerr << "Spielstand nicht lesbar: " << savFile << "\n";
            return 2;
        }
        const SaveContents& live = *read;
        side = duo::buildSide(live, nullptr);
        // Gesperrte Arten wie in der App (Phase 8): der Spielstand als Grundstand eines Runs → alle Familien Dupe
        RunTracker run;
        run.update(makeSnapshot(live), 0);
        if (run.state())
            side.blocked = evaluateEncounters(data, *run.state()).groups;
        haveSide = true;
    }

    duo::Client client({duo::HUB_SUPABASE_URL, duo::HUB_SUPABASE_ANON_KEY, std::string(store) == "-" ? "" : store});
    bool battle = false;
    auto flush = [&, last = uint64_t(0)]() mutable {
        for (const duo::Request& r : client.takeRequests())
        {
            switch (r.kind)
            {
            case duo::Request::Kind::Http:
                out({{"a", "http"}, {"id", r.id}, {"method", r.method}, {"url", r.url}, {"headers", r.headers}, {"body", r.body}});
                break;
            case duo::Request::Kind::WsOpen:
                out({{"a", "wsOpen"}, {"conn", r.id}, {"url", r.url}});
                break;
            case duo::Request::Kind::WsSend:
                out({{"a", "wsSend"}, {"conn", r.id}, {"text", r.body}});
                break;
            case duo::Request::Kind::WsClose:
                out({{"a", "wsClose"}, {"conn", r.id}});
                break;
            }
        }
        if (client.revision() != last)
        {
            last = client.revision();
            out(statusJson(client));
        }
    };
    // Soul-Link-Tod wie die App: eigenen „Run“ (hier: die Seite) nachziehen, wenn sich der geteilte Stand ändert
    uint64_t fatesSeen = 0;
    long long lastNow = 0;   // letzte Uhrzeit aus „tick“ (für Todeszeiten)
    auto soulLink = [&]() {
        if (!haveSide || !client.inSession() || client.revision() == fatesSeen)
            return;
        fatesSeen = client.revision();
        RunState run;
        run.name = side.name;
        run.tid = side.tid;
        run.sid = side.sid;
        for (const duo::Mon& m : side.mons)
        {
            RunMon rm;
            rm.id = m.key;
            rm.fate = m.fate == "dead" ? MonFate::Dead : m.fate == "gone" ? MonFate::Gone : MonFate::Alive;
            rm.linkPartner = m.linkDeath;
            rm.deathMs = m.deathMs;
            run.mons[m.key] = rm;
        }
        const duo::LinkFates f = duo::soulLinkFates(client.shared(), client.mySlot(), run);
        bool changed = false;
        for (duo::Mon& m : side.mons)
        {
            for (const auto& [key, partner] : f.kill)
                if (m.key == key)
                {
                    m.fate = "dead";
                    m.deathLevel = m.level;
                    m.linkDeath = partner;
                    m.deathMs = lastNow;
                    changed = true;
                    out({{"a", "log"}, {"text", "Soul Link: " + key + " stirbt mit (Partner " + partner + " tot)"}});
                }
            for (const std::string& key : f.revive)
                if (m.key == key)
                {
                    m.fate = "alive";
                    m.linkDeath.clear();
                    m.deathMs = 0;
                    changed = true;
                    out({{"a", "log"}, {"text", "Soul Link: " + key + " lebt wieder (Partner lebt)"}});
                }
            for (const std::string& key : f.reviveAsked)
                if (m.key == key)
                {
                    m.fate = "alive";
                    m.linkDeath.clear();
                    m.deathMs = 0;
                    m.hp = m.maxHp;
                    changed = true;
                    out({{"a", "log"}, {"text", "Duo: " + key + " – Tod vom Partner zurückgenommen"}});
                }
        }
        if (changed)
            client.setMySide(side, battle);
    };
    auto teamMon = [&](int slot) -> duo::Mon* {
        int i = 0;
        for (duo::Mon& m : side.mons)
            if (m.area == "team" && i++ == slot)
                return &m;
        return nullptr;
    };

    std::string line;
    bool started = false;
    while (std::getline(std::cin, line))
    {
        const json in = json::parse(line, nullptr, false);
        if (!in.is_object())
            continue;
        const std::string t = in.value("t", "");
        if (t == "tick")
        {
            lastNow = in.value("now", 0LL);
            client.tick(lastNow);
            if (!started && haveSide)
                client.setMySide(side, false);
            started = true;
        }
        else if (t == "http")
            client.httpDone(in.value("id", 0), in.value("status", 0), in.value("body", ""));
        else if (t == "wsOpened")
            client.wsOpened(in.value("conn", 0));
        else if (t == "wsMsg")
            client.wsMessage(in.value("conn", 0), in.value("text", ""));
        else if (t == "wsClosed")
            client.wsClosed(in.value("conn", 0));
        else if (t == "create")
            client.create();
        else if (t == "join")
            client.join(in.value("code", ""));
        else if (t == "leave")
            client.leave();
        else if (t == "quit")
        {
            flush();
            break;
        }
        else if (haveSide && t == "as")
        {
            const std::string oldTail = "-" + std::to_string(side.tid) + "-" + std::to_string(side.sid);
            side.tid = in.value("tid", 11111);
            side.sid = in.value("sid", 22222);
            side.name = in.value("name", "Testpartner");
            const std::string newTail = "-" + std::to_string(side.tid) + "-" + std::to_string(side.sid);
            for (duo::Mon& m : side.mons)
            {
                const size_t p = m.key.find(oldTail);   // PID-TID-SID[#n], die PID hat kein „-“
                if (m.own && p != std::string::npos)
                    m.key.replace(p, oldTail.size(), newTail);
            }
            if (started)
                client.setMySide(side, battle);
        }
        else if (haveSide && t == "demo")
        {
            // Eigenes Hoenn-Team statt Klon: Fangorte/Bälle/Datum bleiben aus dem Spielstand für echte Soul-Link-Paare
            struct DemoMon
            {
                int species, level, gender, hp, maxHp, status, nature, ability, item;
                const char* nick;
                int moves[4];
            };
            const int kissMove = data.generation >= 6 ? 577 : 345;   // Diebeskuss (Gen 6) / Zauberblatt (Gen 4/5)
            const int moxieAb = data.generation >= 5 ? 153 : 22;     // Hochmut (Gen 5+) / Bedroher (Gen 4)
            const DemoMon team[6] = {
                {254, 24, 0, 62, 71, 0,    13, 65,      239, "Klinge", {348, 228, 98, 72}},
                {373, 23, 0, 41, 82, 0x40, 3,  22,      158, "Draco",  {225, 29,  44, 43}},
                {262, 21, 1, 64, 64, 0,    2,  moxieAb, 240, "Fang",   {242, 336, 28, 33}},
                {279, 22, 1, 58, 58, 0,    15, 51,      0,   "Möwe",   {352, 17,  182, 48}},
                {306, 25, 0, 16, 78, 0,    8,  5,       234, "Panzer", {442, 317, 189, 106}},
                {282, 22, 1, 60, 60, 0,    10, 36,      253, "Luna",   {60,  kissMove, 347, 104}},
            };
            for (int slot = 0; slot < 6; slot++)
            {
                duo::Mon* m = teamMon(slot);
                if (!m)
                    continue;
                const DemoMon& dm = team[slot];
                m->species = dm.species;
                m->form = 0;
                m->nick = dm.nick;
                m->level = dm.level;
                m->gender = dm.gender;
                m->egg = false;
                m->hp = dm.hp;
                m->maxHp = dm.maxHp;
                m->status = dm.status;
                m->nature = dm.nature;
                m->ability = dm.ability;
                m->item = dm.item;
                m->moves.clear();
                m->pp.clear();
                m->ppUps.clear();
                for (int mv : dm.moves)
                {
                    if (mv <= 0 || mv >= int(data.moves.size()))
                        continue;
                    m->moves.push_back(mv);
                    const int pp = data.moves[mv].pp;
                    m->pp.push_back(slot == 0 && mv == 348 ? std::max(0, pp - 3) : pp);
                    m->ppUps.push_back(0);
                }
            }
            if (started)
                client.setMySide(side, battle);
        }
        else if (haveSide && (t == "dead" || t == "box" || t == "release" || t == "shiny" || t == "revive"))
        {
            if (duo::Mon* m = teamMon(in.value("slot", 0)))
            {
                if (t == "dead")
                {
                    m->fate = "dead";
                    m->deathLevel = m->level;
                    m->deathMs = lastNow;
                    m->hp = 0;
                }
                else if (t == "revive")
                {
                    m->fate = "alive";
                    m->linkDeath.clear();
                    m->deathMs = 0;
                    m->hp = m->maxHp;
                }
                else if (t == "box")
                {
                    m->area = "box";
                    m->box = 0;
                    m->slot = 29;
                }
                else if (t == "release")
                {
                    m->fate = "gone";
                    m->area = "none";
                }
                else
                    m->shiny = true;
                client.setMySide(side, battle);
            }
        }
        else if (haveSide && t == "block")
        {
            const int species = in.value("species", 0);
            if (species >= 1 && species <= data.speciesCount())
            {
                side.blocked.push_back({species, "Test-Sperre", {species}});
                client.setMySide(side, battle);
            }
        }
        else if (haveSide && (t == "hp" || t == "faint" || t == "heal" || t == "hit"))
        {
            if (t == "heal")
            {
                battle = false;
                for (duo::Mon& m : side.mons)
                    if (m.area == "team")
                        m.hp = m.maxHp;
            }
            else if (duo::Mon* m = teamMon(in.value("slot", 0)))
            {
                battle = t == "faint" ? true : in.value("battle", true);
                const int hp = t == "faint" ? 0 : t == "hit" ? m->hp - in.value("dmg", 1) : in.value("hp", m->hp);
                m->hp = std::clamp(hp, 0, m->maxHp);
            }
            client.setMySide(side, battle);
        }
        soulLink();
        flush();
    }
    return 0;
}

// ── Vorschau für Bildschirmfotos (7e2): beide Seiten aus einer .sav ──────────────────────────────────────────────
// nuzlocke_check <daten> duo-preview <.sav> <aus.json> [befehle …]
// Platz 1 = Spielstand („du“), Platz 2 = derselbe Spielstand als „Testpartner“ (11111/22222, wie duo-partner --other).
// Befehle ändern den Partner (Team-Platz 1–6): box3 dead2 release4 shiny5 revive2; mit „my“ davor die eigene Seite
// (mydead1). Ergebnis { status, mySlot, shared } – PokeHubEmu rechnet im Foto-Modus daraus Seite und Paare und
// führt Paar-Knöpfe darauf aus (POKEHUB_SHOT_DUO=<aus.json>, statt der echten Verbindung).
int duoPreview(const GameData& data, const char* savFile, const char* outFile, int argc, char** argv)
{
    const auto read = readSavFile(data, savFile);
    if (!read)
    {
        std::cerr << "Spielstand nicht lesbar: " << savFile << "\n";
        return 2;
    }
    const SaveContents& live = *read;
    duo::Side me = duo::buildSide(live, nullptr);
    duo::Side partner = me;
    {
        const std::string oldTail = "-" + std::to_string(partner.tid) + "-" + std::to_string(partner.sid);
        partner.tid = 11111;
        partner.sid = 22222;
        partner.name = "Testpartner";
        const std::string newTail = "-11111-22222";
        for (duo::Mon& m : partner.mons)
        {
            const size_t p = m.key.find(oldTail);
            if (m.own && p != std::string::npos)
                m.key.replace(p, oldTail.size(), newTail);
        }
    }

    for (int i = 0; i < argc; i++)
    {
        std::string cmd = argv[i];
        duo::Side* side = &partner;
        if (cmd.rfind("my", 0) == 0)
        {
            side = &me;
            cmd = cmd.substr(2);
        }
        const size_t digit = cmd.find_first_of("0123456789");
        if (digit == std::string::npos)
            continue;
        const std::string what = cmd.substr(0, digit);
        const int slot = std::atoi(cmd.c_str() + digit) - 1;
        duo::Mon* m = nullptr;
        int n = 0;
        for (duo::Mon& x : side->mons)
            if (x.area == "team" && n++ == slot)
                m = &x;
        if (!m)
            continue;
        if (what == "dead")
        {
            m->fate = "dead";
            m->deathLevel = m->level;
            m->deathMs = 1800000000000LL + i;
            m->hp = 0;
        }
        else if (what == "box")
        {
            m->area = "box";
            m->box = 0;
            m->slot = 29;
        }
        else if (what == "release")
        {
            m->fate = "gone";
            m->area = "none";
        }
        else if (what == "shiny")
            m->shiny = true;
    }

    duo::Shared shared;
    shared.sides[0] = me;
    shared.sides[1] = partner;
    const json status = {{"state", "online"}, {"busy", ""}, {"error", ""}, {"code", "VORSCH"}, {"lastCode", "VORSCH"},
                         {"slot", 1}, {"partnerOnline", true}, {"pending", false}};
    // Die App rechnet daraus Seite und Paare selbst (und kann Paar-Knöpfe in der Vorschau ausführen)
    const json result = {{"status", status}, {"mySlot", 1}, {"shared", duo::sharedToJson(shared)}};
    std::ofstream o(outFile, std::ios::binary);
    o << result.dump();
    std::cout << "Vorschau geschrieben: " << outFile << " (" << views::duoLinks(data, shared, 1)["todo"] << " offen)\n";
    return o ? 0 : 1;
}
