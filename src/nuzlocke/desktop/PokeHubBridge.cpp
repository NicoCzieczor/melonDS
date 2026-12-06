// PokéHub Emu – Teil des melonDS-Forks, GPL-3.0

#include "nuzlocke/desktop/PokeHubBridge.h"
#include "nuzlocke/desktop/PokeHub.h"
#include "nuzlocke/desktop/PokeHubData.h"
#include "nuzlocke/core/catch_calc.h"
#include "nuzlocke/core/damage_calc.h"
#include "nuzlocke/core/game_data.h"
#include "nuzlocke/core/games.h"
#include "nuzlocke/core/locator.h"
#include "nuzlocke/core/log.h"
#include "nuzlocke/core/pokedex.h"
#include "nuzlocke/core/save_block.h"
#include "nuzlocke/core/session.h"
#include "nuzlocke/core/type_calc.h"

#include "EmuInstance.h"
#include "EmuThread.h"
#include "NDS.h"
#include "NDSCart.h"

#include <algorithm>

#include <QCoreApplication>
#include <QLocale>
#include <QQmlEngine>
#include <QTimer>

namespace {

QString qs(const std::string& s) { return QString::fromStdString(s); }

QVariantList typeList(const std::vector<int>& types)
{
    QVariantList out;
    for (int t : types)
        out.append(t);
    return out;
}

// Eine Attacke für Listen: Name, Typ, Klasse, Stärke, Genauigkeit, AP (Anzeige-Texte schon fertig)
QVariantMap moveEntry(const nuzlocke::GameData& d, int id)
{
    if (id <= 0 || id >= int(d.moves.size()))
        return {{"id", id}, {"name", "?"}};
    const nuzlocke::MoveInfo& m = d.moves[id];
    const char* cat = m.category == nuzlocke::MoveCategory::Physical ? "phys"
                    : m.category == nuzlocke::MoveCategory::Special ? "spec" : "status";
    return {
        {"id", id},
        {"name", qs(m.de)},
        {"type", m.type},
        {"cat", cat},
        {"power", m.varPower ? QStringLiteral("var.") : m.power > 0 ? QString::number(m.power) : QStringLiteral("—")},
        {"acc", m.accuracy > 0 ? QString::number(m.accuracy) : QStringLiteral("—")},
        {"pp", m.pp},
        {"desc", qs(m.descDe)},
    };
}

QString decimal1(int tenths, const char* unit)
{
    return QLocale(QLocale::German).toString(tenths / 10.0, 'f', 1) + " " + unit;
}

} // namespace

namespace {

QVariantList toList(const std::vector<int>& v)
{
    QVariantList out;
    out.reserve(int(v.size()));
    for (int x : v)
        out.append(x);
    return out;
}

QVariantMap toMap(const nuzlocke::TypeGroups& g)
{
    return {
        {"x4", toList(g.x4)}, {"x2", toList(g.x2)}, {"x1", toList(g.x1)},
        {"x05", toList(g.x05)}, {"x025", toList(g.x025)}, {"x0", toList(g.x0)},
    };
}

} // namespace

PokeHubBridge::PokeHubBridge(QObject* parent) : QObject(parent)
{
    // Live-Spielstand: nur eine Zahl abfragen; neu gebaut wird nur, wenn sich etwas geändert hat
    auto* timer = new QTimer(this);
    connect(timer, &QTimer::timeout, this, &PokeHubBridge::pollLive);
    timer->start(250);
}

namespace {

// Statusproblem (Gen 4, u32 im Team-Teil): Bits 0–2 Schlafrunden, 3 Gift, 4 Verbrennung, 5 Eis, 6 Paralyse, 7 schwer vergiftet
QString statusLabel(uint32_t s)
{
    if (s & 0x7) return QStringLiteral("SLF");
    if (s & 0x88) return QStringLiteral("GIF");
    if (s & 0x10) return QStringLiteral("BRT");
    if (s & 0x20) return QStringLiteral("GFR");
    if (s & 0x40) return QStringLiteral("PAR");
    return QString();
}

QString dateText(const nuzlocke::Pk4Date& d)
{
    return d.year ? QString("%1.%2.%3").arg(d.day, 2, 10, QChar('0')).arg(d.month, 2, 10, QChar('0')).arg(d.year) : QString();
}

// Ball-Nummer → PokeAPI-Name fürs Bild („poke-ball“), aus der Ball-Liste des Fangrechners
std::string ballKey(const nuzlocke::GameData& d, int ball)
{
    static std::vector<std::pair<int, std::string>> keys;
    if (keys.empty() && d.speciesCount() > 0)
    {
        nuzlocke::CatchInput in;
        in.species = 1;
        for (const nuzlocke::BallChance& b : nuzlocke::catchChances(d, in))
            keys.emplace_back(b.item, b.key);
    }
    for (const auto& [item, key] : keys)
        if (item == ball)
            return key;
    return {};
}

} // namespace

QVariantMap PokeHubBridge::monMap(const nuzlocke::GameData& d, const nuzlocke::Pokemon& m, bool fromBattle) const
{
    const bool known = m.species > 0 && m.species <= d.speciesCount();
    const int form = d.formIndex(m.species, m.form);
    const nuzlocke::BattleData* b = d.battleData(m.species, form);
    QString sprite = QString::number(m.species);
    if (known && form >= 0)
        sprite = qs(d.species[m.species].forms[form].sprite);

    QVariantList moves;
    for (size_t i = 0; i < m.moves.size(); i++)
    {
        const int id = m.moves[i];
        const bool ok = id > 0 && id < int(d.moves.size());
        const int base = ok ? d.moves[id].pp : 0;
        moves.append(QVariantMap{
            {"name", ok ? qs(d.moves[id].de) : QString("#%1").arg(id)},
            {"type", ok ? d.moves[id].type : -1},
            {"pp", i < m.pp.size() ? m.pp[i] : 0},
            {"maxPp", base + base * (i < m.ppUps.size() ? m.ppUps[i] : 0) / 5},   // wie Hub: AP-Plus je +20 %
        });
    }
    auto itemName = [&](int id) { return id > 0 && id < int(d.items.size()) ? qs(d.items[id].de) : QString(); };
    auto locName = [&](int id) { const nuzlocke::NamePair* n = d.metLocation(id); return n ? qs(n->de) : QString(); };

    return {
        {"key", qs(m.key())},
        {"nick", m.egg ? QStringLiteral("EI") : qs(m.nickname)},
        {"species", m.species},
        {"name", known ? qs(d.species[m.species].de) : QString("#%1").arg(m.species)},
        {"form", form},
        {"formName", known && form >= 0 ? qs(d.species[m.species].forms[form].de) : QString()},
        {"sprite", m.egg ? QStringLiteral("egg") : sprite},
        {"female", known && form < 0 && m.gender == 1 && d.species[m.species].femaleSprite},
        {"egg", m.egg},
        {"level", m.level},
        {"hp", m.hp},
        {"maxHp", m.stats[0]},
        {"fainted", m.inParty && !m.egg && m.hp == 0},
        {"gender", m.gender},
        {"status", m.inParty ? statusLabel(m.status) : QString()},
        {"shiny", m.shiny},
        {"fromBattle", fromBattle},
        {"types", b ? typeList(b->types) : QVariantList()},
        {"item", itemName(m.item)},
        {"nature", m.nature < int(d.natures.size()) ? qs(d.natures[m.nature].de) : QString()},
        {"ability", m.ability > 0 && m.ability < int(d.abilities.size()) ? qs(d.abilities[m.ability].de) : QString()},
        {"moves", moves},
        {"exp", qlonglong(m.exp)},
        {"expThis", m.expThis},
        {"expNext", m.expNext},
        {"metLocation", locName(m.metLocation)},
        {"eggLocation", locName(m.eggLocation)},
        {"metLevel", m.metLevel},
        {"metDate", dateText(m.metDate)},
        {"ball", itemName(m.ball)},
        {"ballKey", qs(ballKey(d, m.ball))},
        {"ot", qs(m.otName)},
        {"tid", QString("%1").arg(m.tid, 5, 10, QChar('0'))},
        {"friendship", m.friendship},
    };
}

void PokeHubBridge::pollLive()
{
    nuzlocke::Session* session = emu ? pokehub::sessionFor(emu) : nullptr;
    const bool liveDirty = refreshLive(session);
    // Run (Tote, Protokoll): neu, wenn die Session einen neuen Stand hat oder die Daten wechseln
    const uint64_t rr = session ? session->runRevision() : 0;
    const bool runDirty = rr != runSeen || rev != runDataRev || session != runSession;
    if (runDirty)
    {
        runSeen = rr;
        runDataRev = rev;
        runSession = session;
        runState = session ? session->run() : nullptr;
        buildRunLog();
    }
    // Level-Cap hängt am Team (live) und an den Toten (Run)
    if (liveDirty || runDirty)
    {
        buildRunMap();
        buildRunPage();
        emit runChanged();
    }
}

bool PokeHubBridge::refreshLive(nuzlocke::Session* session)
{
    const bool running = emu && emu->getEmuThread() && emu->getEmuThread()->emuIsActive();
    const nuzlocke::Session::Live l = session ? session->live() : nuzlocke::Session::Live{};

    QString state;
    if (!running)
        state = "none";
    else if (loaded.contains("code") && loaded.value("key").toString() != QLatin1String("platinum"))
        state = "other";
    else
        state = l.status.state == nuzlocke::LiveState::Live ? "live"
              : l.status.state == nuzlocke::LiveState::Lost ? "lost" : "search";

    const nuzlocke::GameData* d = data();
    const bool newSave = l.save != liveSave;
    if (!newSave && state == liveState && rev == liveDataRev)
        return false;
    liveState = state;
    if (newSave || rev != liveDataRev)
    {
        liveSave = l.save;
        liveContents = liveSave && d
            ? std::shared_ptr<const nuzlocke::SaveContents>(std::make_shared<nuzlocke::SaveContents>(
                  nuzlocke::readSaveBlocks(*d, liveSave->general.data(), liveSave->storage.data())))
            : nullptr;
    }
    liveDataRev = rev;

    QVariantMap out{{"state", state}};
    if (liveContents && d)
    {
        const nuzlocke::SaveContents& c = *liveContents;
        const nuzlocke::TrainerInfo& t = c.trainer;
        out["trainer"] = QVariantMap{
            {"name", qs(t.name)},
            {"tid", QString("%1").arg(t.tid, 5, 10, QChar('0'))},
            {"badges", t.badgeCount},
            {"playTime", QString("%1:%2").arg(t.playTime.hours).arg(t.playTime.minutes, 2, 10, QChar('0'))},
        };
        QVariantList party;
        bool inBattle = false;
        for (size_t i = 0; i < c.party.size(); i++)
        {
            const bool fromBattle = i < liveSave->partyFromBattle.size() && liveSave->partyFromBattle[i];
            inBattle = inBattle || fromBattle;
            party.append(monMap(*d, c.party[i], fromBattle));
        }
        out["party"] = party;
        out["inBattle"] = inBattle;
        QVariantList daycare;
        for (const nuzlocke::DaycareMon& dm : c.daycare)
        {
            QVariantMap m = monMap(*d, dm.mon, false);
            m["levelNow"] = dm.levelNow;
            daycare.append(m);
        }
        out["daycare"] = daycare;
        int boxed = 0;
        QVariantList names;
        for (const nuzlocke::BoxInfo& b : c.boxes)
        {
            names.append(qs(b.name));
            for (const auto& m : b.mons)
                boxed += m.has_value();
        }
        out["boxed"] = boxed;
        out["boxNames"] = names;
        out["currentBox"] = c.currentBox;
    }
    liveMap = out;
    liveRev++;
    emit liveChanged();
    return true;
}

namespace {
QString playTimeText(long long seconds)
{
    return QString("%1:%2").arg(seconds / 3600).arg(seconds / 60 % 60, 2, 10, QChar('0'));
}
} // namespace

void PokeHubBridge::buildRunLog()
{
    runLogList.clear();
    const nuzlocke::GameData* d = data();
    if (!runState || !d)
        return;
    auto species = [&](int id) { return id > 0 && id <= d->speciesCount() ? qs(d->species[id].de) : QString("#%1").arg(id); };
    auto place = [&](int id) { const nuzlocke::NamePair* n = d->metLocation(id); return n ? qs(n->de) : QString(); };
    auto item = [&](int id) { return id > 0 && id < int(d->items.size()) ? qs(d->items[id].de) : QString(); };

    for (const nuzlocke::RunLogEntry& e : runState->log)
    {
        const QString type = qs(e.type);
        QVariantMap m{{"type", type}, {"time", playTimeText(e.playTime)}, {"chapter", e.badges}};
        QStringList sub;
        // Mit Spitzname: der steht als Name, die Art kommt nach vorn in die Zeile darunter
        const bool nick = !e.nick.empty();
        const QString name = nick ? qs(e.nick) : species(e.species);
        if (type == "start")
        {
            m["name"] = QStringLiteral("Run begonnen");
            sub << QString("%1 Pokémon übernommen").arg(e.from);
        }
        else if (type == "badge")
        {
            m["name"] = QString("Orden Nr. %1").arg(e.badges);
            if (e.badges >= 1 && e.badges <= int(d->levelCaps.size()))
                sub << qs(d->levelCaps[e.badges - 1].de);     // Arenen in Platin fest in Cap-Reihenfolge
            m["badge"] = e.bit;                                // Bild: Orden-Nr. im Spiel
        }
        else if (type == "rewind")
        {
            m["name"] = QStringLiteral("Älterer Stand geladen");
            sub << "Savestate? Spielzeit zurück auf " + playTimeText(e.playTime);
        }
        else if (type == "egg")
        {
            m["name"] = QStringLiteral("Ei");
            m["species"] = 0;                                  // was drin ist, verrät erst das Schlüpfen
            if (e.met) sub << place(e.met);
        }
        else
        {
            m["name"] = name;
            m["species"] = e.species;
            if (nick && type != "evolve") sub << species(e.species);
            if (type == "catch" || type == "starter" || type == "gift")
            {
                if (e.level) sub << QString("Lv %1").arg(e.level);
                if (e.met) sub << place(e.met);
                if (type != "gift" && e.ball) sub << item(e.ball);
            }
            else if (type == "hatch") { if (e.met) sub << place(e.met); }
            else if (type == "evolve") sub << "aus " + species(e.from) + QString(" · Lv %1").arg(e.level);
            else if (type == "death") sub << QString("Lv %1").arg(e.level);
            else if (type == "revive") sub << QStringLiteral("Tod zurückgenommen");
            else if (type == "level") sub << QString("Lv %1 → %2").arg(e.from).arg(e.level);
            else if (type == "gone") sub << (e.from == 1 ? QStringLiteral("war tot – freigelassen") : QString("Lv %1").arg(e.level));
        }
        sub.removeAll(QString());
        m["sub"] = sub.join(" · ");
        runLogList.append(m);
    }
}

void PokeHubBridge::buildRunMap()
{
    QVariantMap out;
    QVariantMap dead;
    if (runState)
        for (const auto& [id, m] : runState->mons)
            if (m.fate == nuzlocke::MonFate::Dead)
                dead[qs(id)] = QVariantMap{{"level", m.deathLevel}, {"time", playTimeText(m.deathPlayTime)}};
    out["dead"] = dead;

    // Nächster Level-Cap: erster Cap-Kampf ab dem nächsten Story-Kampf (gleiche Logik wie die Run-Seite; die Story-Marker
    // erkennen auch Rivale an der Liga und jeden Top-Vier-Sieg). Drüber zählen nur lebende Team-Pokémon.
    const nuzlocke::GameData* d = data();
    const nuzlocke::LevelCap* cap = nullptr;
    if (d && liveContents && !d->levelCaps.empty())
        cap = d->fights.empty() ? &d->levelCaps[size_t(std::min(liveContents->trainer.badgeCount, int(d->levelCaps.size()) - 1))]
                                : nuzlocke::capFrom(*d, nuzlocke::nextFight(currentFightsDone(*d)));
    if (cap)
    {
        const nuzlocke::LevelCap& c = *cap;
        QVariantList over;
        for (const nuzlocke::Pokemon& p : liveContents->party)
            if (!p.egg && p.level > c.cap && !dead.contains(qs(p.key())))
                over.append(QVariantMap{{"nick", qs(p.nickname)}, {"level", p.level}});
        out["cap"] = QVariantMap{{"level", c.cap}, {"name", qs(c.de)}, {"final", c.final}, {"over", over}};
    }
    runMap = out;
}

std::array<bool, 8> PokeHubBridge::currentBadges() const
{
    if (liveContents)
        return liveContents->trainer.badges;
    return runState ? runState->badges : std::array<bool, 8>{};
}

std::vector<bool> PokeHubBridge::currentFightsDone(const nuzlocke::GameData& d) const
{
    if (liveContents && liveContents->fightsDone.size() == d.fights.size())
        return liveContents->fightsDone;
    return nuzlocke::fightsDoneByBadges(d, currentBadges(), false);
}

void PokeHubBridge::buildRunPage()
{
    QVariantMap out;
    const nuzlocke::GameData* d = data();
    if (!d)
    {
        runPageMap = out;
        return;
    }
    auto species = [&](int id) { return id > 0 && id <= d->speciesCount() ? qs(d->species[id].de) : QString("#%1").arg(id); };
    auto place = [&](int id) { const nuzlocke::NamePair* n = d->metLocation(id); return n ? qs(n->de) : QString(); };

    // Kämpfe mit Fortschritt; der Rivale heißt wie im Spielstand (sonst Platzhalter aus den Daten)
    // Geschafft je Kampf über die Story-Marker (CLAUDE.md 8.4); nächster = erster nicht geschaffter. Später liegende
    // Kämpfe können schon geschafft sein (außer der Reihe gewonnen) – die Seite zeigt sie dann grau.
    const std::array<bool, 8> badges = currentBadges();
    const std::vector<bool> done = currentFightsDone(*d);
    const int next = nuzlocke::nextFight(done);
    const QString rival = liveContents ? qs(liveContents->trainer.rival) : QString();
    QVariantList fights, badgeList;
    int doneCount = 0;
    for (size_t i = 0; i < d->fights.size(); i++)
    {
        const nuzlocke::Fight& f = d->fights[i];
        doneCount += done[i];
        fights.append(QVariantMap{
            {"cls", qs(f.cls)}, {"kind", qs(f.kind.de)},
            {"name", f.rival && !rival.isEmpty() ? rival : qs(f.name.de)},
            {"place", qs(f.place.de)}, {"ace", f.ace},
            {"cap", f.cap >= 0 ? d->levelCaps[size_t(f.cap)].cap : 0}, {"badge", f.badge},
            {"done", bool(done[i])},
        });
        if (f.badge >= 0 && f.badge < 8)
            badgeList.append(QVariantMap{{"bit", f.badge}, {"earned", badges[size_t(f.badge)]}});
    }
    out["fights"] = fights;
    out["badges"] = badgeList;
    out["next"] = next;
    out["doneCount"] = doneCount;
    const nuzlocke::LevelCap* cap = nuzlocke::capFrom(*d, next);
    out["capLevel"] = cap ? cap->cap : 0;
    out["hasRun"] = runState != nullptr;

    // Bilanz und Friedhof (Tote: neueste zuerst)
    int caught = 0, dead = 0, gone = 0;
    std::vector<const nuzlocke::RunMon*> graves, goneMons;
    if (runState)
        for (const auto& [id, m] : runState->mons)
        {
            caught++;
            if (m.fate == nuzlocke::MonFate::Dead) { dead++; graves.push_back(&m); }
            else if (m.fate == nuzlocke::MonFate::Gone) { gone++; goneMons.push_back(&m); }
        }
    std::sort(graves.begin(), graves.end(), [](const auto* a, const auto* b) {
        return a->deathPlayTime != b->deathPlayTime ? a->deathPlayTime > b->deathPlayTime : a->id < b->id;
    });
    QVariantList graveList, goneList;
    for (const nuzlocke::RunMon* m : graves)
    {
        const int sp = m->deathSpecies > 0 ? m->deathSpecies : m->species;
        graveList.append(QVariantMap{
            {"species", sp}, {"name", m->nick.empty() ? species(sp) : qs(m->nick)},
            {"level", m->deathLevel > 0 ? m->deathLevel : m->level},
            {"place", m->origin == nuzlocke::MonOrigin::Starter ? QStringLiteral("Starter") : place(m->eggMet ? m->eggMet : m->met)},
            {"time", playTimeText(m->deathPlayTime)},
        });
    }
    for (const nuzlocke::RunMon* m : goneMons)
        goneList.append(QVariantMap{{"species", m->species}, {"name", m->nick.empty() ? species(m->species) : qs(m->nick)},
                                    {"level", m->level}});
    out["caught"] = caught;
    out["dead"] = dead;
    out["gone"] = gone;
    out["graves"] = graveList;
    out["goneList"] = goneList;
    runPageMap = out;
}

void PokeHubBridge::reviveMon(const QString& key)
{
    if (nuzlocke::Session* s = emu ? pokehub::sessionFor(emu) : nullptr)
        s->reviveMon(key.toStdString());
}

void PokeHubBridge::log(const QString& text) const
{
    nuzlocke::Log::write("QML: " + text.toStdString());
}

QVariantList PokeHubBridge::liveBox(int box) const
{
    QVariantList out;
    const nuzlocke::GameData* d = data();
    if (!liveContents || !d || box < 0 || box >= int(liveContents->boxes.size()))
        return out;
    for (const auto& m : liveContents->boxes[box].mons)
        out.append(m ? QVariant(monMap(*d, *m, false)) : QVariant());
    return out;
}

namespace { PokeHubBridge* g_bridge = nullptr; }

void PokeHubBridge::registerForQml()
{
    if (g_bridge)
        return;
    // Ein Objekt für das ganze Programm; gehört der Anwendung, damit es alle Fenster überlebt
    g_bridge = new PokeHubBridge(QCoreApplication::instance());
    qmlRegisterSingletonInstance("PokeHub", 1, 0, "Hub", g_bridge);
}

PokeHubBridge* PokeHubBridge::instance()
{
    registerForQml();
    return g_bridge;
}

void PokeHubBridge::setEmuInstance(EmuInstance* inst)
{
    emu = inst;
}

void PokeHubBridge::refreshLoadedGame()
{
    QVariantMap now;
    const nuzlocke::GameData* original = pokehub::originalData();
    const nuzlocke::GameData* romNow = nullptr;
    std::string summary;
    melonDS::NDS* nds = emu ? emu->getNDS() : nullptr;
    auto* cart = nds ? nds->NDSCartSlot.GetCart() : nullptr;
    if (cart)
    {
        const QString code = QString::fromLatin1(cart->GetHeader().GameCode, 4);
        const nuzlocke::GameId game = nuzlocke::identifyGame(code.toStdString());
        const bool hasData = original && !game.key.empty() && original->game == game.key;
        now = {
            {"code", code},
            {"key", qs(game.key)},
            {"name", game.key.empty() ? QStringLiteral("kein Pokémon-Spiel") : qs(game.nameDe)},
            {"hasData", hasData},
        };
        // Daten aus der ROM gibt es (noch) nur für Platin
        if (hasData)
            romNow = pokehub::romData(emu, &summary);
    }
    if (now != loaded)
    {
        loaded = now;
        if (!loaded.isEmpty())
            nuzlocke::Log::write("Geladenes Spiel: " + loaded["name"].toString().toStdString() + " ("
                                 + loaded["code"].toString().toStdString() + ")"
                                 + (loaded["hasData"].toBool() ? "" : " – keine eigenen Daten, gezeigt wird " + gameName().toStdString()));
        emit loadedGameChanged();
    }
    // Ohne geladenes Spiel bleiben die zuletzt gelesenen ROM-Daten stehen (Spiel nur beendet, nicht gewechselt)
    if (!cart)
        return;
    const QString text = qs(summary);
    if (romNow != rom || text != romText)
    {
        if (romNow != rom)
            rev++;
        rom = romNow;
        romText = text;
        emit dataChanged();
    }
}

void PokeHubBridge::setDataSource(const QString& source)
{
    const bool wantRom = source == QLatin1String("rom");
    if (wantRom == useRom)
        return;
    useRom = wantRom;
    // Die angezeigten Daten ändern sich nur, wenn es ROM-Daten gibt
    if (rom)
        rev++;
    nuzlocke::Log::write(std::string("Datenquelle: ") + (useRom ? "Spiel (ROM)" : "Original"));
    emit dataChanged();
}

QString PokeHubBridge::dataLabel() const
{
    return useRom && rom ? QStringLiteral("Daten aus dem Spiel") : QStringLiteral("Originaldaten");
}

QString PokeHubBridge::gameName() const
{
    const nuzlocke::GameData* d = data();
    return d ? qs(d->gameName) : QString();
}

const nuzlocke::GameData* PokeHubBridge::data() const
{
    if (useRom && rom)
        return rom;
    return pokehub::originalData();
}

bool PokeHubBridge::dataReady() const
{
    return data() != nullptr;
}

QVariantList PokeHubBridge::types() const
{
    QVariantList out;
    const nuzlocke::GameData* d = data();
    if (!d)
        return out;
    for (int i = 0; i < nuzlocke::realTypeCount(*d); i++)
    {
        const auto& t = d->types[i];
        out.append(QVariantMap{
            {"id", i},
            {"key", QString::fromStdString(t.key)},
            {"de", QString::fromStdString(t.de)},
            {"en", QString::fromStdString(t.en)},
        });
    }
    return out;
}

double PokeHubBridge::effectiveness(int atk, int def1, int def2) const
{
    const nuzlocke::GameData* d = data();
    return d ? nuzlocke::typeEffectiveness(*d, atk, def1, def2) : 1.0;
}

QVariantMap PokeHubBridge::defenseProfile(int def1, int def2) const
{
    const nuzlocke::GameData* d = data();
    return d ? toMap(nuzlocke::defenseProfile(*d, def1, def2)) : QVariantMap();
}

QVariantMap PokeHubBridge::offenseProfile(int atk) const
{
    const nuzlocke::GameData* d = data();
    return d ? toMap(nuzlocke::offenseProfile(*d, atk)) : QVariantMap();
}

QVariantList PokeHubBridge::searchSpecies(const QString& query) const
{
    QVariantList out;
    const nuzlocke::GameData* d = data();
    if (!d)
        return out;
    for (int id : nuzlocke::searchSpecies(*d, query.toStdString()))
    {
        const auto& s = d->species[id];
        out.append(QVariantMap{{"id", id}, {"name", qs(s.de)}, {"types", typeList(s.types)}});
    }
    return out;
}

QVariantMap PokeHubBridge::speciesDetail(int id, int form) const
{
    const nuzlocke::GameData* d = data();
    if (!d || id <= 0 || id > d->speciesCount())
        return {};
    const nuzlocke::SpeciesInfo& s = d->species[id];
    const bool hasForm = form >= 0 && form < int(s.forms.size());
    const nuzlocke::BattleData& b = hasForm ? static_cast<const nuzlocke::BattleData&>(s.forms[form]) : s;
    const QLocale de(QLocale::German);

    QVariantMap out;
    out["id"] = id;
    out["name"] = qs(s.de);
    out["nameEn"] = qs(s.en);
    out["category"] = s.categoryDe.empty() ? QString() : qs(s.categoryDe) + "-Pokémon";
    out["sprite"] = hasForm ? qs(s.forms[form].sprite) : QString::number(id);
    out["types"] = typeList(b.types);
    out["form"] = form;
    // Hinweis zur gewählten Form, wenn sie keine eigenen Werte hat
    QString note;
    if (hasForm && s.forms[form].battleOnly)
        note = "Diese Form gibt es nur im Kampf. Werte wie die Grundform.";
    else if (hasForm && s.forms[form].look)
        note = s.forms[form].types != s.types ? "Anderer Typ, sonst Werte wie die Grundform."
                                              : "Nur das Aussehen ist anders – Werte wie die Grundform.";
    out["formNote"] = note;
    out["hasFemale"] = s.femaleSprite && !hasForm;   // ♂/♀-Umschalter (nur Grundform)

    // Formen (nur wenn es welche mit eigenen Werten gibt). Daten stehen in Spiel-Reihenfolge (Arceus: „???“ = Form 9);
    // zur Anzeige kommt „???“ ans Ende – kein richtiger Typ. Ausgewählt wird über "index", nicht über die Position.
    QVariantList forms;
    if (!s.forms.empty())
    {
        forms.append(QVariantMap{{"index", -1}, {"name", s.formDe.empty() ? QStringLiteral("Normal") : qs(s.formDe)}});
        QVariantList last;
        for (int i = 0; i < int(s.forms.size()); i++)
            (s.forms[i].key == "unknown" ? last : forms).append(QVariantMap{{"index", i}, {"name", qs(s.forms[i].de)}});
        forms.append(last);
    }
    out["forms"] = forms;

    // Basiswerte
    static const char* STAT_NAMES[6] = {"KP", "Angriff", "Verteidigung", "Sp. Angriff", "Sp. Vert.", "Initiative"};
    QVariantList stats;
    int total = 0;
    for (int i = 0; i < 6; i++)
    {
        stats.append(QVariantMap{{"label", STAT_NAMES[i]}, {"value", b.stats[i]}});
        total += b.stats[i];
    }
    out["stats"] = stats;
    out["total"] = total;

    // Fähigkeiten
    QVariantList abilities;
    for (int a : b.abilities)
        if (a > 0 && a < int(d->abilities.size()))
            abilities.append(QVariantMap{{"name", qs(d->abilities[a].de)}, {"desc", qs(d->abilities[a].descDe)}});
    out["abilities"] = abilities;

    // Steckbrief
    out["catchRate"] = b.catchRate;
    out["gender"] = qs(nuzlocke::genderText(b.gender));
    out["height"] = decimal1(b.heightDm, "m");
    out["weight"] = decimal1(b.weightHg, "kg");
    out["baseExp"] = b.baseExp;
    out["friendship"] = b.friendship;
    out["growth"] = b.growth >= 0 && b.growth < int(d->growthRates.size()) ? qs(d->growthRates[b.growth].de) : QString();
    QStringList eggGroups;
    for (int g : b.eggGroups)
        if (g > 0 && g < int(d->eggGroups.size()))
            eggGroups << qs(d->eggGroups[g].de);
    out["eggGroups"] = eggGroups.join(", ");
    out["hatch"] = b.hatchCycles > 0
        ? QString::number(b.hatchCycles) + " Zyklen (≈ " + de.toString(b.hatchCycles * 255) + " Schritte)" : QString();
    QStringList evs;
    for (int i = 0; i < 6; i++)
        if (b.evYield[i] > 0)
            evs << QString::number(b.evYield[i]) + " " + STAT_NAMES[i];
    out["evYield"] = evs.join(", ");
    QStringList held;
    for (int it : b.heldItems)
        if (it > 0 && it < int(d->items.size()))
            held << qs(d->items[it].de);
    out["heldItems"] = held.join(", ");

    // Typ-Wirkung auf dieses Pokémon
    out["defense"] = defenseProfile(b.types.empty() ? -1 : b.types[0], b.types.size() > 1 ? b.types[1] : -1);

    // Entwicklung: Wege mit Bedingungen
    QVariantList paths;
    for (const auto& path : nuzlocke::evolutionPaths(*d, id))
    {
        QVariantList steps;
        for (const auto& step : path)
        {
            QString cond;
            if (step.evolution >= 0)
                cond = qs(nuzlocke::describeEvolution(*d, d->species[step.from].evolutions[step.evolution]));
            steps.append(QVariantMap{{"id", step.species}, {"name", qs(d->species[step.species].de)}, {"cond", cond}});
        }
        paths.append(QVariant(steps));
    }
    out["evolutions"] = paths;

    // Attacken
    QVariantList level, tm, tutor, egg;
    for (const auto& [lv, move] : b.learnset.level)
    {
        QVariantMap m = moveEntry(*d, move);
        m["tag"] = lv <= 1 ? QStringLiteral("Start") : QString::number(lv);
        level.append(m);
    }
    for (int machine : b.learnset.tm)
    {
        if (machine < 0 || machine >= int(d->machines.size()))
            continue;
        QVariantMap m = moveEntry(*d, d->machines[machine].move);
        QString name = qs(d->machines[machine].name);
        m["tag"] = name.replace("HM", "VM");
        tm.append(m);
    }
    for (int move : b.learnset.tutor)
    {
        QVariantMap m = moveEntry(*d, move);
        m["tag"] = QStringLiteral("Tutor");
        tutor.append(m);
    }
    for (int move : nuzlocke::eggMoves(*d, id))
    {
        QVariantMap m = moveEntry(*d, move);
        m["tag"] = QStringLiteral("Ei");
        egg.append(m);
    }
    out["moves"] = QVariantMap{{"level", level}, {"tm", tm}, {"tutor", tutor}, {"egg", egg}};

    // Fundorte
    QVariantList places;
    for (const auto& p : nuzlocke::encounterPlaces(*d, id))
    {
        QVariantList rows;
        for (const auto& r : p.rows)
            rows.append(QVariantMap{{"label", qs(r.label)}, {"detail", qs(r.detail)}, {"levels", qs(r.levels)}});
        places.append(QVariantMap{{"location", qs(p.location)}, {"area", qs(p.area)}, {"rows", rows}});
    }
    out["encounters"] = places;

    return out;
}

QVariantMap PokeHubBridge::catchChances(const QVariantMap& input) const
{
    const nuzlocke::GameData* d = data();
    nuzlocke::CatchInput in;
    in.species = input.value("species").toInt();
    in.form = input.value("form", -1).toInt();
    in.level = input.value("level", 20).toInt();
    in.hpPercent = input.value("hp", 100).toDouble();
    in.falseSwipe = input.value("falseSwipe").toBool();
    const QString st = input.value("status").toString();
    in.status = st == "sleep" ? nuzlocke::CatchStatus::SleepFreeze
              : st == "other" ? nuzlocke::CatchStatus::Other : nuzlocke::CatchStatus::None;
    in.firstTurn = input.value("firstTurn").toBool();
    in.darkOrCave = input.value("dark").toBool();
    in.diving = input.value("diving").toBool();
    in.caughtBefore = input.value("caught").toBool();
    in.turn = input.value("turn", 1).toInt();
    if (!d || in.species <= 0 || in.species > d->speciesCount())
        return {};

    const nuzlocke::SpeciesInfo& s = d->species[in.species];
    const nuzlocke::BattleData& b = in.form >= 0 && in.form < int(s.forms.size())
        ? static_cast<const nuzlocke::BattleData&>(s.forms[in.form]) : static_cast<const nuzlocke::BattleData&>(s);

    QVariantList balls;
    for (const auto& c : nuzlocke::catchChances(*d, in))
        balls.append(QVariantMap{
            {"key", qs(c.key)}, {"name", qs(c.name)}, {"probability", c.probability},
            {"throws", c.throwsFor90}, {"note", qs(c.note)}, {"multiplier", c.multiplier},
        });
    return {
        {"catchRate", b.catchRate},
        {"maxHp", nuzlocke::estimateMaxHp(b.stats[0], std::max(1, in.level))},
        {"balls", balls},
    };
}

QVariantList PokeHubBridge::natureOptions() const
{
    QVariantList out;
    const nuzlocke::GameData* d = data();
    if (!d)
        return out;
    // Steigt Nr./5, sinkt Nr.%5 in der Reihenfolge Ang, Vert, Init, SpAng, SpVert
    static const char* SHORT[5] = {"Ang.", "Vert.", "Init.", "Sp.Ang.", "Sp.Vert."};
    for (int i = 0; i < int(d->natures.size()); i++)
    {
        QString text = qs(d->natures[i].de);
        if (i / 5 != i % 5)
            text += QString(" (+%1 −%2)").arg(SHORT[i / 5], SHORT[i % 5]);
        out.append(QVariantMap{{"value", i}, {"text", text}});
    }
    return out;
}

QVariantList PokeHubBridge::abilityOptions(int species, int form) const
{
    QVariantList out;
    const nuzlocke::GameData* d = data();
    if (!d || species <= 0 || species > d->speciesCount())
        return out;
    const auto& s = d->species[species];
    const nuzlocke::BattleData& b = form >= 0 && form < int(s.forms.size())
        ? static_cast<const nuzlocke::BattleData&>(s.forms[form]) : static_cast<const nuzlocke::BattleData&>(s);
    for (int a : b.abilities)
        if (a > 0 && a < int(d->abilities.size()))
        {
            const auto& ab = d->abilities[a];
            const bool fx = nuzlocke::abilityHasEffect(ab.key);
            out.append(QVariantMap{{"value", qs(ab.key)}, {"text", qs(ab.de) + (fx ? "" : " (ohne Wirkung)")},
                                   {"pinch", qs(nuzlocke::abilityPinchType(ab.key))}});
        }
    return out;
}

QVariantList PokeHubBridge::itemOptions(int species, bool attacker) const
{
    QVariantList out{QVariantMap{{"value", QString()}, {"text", "Kein Item"}}};
    for (const auto& it : nuzlocke::damageItems())
    {
        if (attacker ? !it.attacker : !it.defender)
            continue;
        if (!it.onlySpecies.empty() && std::find(it.onlySpecies.begin(), it.onlySpecies.end(), species) == it.onlySpecies.end())
            continue;
        out.append(QVariantMap{{"value", QString(it.key)}, {"text", QString::fromUtf8(it.nameDe)}});
    }
    return out;
}

QVariantMap PokeHubBridge::damageMove(int id) const
{
    const nuzlocke::GameData* d = data();
    if (!d || id <= 0 || id >= int(d->moves.size()) || d->moves[id].category == nuzlocke::MoveCategory::Status)
        return {};
    const auto& m = d->moves[id];
    return {
        {"id", id}, {"name", qs(m.de)}, {"type", m.type},
        {"cat", m.category == nuzlocke::MoveCategory::Physical ? "phys" : "spec"},
        {"power", m.power}, {"varPower", m.varPower},
    };
}

QVariantList PokeHubBridge::moveOptions(int species, int form, const QString& query) const
{
    QVariantList out;
    const nuzlocke::GameData* d = data();
    if (!d)
        return out;
    // Was kann das Pokémon lernen? (Level, TM/VM, Tutor, Ei)
    std::vector<int> learn;
    if (species > 0 && species <= d->speciesCount())
    {
        const auto& s = d->species[species];
        const nuzlocke::BattleData& b = form >= 0 && form < int(s.forms.size())
            ? static_cast<const nuzlocke::BattleData&>(s.forms[form]) : static_cast<const nuzlocke::BattleData&>(s);
        for (const auto& [lv, m] : b.learnset.level) learn.push_back(m);
        for (int t : b.learnset.tm) if (t >= 0 && t < int(d->machines.size())) learn.push_back(d->machines[t].move);
        for (int m : b.learnset.tutor) learn.push_back(m);
        for (int m : nuzlocke::eggMoves(*d, species)) learn.push_back(m);
    }
    auto learns = [&](int id) { return std::find(learn.begin(), learn.end(), id) != learn.end(); };
    const QString q = query.trimmed().toLower();
    for (int id = 1; id < int(d->moves.size()); id++)
    {
        const auto& m = d->moves[id];
        if (m.category == nuzlocke::MoveCategory::Status)
            continue;
        const bool hit = q.isEmpty() ? learns(id) : qs(m.de).toLower().contains(q) || qs(m.en).toLower().contains(q);
        if (!hit)
            continue;
        QVariantMap e = damageMove(id);
        e["learn"] = learns(id);
        out.append(e);
    }
    // Lernbare zuerst, dann nach Stärke
    std::stable_sort(out.begin(), out.end(), [](const QVariant& a, const QVariant& b) {
        const auto ma = a.toMap(), mb = b.toMap();
        if (ma["learn"].toBool() != mb["learn"].toBool()) return ma["learn"].toBool();
        return ma["power"].toInt() > mb["power"].toInt();
    });
    return out;
}

QVariantMap PokeHubBridge::damage(const QVariantMap& input) const
{
    const nuzlocke::GameData* d = data();
    if (!d)
        return {{"ok", false}, {"message", "Spieldaten fehlen."}};
    auto side = [](const QVariantMap& m) {
        nuzlocke::DamageSide s;
        s.species = m.value("species").toInt();
        s.form = m.value("form", -1).toInt();
        s.level = std::max(1, std::min(100, m.value("level", 50).toInt()));
        s.nature = std::max(0, std::min(24, m.value("nature", 0).toInt()));
        const QVariantList iv = m.value("iv").toList(), ev = m.value("ev").toList();
        for (int i = 0; i < 6; i++)
        {
            if (i < iv.size()) s.iv[i] = std::max(0, std::min(31, iv[i].toInt()));
            if (i < ev.size()) s.ev[i] = std::max(0, std::min(252, ev[i].toInt()));
        }
        s.stageAtk = m.value("stageAtk").toInt();
        s.stageSpA = m.value("stageSpA").toInt();
        s.stageDef = m.value("stageDef").toInt();
        s.stageSpD = m.value("stageSpD").toInt();
        s.stageSpe = m.value("stageSpe").toInt();
        s.ability = m.value("ability").toString().toStdString();
        s.item = m.value("item").toString().toStdString();
        s.paralyzed = m.value("par").toBool();
        return s;
    };
    nuzlocke::DamageInput in;
    in.atk = side(input.value("atk").toMap());
    in.def = side(input.value("def").toMap());
    in.move = input.value("move").toInt();
    in.powerOverride = input.value("power").toInt();
    in.burn = input.value("burn").toBool();
    in.screens = input.value("screens").toBool();
    const QString w = input.value("weather").toString();
    in.weather = w == "sun" ? nuzlocke::Weather::Sun : w == "rain" ? nuzlocke::Weather::Rain : nuzlocke::Weather::None;
    in.pinch = input.value("pinch").toBool();
    in.defHpPercent = std::max(1, std::min(100, input.value("hp", 100).toInt()));

    const nuzlocke::DamageResult r = nuzlocke::calculateDamage(*d, in);
    if (!r.ok)
        return {{"ok", false}, {"message", qs(r.message)}};

    const QLocale de(QLocale::German);
    auto pct = [&](int dmg) { return de.toString(dmg * 100.0 / std::max(1, r.hp), 'f', 1); };
    auto ko = [&](const nuzlocke::KoInfo& k, const std::vector<int>& later, const std::vector<int>& first) {
        if (std::max(later.back(), first.back()) <= 0)
            return QVariantMap{{"title", "Keine Wirkung"}, {"sub", QString()}, {"hits", 0}};
        if (!k.hits)
            return QVariantMap{{"title", "Kein KO in 8 Treffern"}, {"sub", QString()}, {"hits", 0}};
        QString sub = k.chance >= 1 ? QStringLiteral("garantiert")
                                    : de.toString(k.chance * 100, 'f', 1) + " % Chance"
                                      + (k.sureHits && k.sureHits <= 8 ? QString(" · sicher nach %1 Treffern").arg(k.sureHits) : QString());
        return QVariantMap{{"title", QString("%1-Treffer-KO").arg(k.hits)}, {"sub", sub}, {"hits", k.hits}};
    };
    QVariantList rolls;
    for (int v : r.rolls)
        rolls.append(v);

    const auto& atkName = d->species[in.atk.species].de;
    const auto& defName = d->species[in.def.species].de;
    QString speed;
    if (r.priority > 0)
        speed = qs(atkName) + " zieht zuerst (Priorität)";
    else if (r.speedAtk == r.speedDef)
        speed = "Gleich schnell – der Zufall entscheidet";
    else
        speed = qs(r.speedAtk > r.speedDef ? atkName : defName) + " zieht zuerst";

    QString immune;
    for (const auto& a : d->abilities)
        if (!r.immuneBy.empty() && a.key == r.immuneBy)
            immune = qs(a.de);

    return {
        {"ok", true},
        {"min", r.rolls.front()}, {"max", r.rolls.back()},
        {"minPct", pct(r.rolls.front())}, {"maxPct", pct(r.rolls.back())},
        {"critMin", r.crits.front()}, {"critMax", r.crits.back()},
        {"critMinPct", pct(r.crits.front())}, {"critMaxPct", pct(r.crits.back())},
        {"hp", r.hp}, {"hpCur", r.hpCur},
        {"leftMin", std::max(0, r.hpCur - r.rolls.back())}, {"leftMax", std::max(0, r.hpCur - r.rolls.front())},
        {"barMin", r.rolls.front() / double(std::max(1, r.hp))}, {"barMax", r.rolls.back() / double(std::max(1, r.hp))},
        {"barCur", r.hpCur / double(std::max(1, r.hp))},
        {"ko", ko(r.ko, r.later, r.rolls)}, {"koCrit", ko(r.koCrit, r.laterCrits, r.crits)},
        {"eff", r.eff},
        {"effText", r.eff == 0 ? "Keine Wirkung" : r.eff < 1 ? "Nicht sehr effektiv" : r.eff == 1 ? "Neutral" : "Sehr effektiv"},
        {"stab", r.stab}, {"fixed", r.fixed},
        {"immuneBy", immune},
        {"firstOnly", r.firstOnly.empty() ? QString() : qs(r.firstOnly.front()) + " wirkt nur beim ersten Treffer"},
        {"speed", speed}, {"speedValues", QString("Initiative %1 gegen %2").arg(r.speedAtk).arg(r.speedDef)},
        {"rolls", rolls},
        {"physical", r.physical},
    };
}

QVariantList PokeHubBridge::speciesWithTypes(int t1, int t2) const
{
    QVariantList out;
    const nuzlocke::GameData* d = data();
    if (!d)
        return out;
    for (int id : nuzlocke::speciesWithTypes(*d, t1, t2))
        out.append(QVariantMap{{"id", id}, {"name", QString::fromStdString(d->species[id].de)}});
    return out;
}
