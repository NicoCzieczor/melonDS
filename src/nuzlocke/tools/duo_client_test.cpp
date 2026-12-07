// PokéHub Emu – Teil des melonDS-Forks, GPL-3.0
//
// nuzlocke_check <daten.json> duoclient-test
//   duo_client gegen einen nachgebauten Supabase-Server – ohne Netz. Nachgebaut sind Auth (anonyme Anmeldung,
//   Token auffrischen mit Rotation), die RPCs aus Hub supabase/duo-setup.sql (gleiche Regeln: Plätze, Übernahme nach
//   2 min, rev, Fehlversuche) und Realtime (phx_join mit Token, Heartbeat, postgres_changes nur an Mitglieder,
//   Presence, Broadcast ohne Echo). Szenarien: erstellen, beitreten, KP live, Speichern nach Takt, Konflikt →
//   zusammenführen, Netz weg, Token abgelaufen/ungültig, Neustart, Website-Session, voll/unbekannt, Heartbeat, Verlassen.

#include <algorithm>
#include <filesystem>
#include <iostream>
#include <map>
#include <memory>
#include <set>
#include <string>
#include <tuple>
#include <vector>

#include "nuzlocke/core/duo_client.h"
#include "nuzlocke/core/duo_state.h"

using json = nlohmann::json;
using namespace nuzlocke;
using namespace nuzlocke::duo;
namespace fs = std::filesystem;

namespace {

const std::string BASE = "https://test.supabase.co";

struct Fake
{
    long long now = 1800000000000LL;    // Unix-ms
    std::set<int> down;                 // Clients ohne Netz (HTTP 0, WebSocket geht nicht auf)
    bool heartbeatsDead = false;
    bool deliverChanges = true;
    int flaky = 0;                      // so viele Anfragen scheitern mit 526 (Cloudflare, kam echt vor)
    int signups = 0, refreshes = 0, saves = 0, conflicts = 0, unauthorized = 0;
    int counter = 0;

    struct User { std::string id, access, refresh; long long expiresAt = 0; };
    std::vector<User> users;
    struct Member { std::string user; long long lastSeen = 0; };
    struct Sess { std::string id, code; json state; long long rev = 1; std::map<int, Member> members; };
    std::vector<Sess> sessions;
    std::map<std::string, std::vector<long long>> attempts;

    struct Sock { int client = -1, conn = 0; std::string topic, user, key, phxRef; json meta; bool joined = false; };
    std::vector<Sock> socks;
    std::vector<std::tuple<int, int, std::string>> outbox;   // (Client, Verbindung, Text)
    std::map<int, int> wsOpens;                              // Client → Anzahl geöffneter Verbindungen

    User* userByAccess(const std::string& t)
    {
        for (User& u : users)
            if (!t.empty() && u.access == t)
                return &u;
        return nullptr;
    }
    Sess* sessById(const std::string& id)
    {
        for (Sess& s : sessions)
            if (s.id == id)
                return &s;
        return nullptr;
    }
    static int slotOf(const Sess& s, const std::string& user)
    {
        for (const auto& kv : s.members)
            if (kv.second.user == user)
                return kv.first;
        return 0;
    }
    json newTokens(User& u)
    {
        counter++;
        u.access = "acc-" + std::to_string(counter);
        u.refresh = "ref-" + std::to_string(counter);
        u.expiresAt = now + 3600 * 1000;
        return {{"access_token", u.access}, {"token_type", "bearer"}, {"expires_in", 3600},
                {"expires_at", u.expiresAt / 1000}, {"refresh_token", u.refresh}, {"user", {{"id", u.id}}}};
    }
    static std::pair<int, std::string> err(int status, const std::string& message)
    {
        return {status, json{{"code", "P0001"}, {"details", nullptr}, {"hint", nullptr}, {"message", message}}.dump()};
    }

    std::pair<int, std::string> http(int client, const Request& r)
    {
        if (down.count(client))
            return {0, ""};
        if (flaky > 0)
        {
            flaky--;
            return {526, R"({"title":"Error 526: Invalid SSL certificate","status":526})"};
        }
        if (r.url.rfind(BASE, 0) != 0)
            return {404, ""};
        const std::string path = r.url.substr(BASE.size());
        std::string bearer;
        for (const auto& h : r.headers)
            if (h.first == "Authorization" && h.second.rfind("Bearer ", 0) == 0)
                bearer = h.second.substr(7);
        const json body = r.body.empty() ? json::object() : json::parse(r.body, nullptr, false);

        if (path == "/auth/v1/signup" && r.method == "POST")
        {
            signups++;
            users.push_back({"user-" + std::to_string(users.size() + 1), "", "", 0});
            return {200, newTokens(users.back()).dump()};
        }
        if (path == "/auth/v1/token?grant_type=refresh_token" && r.method == "POST")
        {
            refreshes++;
            for (User& u : users)
                if (!u.refresh.empty() && body.value("refresh_token", "") == u.refresh)
                    return {200, newTokens(u).dump()};
            return {400, R"({"code":400,"error_code":"refresh_token_not_found","msg":"Invalid Refresh Token: Refresh Token Not Found"})"};
        }

        User* u = userByAccess(bearer);
        if (!u || now >= u->expiresAt)
        {
            unauthorized++;
            return {401, R"({"code":"PGRST303","details":null,"hint":null,"message":"JWT expired"})"};
        }

        if (path == "/rest/v1/rpc/duo_create_session")
        {
            const json& st = body["p_state"];
            if (!st.is_object() || st.dump().size() > 300000)
                return err(400, "bad_state");
            Sess s;
            s.id = "00000000-0000-4000-8000-" + std::to_string(100000000000LL + counter++);
            s.code = "K" + std::to_string(10000 + counter++);
            s.state = st;
            s.members[1] = {u->id, now};
            sessions.push_back(s);
            return {200, json{{"id", s.id}, {"code", s.code}, {"slot", 1}, {"rev", 1}}.dump()};
        }
        if (path == "/rest/v1/rpc/duo_join_session")
        {
            auto& tries = attempts[u->id];
            tries.erase(std::remove_if(tries.begin(), tries.end(), [&](long long t) { return t < now - 3600000; }), tries.end());
            if (tries.size() >= 10)
                return err(400, "too_many_attempts");
            std::string code = body.value("p_code", "");
            std::transform(code.begin(), code.end(), code.begin(), ::toupper);
            Sess* s = nullptr;
            for (Sess& x : sessions)
                if (x.code == code)
                    s = &x;
            if (!s)
            {
                tries.push_back(now);
                return {200, "null"};
            }
            const int want = body["p_slot"].is_number() ? body["p_slot"].get<int>() : 0;
            const bool takeover = body.value("p_takeover", true);
            int my = slotOf(*s, u->id);
            if (!my)
            {
                // order by (slot = p_slot) desc nulls last, slot desc
                for (int cand : {want, 2, 1})
                    if ((cand == 1 || cand == 2) && !s->members.count(cand) && !my)
                        my = cand;
                if (!my)
                {
                    if (!takeover)
                        return {200, R"({"full":true})"};
                    // order by (slot = p_slot) desc nulls last, last_seen
                    int best = 0;
                    for (const auto& kv : s->members)
                        if (kv.second.lastSeen < now - 120000)
                        {
                            const bool pref = kv.first == want, bestPref = best == want;
                            if (!best || (pref && !bestPref)
                                || (pref == bestPref && kv.second.lastSeen < s->members[best].lastSeen))
                                best = kv.first;
                        }
                    if (!best)
                        return {200, R"({"full":true})"};
                    my = best;
                }
                s->members[my] = {u->id, now};
            }
            else
                s->members[my].lastSeen = now;
            return {200, json{{"id", s->id}, {"code", s->code}, {"slot", my}, {"state", s->state}, {"rev", s->rev}}.dump()};
        }
        if (path == "/rest/v1/rpc/duo_save_state")
        {
            Sess* s = sessById(body.value("p_session", ""));
            if (!s || !slotOf(*s, u->id))
                return err(400, "not_member");
            const json& st = body["p_state"];
            if (!st.is_object() || st.dump().size() > 300000)
                return err(400, "bad_state");
            s->members[slotOf(*s, u->id)].lastSeen = now;
            if (body.value("p_rev", -1LL) != s->rev)
            {
                conflicts++;
                return {200, json{{"ok", false}, {"rev", s->rev}, {"state", s->state}}.dump()};
            }
            saves++;
            s->state = st;
            s->rev++;
            notifyUpdate(*s);
            return {200, json{{"ok", true}, {"rev", s->rev}}.dump()};
        }
        if (path == "/rest/v1/rpc/duo_touch")
        {
            Sess* s = sessById(body.value("p_session", ""));
            const int slot = s ? slotOf(*s, u->id) : 0;
            if (slot)
                s->members[slot].lastSeen = now;
            return {200, slot ? "true" : "false"};
        }
        if (path == "/rest/v1/rpc/duo_leave_session")
        {
            if (Sess* s = sessById(body.value("p_session", "")))
                if (const int slot = slotOf(*s, u->id))
                    s->members.erase(slot);
            return {204, ""};
        }
        const std::string get = "/rest/v1/duo_sessions?id=eq.";
        if (r.method == "GET" && path.rfind(get, 0) == 0)
        {
            const std::string id = path.substr(get.size(), path.find('&') - get.size());
            Sess* s = sessById(id);
            if (!s || !slotOf(*s, u->id))
                return {200, "[]"};   // RLS: nur Mitglieder sehen die Zeile
            return {200, json::array({{{"state", s->state}, {"rev", s->rev}}}).dump()};
        }
        return {404, R"({"message":"unbekannt"})"};
    }

    // ── Realtime ──

    void push(const Sock& to, const json& msg) { outbox.emplace_back(to.client, to.conn, msg.dump()); }

    void notifyUpdate(const Sess& s)
    {
        if (!deliverChanges)
            return;
        for (const Sock& k : socks)
            if (k.joined && k.topic == "realtime:pokehub-duo-" + s.id && slotOf(s, k.user))
            {
                json rec = {{"id", s.id}, {"code", s.code}, {"state", s.state}, {"rev", s.rev}};
                push(k, {{"topic", k.topic}, {"event", "postgres_changes"}, {"ref", nullptr},
                         {"payload", {{"ids", json::array({1})}, {"data", {{"type", "UPDATE"}, {"schema", "public"},
                                                              {"table", "duo_sessions"}, {"record", rec},
                                                              {"old_record", {{"id", s.id}}}, {"errors", nullptr},
                                                              {"commit_timestamp", "2026-12-07T20:00:00Z"}}}}}});
            }
    }

    void wsOpen(int client, int conn)
    {
        wsOpens[client]++;
        Sock k;
        k.client = client;
        k.conn = conn;
        socks.push_back(k);
    }

    void presenceLeave(const Sock& gone)
    {
        if (gone.meta.is_null())
            return;
        json leaves = json::object();
        leaves[gone.key]["metas"] = json::array({gone.meta});
        const json payload = {{"joins", json::object()}, {"leaves", leaves}};
        for (const Sock& k : socks)
            if (k.joined && k.topic == gone.topic && &k != &gone)
                push(k, {{"topic", k.topic}, {"event", "presence_diff"}, {"ref", nullptr}, {"payload", payload}});
    }

    void wsClose(int client, int conn)
    {
        for (size_t i = 0; i < socks.size(); i++)
            if (socks[i].client == client && socks[i].conn == conn)
            {
                presenceLeave(socks[i]);
                socks.erase(socks.begin() + long(i));
                return;
            }
    }

    // Alle Verbindungen eines Clients brechen ab (Netz weg, App beendet) → Liste der Verbindungsnummern
    std::vector<int> dropClient(int client)
    {
        std::vector<int> conns;
        for (const Sock& k : socks)
            if (k.client == client)
                conns.push_back(k.conn);
        for (int c : conns)
            wsClose(client, c);
        return conns;
    }

    void wsSend(int client, int conn, const std::string& text)
    {
        Sock* k = nullptr;
        for (Sock& s : socks)
            if (s.client == client && s.conn == conn)
                k = &s;
        if (!k)
            return;
        const json m = json::parse(text, nullptr, false);
        const std::string event = m.value("event", ""), topic = m.value("topic", "");
        const json ref = m.contains("ref") ? m["ref"] : json();
        const json& p = m["payload"];
        auto reply = [&](const std::string& status, const json& response) {
            push(*k, {{"topic", topic}, {"event", "phx_reply"}, {"ref", ref},
                      {"payload", {{"status", status}, {"response", response}}}});
        };
        if (topic == "phoenix" && event == "heartbeat")
        {
            if (!heartbeatsDead)
                reply("ok", json::object());
            return;
        }
        if (event == "phx_join")
        {
            User* u = userByAccess(p.value("access_token", ""));
            if (!u || now >= u->expiresAt)
            {
                reply("error", {{"reason", "Invalid token"}});
                return;
            }
            k->topic = topic;
            k->user = u->id;
            k->key = p["config"]["presence"].value("key", "");
            k->joined = true;
            reply("ok", {{"postgres_changes", {{{"id", 1}, {"event", "UPDATE"}, {"schema", "public"},
                                                {"table", "duo_sessions"}}}}});
            json state = json::object();
            for (const Sock& o : socks)
                if (o.joined && o.topic == topic && !o.meta.is_null())
                    state[o.key]["metas"].push_back(o.meta);
            push(*k, {{"topic", topic}, {"event", "presence_state"}, {"ref", nullptr}, {"payload", state}});
            return;
        }
        if (!k->joined || topic != k->topic)
            return;
        if (event == "presence" && p.value("event", "") == "track")
        {
            presenceLeave(*k);   // erneutes track ersetzt das alte
            k->meta = p["payload"];
            k->meta["phx_ref"] = "ph" + std::to_string(counter++);
            reply("ok", json::object());
            json joins = json::object();
            joins[k->key]["metas"] = json::array({k->meta});
            const json payload = {{"joins", joins}, {"leaves", json::object()}};
            for (const Sock& o : socks)
                if (o.joined && o.topic == topic)
                    push(o, {{"topic", topic}, {"event", "presence_diff"}, {"ref", nullptr}, {"payload", payload}});
            return;
        }
        if (event == "broadcast")
        {
            for (const Sock& o : socks)
                if (o.joined && o.topic == topic && &o != k)
                    push(o, {{"topic", topic}, {"event", "broadcast"}, {"ref", nullptr}, {"payload", p}});
            return;
        }
        if (event == "access_token")
        {
            if (User* u = userByAccess(p.value("access_token", "")))
                k->user = u->id;
            return;
        }
    }
};

struct Net
{
    Fake fake;
    std::vector<Client*> clients;   // Index = Client-Nummer im Fake (nullptr = beendet)

    int add(Client* c)
    {
        clients.push_back(c);
        c->tick(fake.now);
        return int(clients.size()) - 1;
    }

    void handle(int i, const Request& r)
    {
        Client* c = clients[size_t(i)];
        switch (r.kind)
        {
        case Request::Kind::Http:
        {
            const auto [status, body] = fake.http(i, r);
            c->httpDone(r.id, status, body);
            break;
        }
        case Request::Kind::WsOpen:
            if (fake.down.count(i))
                c->wsClosed(r.id);
            else
            {
                fake.wsOpen(i, r.id);
                c->wsOpened(r.id);
            }
            break;
        case Request::Kind::WsSend:
            fake.wsSend(i, r.id, r.body);
            break;
        case Request::Kind::WsClose:
            fake.wsClose(i, r.id);
            break;
        }
    }

    void pump()
    {
        for (int guard = 0; guard < 10000; guard++)
        {
            bool any = false;
            for (size_t i = 0; i < clients.size(); i++)
                if (clients[i])
                    for (const Request& r : clients[i]->takeRequests())
                    {
                        any = true;
                        handle(int(i), r);
                    }
            auto box = std::move(fake.outbox);
            fake.outbox.clear();
            for (const auto& [ci, conn, text] : box)
            {
                any = true;
                if (clients[size_t(ci)])
                    clients[size_t(ci)]->wsMessage(conn, text);
            }
            if (!any)
                return;
        }
        std::cout << "  (pump: Endlosschleife?)\n";
    }

    void run(long long ms)
    {
        for (long long t = 0; t < ms; t += 250)
        {
            fake.now += 250;
            for (Client* c : clients)
                if (c)
                    c->tick(fake.now);
            pump();
        }
    }

    void setDown(int i, bool on)
    {
        if (on)
        {
            fake.down.insert(i);
            for (int conn : fake.dropClient(i))
                clients[size_t(i)]->wsClosed(conn);
        }
        else
            fake.down.erase(i);
        pump();
    }

    void remove(int i)
    {
        fake.dropClient(i);
        clients[size_t(i)] = nullptr;
        pump();
    }
};

Mon mon(const std::string& pid, int tid, int sid, int species, int met, const char* area, int slot)
{
    Mon m;
    m.key = pid + "-" + std::to_string(tid) + "-" + std::to_string(sid);
    m.species = species;
    m.level = 12;
    m.gender = 0;
    m.area = area;
    m.box = std::string(area) == "box" ? 0 : -1;
    m.slot = slot;
    m.met = met;
    m.metLevel = 5;
    m.ball = 4;
    m.metDate = {2026, 12, 7};
    m.hp = 30;
    m.maxHp = 30;
    return m;
}

Side side(const std::string& name, int tid, int sid, const std::string& pidPrefix)
{
    Side s;
    s.name = name;
    s.tid = tid;
    s.sid = sid;
    s.playTime = 3600;
    // gleiche Fangorte auf beiden Seiten → Paare
    const int mets[] = {16, 17, 18, 19, 20, 21, 22, 23};
    for (int i = 0; i < 8; i++)
        s.mons.push_back(mon(pidPrefix + std::to_string(i), tid, sid, 1 + i * 3, mets[i], i < 6 ? "team" : "box", i < 6 ? i : i - 6));
    return s;
}

std::string pinKey(const Side& s, size_t i) { return s.mons[i].key; }

} // namespace

int checkDuoClient()
{
    int fails = 0;
    auto expect = [&](bool ok, const std::string& what) {
        std::cout << (ok ? "  ok      " : "  FEHLER  ") << what << "\n";
        fails += !ok;
    };

    const fs::path dir = fs::temp_directory_path() / "pokehub-duoclient-test";
    std::error_code ec;
    fs::remove_all(dir, ec);
    fs::create_directories(dir, ec);
    const std::string fileA = (dir / "a.json").u8string(), fileB = (dir / "b.json").u8string();

    Net net;
    auto A = std::make_unique<Client>(ClientConfig{BASE + "/", "anon-key", fileA});
    const int ia = net.add(A.get());
    Side sa = side("Nico", 13706, 52857, "a0");
    A->setMySide(sa, false);
    net.run(1000);
    expect(net.fake.signups == 0 && A->status()["state"] == "idle", "Ohne Session: keine Anmeldung, nichts im Netz");

    // ── Erstellen ──
    A->create();
    expect(A->status()["state"] == "busy" && A->status()["busy"] == "create", "Erstellen: sofort „busy“");
    net.run(500);
    const json sa1 = A->status();
    expect(net.fake.signups == 1 && net.fake.sessions.size() == 1, "Erstellen: anonym angemeldet, eine Session angelegt");
    const std::string code = net.fake.sessions.empty() ? "" : net.fake.sessions[0].code;
    expect(sa1["state"] == "online" && sa1["slot"] == 1 && sa1["code"] == code, "Erstellen: online als Spieler 1, Code " + code);
    expect(!net.fake.sessions.empty() && net.fake.sessions[0].state["sides"]["1"]["name"] == "Nico"
               && net.fake.sessions[0].state["app"] == "pokehub-emu",
           "Erstellen: eigene Seite steht sofort in der Datenbank");
    expect(fs::exists(fileA), "Zustand gespeichert (Datei)");
    net.run(5000);
    expect(net.fake.saves == 0, "Nach dem Erstellen kein überflüssiges Speichern");

    // ── Beitreten ──
    auto B = std::make_unique<Client>(ClientConfig{BASE, "anon-key", fileB});
    const int ib = net.add(B.get());
    Side sb = side("Freund", 4242, 777, "b0");
    B->setMySide(sb, false);
    std::string lower = code;
    std::transform(lower.begin(), lower.end(), lower.begin(), ::tolower);
    B->join(" " + lower + " ");
    net.run(500);
    expect(B->status()["state"] == "online" && B->mySlot() == 2, "Beitreten (Code klein, mit Leerzeichen): Spieler 2, online");
    expect(B->shared().sides[0] && B->shared().sides[0]->name == "Nico", "Beitreten: Seite von Spieler 1 sofort da");
    net.run(2500);
    expect(net.fake.saves == 1 && net.fake.sessions[0].state["sides"]["2"]["name"] == "Freund",
           "Beitreten: eigene Seite nach 2 s gespeichert");
    expect(A->shared().sides[1] && A->shared().sides[1]->name == "Freund", "Spieler 1 bekommt die Seite live (postgres_changes)");
    expect(A->partnerOnline() && B->partnerOnline() && A->status()["partnerOnline"] == true, "Presence: beide sehen den Partner online");
    {
        const Links l = computeLinks(A->shared());
        const Links lb = computeLinks(B->shared());
        expect(l.result.pairs.size() == 8 && lb.result.pairs.size() == 8, "Paare auf beiden Geräten gleich (8 nach Fangort)");
    }

    // ── KP live ──
    int saves = net.fake.saves;
    sa.mons[0].hp = 12;
    A->setMySide(sa, true);
    net.pump();
    expect(B->partnerLive() && B->partnerLive()->battle && B->partnerLive()->party.size() == 6
               && B->partnerLive()->party[0].hp == 12,
           "KP im Kampf: Partner sieht 12/30 sofort (Broadcast)");
    sa.mons[0].hp = 8;
    A->setMySide(sa, true);
    sa.mons[0].hp = 5;
    A->setMySide(sa, true);
    net.pump();
    expect(B->partnerLive()->party[0].hp == 12, "Broadcast höchstens 2/s (zweite Änderung wartet)");
    net.run(500);
    expect(B->partnerLive()->party[0].hp == 5, "… und kommt nach ≤ 0,5 s mit dem neuesten Wert (5)");
    net.run(20000);
    expect(net.fake.saves == saves, "KP-Änderung: nicht sofort gespeichert");
    net.run(10500);
    expect(net.fake.saves == saves + 1, "KP-Änderung: spätestens nach 30 s mitgespeichert");

    // ── Nur Spielzeit ──
    saves = net.fake.saves;
    sa.mons[0].hp = 30;
    A->setMySide(sa, false);
    net.run(31000);
    saves = net.fake.saves;
    for (int i = 0; i < 10; i++)
    {
        sa.playTime += 5;
        A->setMySide(sa, false);
        net.run(6000);
    }
    expect(net.fake.saves == saves, "Nur Spielzeit geändert: nie gespeichert");

    // ── Echte Änderung ──
    saves = net.fake.saves;
    sa.mons.push_back(mon("a0ff", 13706, 52857, 25, 40, "box", 2));
    A->setMySide(sa, false);
    sa.playTime += 1;
    A->setMySide(sa, false);   // zweiter Stand gleich danach verschiebt nichts
    net.run(1500);
    expect(net.fake.saves == saves, "Neuer Fang: noch nicht nach 1,5 s");
    net.run(1000);
    expect(net.fake.saves == saves + 1 && B->shared().sides[0] && B->shared().sides[0]->mons.size() == 9,
           "Neuer Fang: nach 2 s gespeichert, Partner sieht 9 Pokémon");

    // ── Konflikt ──
    {
        net.fake.deliverChanges = false;
        soul::Pins pa = A->shared().pins, pb = B->shared().pins;
        pa[pinKey(sa, 6)] = {soul::Pin::Blocked, {}};
        pb[pinKey(sb, 7)] = {soul::Pin::Ignored, {}};
        A->setPins(pa, {});
        B->setPins(pb, {pinKey(sa, 0) + "|" + pinKey(sb, 0)});
        const int conflicts = net.fake.conflicts;
        net.run(500);
        net.fake.deliverChanges = true;
        net.run(1500);
        const soul::Pins db = pinsFromJson(net.fake.sessions[0].state["pins"]);
        expect(net.fake.conflicts == conflicts + 1, "Gleichzeitig gespeichert: ein Konflikt");
        expect(db.count(pinKey(sa, 6)) && db.count(pinKey(sb, 7)), "Konflikt: Datenbank hat beide Änderungen (zusammengeführt)");
        expect(A->shared().pins == db && B->shared().pins == db, "Konflikt: beide Geräte haben danach denselben Stand");
        expect(A->shared().locks.size() == 1 && net.fake.sessions[0].state["locks"].size() == 1, "Locks kommen mit");
        expect(!A->status()["pending"].get<bool>() && !B->status()["pending"].get<bool>(), "Nichts mehr ausstehend");
    }

    // ── Netz weg (Spieler 1) ──
    {
        net.setDown(ia, true);
        net.run(300);
        expect(A->status()["state"] == "offline" && !B->partnerOnline(), "Netz weg: Spieler 1 offline, Partner sieht das");
        soul::Pins pa = A->shared().pins;
        pa[pinKey(sa, 5)] = {soul::Pin::Partner, pinKey(sb, 4)};
        A->setPins(pa, {});
        sb.mons.push_back(mon("b0ff", 4242, 777, 26, 40, "box", 2));
        B->setMySide(sb, false);
        net.run(15000);
        expect(A->status()["pending"] == true && !A->shared().sides[1]->mons.empty()
                   && A->shared().sides[1]->mons.size() == 8,
               "Ohne Netz: Änderung bleibt ausstehend, Partner-Fang noch unbekannt");
        net.setDown(ia, false);
        net.run(15000);
        const soul::Pins db = pinsFromJson(net.fake.sessions[0].state["pins"]);
        expect(A->status()["state"] == "online" && A->partnerOnline(), "Netz wieder da: Spieler 1 verbindet sich selbst neu");
        expect(db.count(pinKey(sa, 5)) && db.at(pinKey(sa, 5)).partner == pinKey(sb, 4),
               "Ausstehende Änderung nachgeholt (Datenbank)");
        expect(A->shared().sides[1]->mons.size() == 9 && net.fake.sessions[0].state["sides"]["2"]["mons"].size() == 9,
               "Partner-Fang aus der Zeit ohne Netz ist da und nicht überschrieben");
        expect(B->shared().pins == db, "Partner hat die nachgeholte Änderung");
    }

    // ── Token ──
    {
        const int refreshes = net.fake.refreshes, unauthorized = net.fake.unauthorized;
        net.run(3600 * 1000);
        expect(net.fake.refreshes >= refreshes + 2 && net.fake.unauthorized == unauthorized,
               "1 h später: Token rechtzeitig aufgefrischt (" + std::to_string(net.fake.refreshes - refreshes) + "×), nie abgelehnt");
        expect(A->status()["state"] == "online" && B->status()["state"] == "online", "… und beide noch online");

        // Server lehnt das Token vorzeitig ab (z. B. Uhr falsch) → auffrischen, Speichern wiederholen
        const std::string userA = net.fake.users[0].id;
        net.fake.users[0].expiresAt = net.fake.now;
        soul::Pins pa = A->shared().pins;
        pa.erase(pinKey(sa, 6));
        A->setPins(pa, {});
        net.run(1500);
        expect(net.fake.unauthorized > unauthorized && !net.fake.sessions[0].state["pins"].contains(pinKey(sa, 6)),
               "Token abgelehnt (401): aufgefrischt, Speichern wiederholt");
        expect(net.fake.signups == 2, "… ohne neue Anmeldung");
    }

    // ── Refresh-Token ungültig → neue Kennung, eigener Platz nach 2 min ──
    {
        net.fake.users[0].refresh = "widerrufen";
        net.fake.users[0].expiresAt = net.fake.now;
        net.setDown(ia, true);   // alte Verbindung weg
        net.setDown(ia, false);
        net.run(5000);
        expect(net.fake.signups == 3, "Refresh-Token ungültig: neue anonyme Anmeldung");
        expect(A->status()["state"] == "offline" && net.fake.sessions[0].members.size() == 2,
               "… wartet, statt den Platz des Partners zu nehmen");
        net.run(200000);
        const auto& m = net.fake.sessions[0].members;
        expect(A->status()["state"] == "online" && A->mySlot() == 1 && m.count(1) && m.at(1).user == net.fake.users.back().id
                   && m.count(2) && m.at(2).user == net.fake.users[1].id,
               "… übernimmt nach 2½ min den eigenen alten Platz 1, Partner bleibt Platz 2");
    }

    // ── Neustart mit ausstehender Änderung ──
    {
        soul::Pins pa = A->shared().pins;
        pa[pinKey(sa, 3)] = {soul::Pin::Blocked, {}};
        A->setPins(pa, {});
        const int signups = net.fake.signups;
        net.remove(ia);
        A.reset();   // beendet, bevor gespeichert wurde (Destruktor schreibt die Datei)
        net.run(3000);
        expect(!B->partnerOnline(), "App beendet: Partner sieht Spieler 1 offline");
        A = std::make_unique<Client>(ClientConfig{BASE, "anon-key", fileA});
        const int ia2 = net.add(A.get());
        expect(A->inSession() && A->mySlot() == 1, "Neustart: Session aus der Datei, Spieler 1");
        A->setMySide(sa, false);
        net.run(3000);
        expect(net.fake.signups == signups && A->status()["state"] == "online" && B->partnerOnline(),
               "Neustart: ohne neue Anmeldung wieder online");
        expect(pinsFromJson(net.fake.sessions[0].state["pins"]).count(pinKey(sa, 3)),
               "Neustart: Änderung von vor dem Beenden nachgeholt");
        (void)ia2;
    }

    // ── Dritter Spieler, Website, unbekannter Code ──
    {
        auto C = std::make_unique<Client>(ClientConfig{BASE, "anon-key", ""});
        const int ic = net.add(C.get());
        C->join(code);
        net.run(500);
        expect(C->status()["error"] == "full" && !C->inSession(), "Session voll: Fehler „full“");
        C->join("ZZZZZZ");
        net.run(500);
        expect(C->status()["error"] == "not_found", "Unbekannter Code: „not_found“");
        C->join("äöü!");
        expect(C->status()["error"] == "not_found" && C->status()["state"] == "idle", "Ungültiger Code: ohne Anfrage abgelehnt");

        Fake::Sess web;
        web.id = "11111111-0000-4000-8000-000000000001";
        web.code = "WEB123";
        web.state = {{"team1", json::array()}, {"box1", json::array()}};
        web.members[1] = {"user-website", net.fake.now};
        net.fake.sessions.push_back(web);
        C->join("web123");
        net.run(500);
        expect(C->status()["error"] == "website" && !C->inSession() && net.fake.sessions.back().members.size() == 1,
               "Website-Session: abgelehnt und gleich wieder verlassen");
        net.fake.sessions.pop_back();
        net.remove(ic);
    }

    // ── Aussetzer bei Supabase (5xx) ──
    {
        auto D = std::make_unique<Client>(ClientConfig{BASE, "anon-key", ""});
        const int id = net.add(D.get());
        net.fake.flaky = 2;   // Anmeldung scheitert zweimal
        D->join("QQQQQQ");
        net.run(5000);
        expect(D->status()["error"] == "not_found" && net.fake.flaky == 0,
               "526-Aussetzer beim Anmelden: still wiederholt, Antwort kommt trotzdem");
        net.fake.flaky = 2;   // Beitreten scheitert zweimal
        D->join(code);
        net.run(5000);
        expect(D->status()["error"] == "full" && net.fake.flaky == 0, "526-Aussetzer beim Beitreten: still wiederholt");
        net.fake.flaky = 100;
        D->join("QQQQQQ");
        net.run(10000);
        expect(D->status()["error"] == "offline" && D->status()["state"] == "idle", "Dauerhaft keine Antwort: Fehler „offline“");
        net.fake.flaky = 0;
        net.remove(id);
    }

    // ── Heartbeat ──
    {
        int before = 0;
        for (const auto& kv : net.fake.wsOpens)
            before += kv.second;
        net.fake.heartbeatsDead = true;
        net.run(60000);
        net.fake.heartbeatsDead = false;
        net.run(5000);
        int after = 0;
        for (const auto& kv : net.fake.wsOpens)
            after += kv.second;
        expect(after >= before + 2 && A->status()["state"] == "online" && B->status()["state"] == "online"
                   && A->partnerOnline(),
               "Heartbeat ohne Antwort: Verbindung neu aufgebaut, beide wieder online");
    }

    // ── Verlassen und wieder beitreten ──
    {
        B->leave();
        net.run(1000);
        expect(B->status()["state"] == "idle" && !B->inSession() && B->status()["lastCode"] == code,
               "Verlassen: Spieler 2 ohne Session, Code bleibt zum erneuten Beitreten");
        expect(net.fake.sessions[0].members.size() == 1 && !A->partnerOnline(), "Verlassen: Platz frei, Partner offline");
        expect(net.fake.sessions[0].state["sides"].contains("2"), "Verlassen: Stand bleibt in der Datenbank");
        B->join(code);
        net.run(3000);
        expect(B->mySlot() == 2 && B->status()["state"] == "online" && A->partnerOnline(), "Wieder beigetreten als Spieler 2");
        expect(B->shared().pins == A->shared().pins && !B->shared().pins.empty(), "Pins nach erneutem Beitritt gleich");
    }
    (void)ib;

    fs::remove_all(dir, ec);
    std::cout << (fails ? std::to_string(fails) + " FEHLER\n" : "alles ok\n");
    return fails ? 1 : 0;
}
