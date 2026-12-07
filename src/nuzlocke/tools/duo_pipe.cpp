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
//   stdout: {"a":"http",…} · {"a":"wsOpen","conn","url"} · {"a":"wsSend","conn","text"} · {"a":"wsClose","conn"}
//           {"a":"status",…} bei jeder sichtbaren Änderung · {"a":"log","text"}

#include <fstream>
#include <iostream>
#include <sstream>
#include <string>

#include "nuzlocke/core/duo_client.h"
#include "nuzlocke/core/game_data.h"
#include "nuzlocke/core/log.h"
#include "nuzlocke/core/save_block.h"

using json = nlohmann::json;
using namespace nuzlocke;

namespace {

void out(const json& j)
{
    std::cout << j.dump() << std::endl;   // sofort raus (Node liest zeilenweise)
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
        std::ifstream in(savFile, std::ios::binary);
        const std::vector<uint8_t> file((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
        const auto blocks = findSaveFileBlocks(file.data(), file.size());
        if (!blocks)
        {
            std::cerr << "Spielstand nicht lesbar: " << savFile << "\n";
            return 2;
        }
        const SaveContents live = readSaveBlocks(data, file.data() + blocks->general, file.data() + blocks->storage);
        side = duo::buildSide(live, nullptr);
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
            client.tick(in.value("now", 0LL));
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
        flush();
    }
    return 0;
}
