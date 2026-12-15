// PokéHub Emu – Teil des melonDS-Forks, GPL-3.0
//
// Die Seiten-Daten baut der Kern (core/hub_views, JSON) – hier nur: abfragen, zwischenspeichern, in QVariant umwandeln
// (PokeHubJson) und QML Bescheid geben. Android benutzt dieselben Kern-Funktionen.

#include "nuzlocke/desktop/PokeHubBridge.h"
#include "nuzlocke/desktop/PokeHub.h"
#include "nuzlocke/desktop/PokeHubData.h"
#include "nuzlocke/desktop/PokeHubDuo.h"
#include "nuzlocke/desktop/PokeHubJson.h"
#include "nuzlocke/core/duo_state.h"
#include "nuzlocke/core/game_data.h"
#include "nuzlocke/core/game_module.h"
#include "nuzlocke/core/games.h"
#include "nuzlocke/core/hub_views.h"
#include "nuzlocke/core/locator.h"
#include "nuzlocke/core/log.h"
#include "nuzlocke/core/save_block.h"
#include "nuzlocke/core/session.h"
#include "nuzlocke/core/type_calc.h"

#include "EmuInstance.h"
#include "EmuThread.h"
#include "NDS.h"
#include "NDSCart.h"

#include <QClipboard>
#include <QCoreApplication>
#include <QFile>
#include <QGuiApplication>
#include <QQmlEngine>
#include <QTimer>

namespace views = nuzlocke::views;
using pokehub::toVariantList;
using pokehub::toVariantMap;

namespace {
QString qs(const std::string& s) { return QString::fromStdString(s); }
} // namespace

struct PokeHubBridge::DuoPreview
{
    nlohmann::json status;
    int mySlot = 1;
    nuzlocke::duo::Shared shared;
};

PokeHubBridge::PokeHubBridge(QObject* parent) : QObject(parent)
{
    // Live-Spielstand: nur eine Zahl abfragen; neu gebaut wird nur, wenn sich etwas geändert hat
    auto* timer = new QTimer(this);
    connect(timer, &QTimer::timeout, this, &PokeHubBridge::pollLive);
    timer->start(250);

    // Foto-Modus: Spielwechsel nachspielen (POKEHUB_SHOT_SWITCH = "<datendatei>#<spiel>@<ms nach dem Start>",
    // scripts/shot.sh SHOT_SWITCH) – zeigt, wie offene Seiten mit den Daten eines anderen Spiels umgehen
    const QString shotSwitch = qEnvironmentVariable("POKEHUB_SHOT_SWITCH");
    if (!shotSwitch.isEmpty())
    {
        const int at = shotSwitch.lastIndexOf('@');
        const QString spec = shotSwitch.left(at);
        QTimer::singleShot(shotSwitch.mid(at + 1).toInt(), this, [this, spec] {
            const int hash = spec.indexOf('#');
            const std::string file = (hash < 0 ? spec : spec.left(hash)).toStdString();
            const std::string variant = hash < 0 ? std::string() : spec.mid(hash + 1).toStdString();
            if (const nuzlocke::GameData* d = pokehub::originalData(file, variant))
            {
                gameData = d;
                rom = nullptr;
                rev++;
                nuzlocke::Log::write("Foto-Modus: Daten gewechselt auf " + file);
                emit dataChanged();
            }
        });
    }
}

void PokeHubBridge::pollLive()
{
    // ROM gewechselt → geladenes Spiel neu lesen, auch bei offenem PokéHub ohne Klick (vorher nur beim Aktivieren des
    // Fensters – nach Weiß 2 → Platin stand bis zum nächsten Klick „Nur Platin“, Nicos Test 13.12.2026). Den Spielcode
    // merkt sich der Emu-Thread nach jedem Frame; ändert er sich, ist die neue Cart schon geladen.
    const std::string code = emu ? pokehub::gameCodeFor(emu) : std::string();
    if (!code.empty() && QString::fromLatin1(code.data(), int(code.size())) != loaded.value("code").toString())
        refreshLoadedGame();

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
        // Foto-Modus: Run aus einer Datei (POKEHUB_SHOT_RUN, scripts/shot.sh SHOT_RUN) – auf dem Titelbild gibt es keinen
        static const QString previewRun = qEnvironmentVariable("POKEHUB_SHOT_RUN");
        if (!runState && !previewRun.isEmpty())
        {
            QFile f(previewRun);
            auto r = std::make_shared<nuzlocke::RunState>();
            if (f.open(QIODevice::ReadOnly) && nuzlocke::runFromJson(f.readAll().toStdString(), *r))
                runState = r;
        }
        buildRunLog();
    }
    // Level-Cap hängt am Team (live) und an den Toten (Run)
    if (liveDirty || runDirty)
    {
        buildRunMap();
        buildRunPage();
        emit runChanged();
    }
    // Begegnungen: Ort (live), Run, laufender Kampf, Sperren des Soul-Link-Partners (Duo)
    const uint64_t br = session ? session->battleRevision() : 0;
    PokeHubDuo* duo = PokeHubDuo::instance();
    const uint64_t dr = duo ? duo->host().revision() : 0;
    if (liveDirty || runDirty || br != battleSeen || dr != routesDuoSeen)
    {
        battleSeen = br;
        routesDuoSeen = dr;
        const nuzlocke::GameData* d = data();
        const std::shared_ptr<const nuzlocke::LiveBattle> battle = session ? session->battle() : nullptr;
        const nuzlocke::duo::Host::PartnerBlocks partner = duo ? duo->host().partnerBlocks() : nuzlocke::duo::Host::PartnerBlocks();
        routesMap = d ? toVariantMap(views::routes(*d, runState.get(), liveContents.get(), battle.get(), &partner.blocked, partner.name))
                      : QVariantMap();
        emit routesChanged();
    }
    pollDuo();
}

void PokeHubBridge::pollDuo()
{
    // Foto-Modus: Duo-Vorschau aus einer Datei statt der echten Verbindung (nuzlocke_check … duo-preview, scripts/shot.sh)
    static const QString previewFile = qEnvironmentVariable("POKEHUB_SHOT_DUO");
    if (!previewFile.isEmpty())
    {
        if (!duoPreview)
        {
            duoPreview = std::make_shared<DuoPreview>();
            QFile f(previewFile);
            const nlohmann::json j = f.open(QIODevice::ReadOnly)
                ? nlohmann::json::parse(f.readAll().toStdString(), nullptr, false) : nlohmann::json();
            if (j.is_object())
            {
                duoPreview->status = j.value("status", nlohmann::json::object());
                duoPreview->mySlot = j.value("mySlot", 1);
                if (auto sh = nuzlocke::duo::sharedFromJson(j.value("shared", nlohmann::json())))
                    duoPreview->shared = *sh;
            }
        }
        const nuzlocke::GameData* d = data();
        if (d && (duoPreviewSeen != duoPreviewRev || rev != duoDataRev))
        {
            duoPreviewSeen = duoPreviewRev;
            duoDataRev = rev;
            const DuoPreview& p = *duoPreview;
            duoMap = toVariantMap(views::duoPage(*d, p.status, p.shared, p.mySlot, nullptr));
            duoLinksVar = pokehub::toVariant(views::duoLinks(*d, p.shared, p.mySlot));
            emit duoChanged();
            emit duoLinksChanged();
        }
        return;
    }

    PokeHubDuo* duo = PokeHubDuo::instance();
    const nuzlocke::GameData* d = data();
    if (!duo || !d)
        return;
    nuzlocke::duo::Host& host = duo->host();
    const uint64_t r = host.revision();
    if (r != duoSeen || rev != duoDataRev)
    {
        duoSeen = r;
        duoDataRev = rev;
        duoMap = toVariantMap(host.page(*d, uint64_t(rev)));
        emit duoChanged();
    }
    const uint64_t lr = host.linksRevision(*d, uint64_t(rev));
    if (lr != duoLinksSeen || rev != duoLinksDataRev)
    {
        duoLinksSeen = lr;
        duoLinksDataRev = rev;
        duoLinksVar = pokehub::toVariant(host.links(*d, uint64_t(rev)));
        emit duoLinksChanged();
    }
}

void PokeHubBridge::duoCreate() { if (PokeHubDuo* duo = PokeHubDuo::instance()) duo->create(); }
void PokeHubBridge::duoJoin(const QString& code) { if (PokeHubDuo* duo = PokeHubDuo::instance()) duo->join(code); }
void PokeHubBridge::duoLeave() { if (PokeHubDuo* duo = PokeHubDuo::instance()) duo->leave(); }
void PokeHubBridge::duoClearError() { if (PokeHubDuo* duo = PokeHubDuo::instance()) duo->clearError(); }

bool PokeHubBridge::duoLinkAction(const QString& act, const QString& a, const QString& b)
{
    if (duoPreview)   // Foto-Modus: auf dem Vorschau-Stand ausführen
    {
        const auto edit = nuzlocke::duo::linkAction(duoPreview->shared, act.toStdString(), a.toStdString(), b.toStdString());
        nuzlocke::Log::write("Vorschau: Paar " + act.toStdString() + " " + a.toStdString() + " " + b.toStdString()
                             + (edit ? "" : " – abgelehnt"));
        if (!edit)
            return false;
        duoPreview->shared.pins = edit->pins;
        duoPreview->shared.locks = edit->locks;
        duoPreviewRev++;
        pollDuo();
        return true;
    }
    PokeHubDuo* duo = PokeHubDuo::instance();
    return duo && duo->linkAction(act, a, b);
}

bool PokeHubBridge::duoFateAction(const QString& act, const QString& a, const QString& b)
{
    if (duoPreview)
    {
        nuzlocke::Log::write("Vorschau: Tod " + act.toStdString() + " " + a.toStdString() + " " + b.toStdString());
        return true;
    }
    PokeHubDuo* duo = PokeHubDuo::instance();
    return duo && duo->fateAction(act, a, b);
}

QVariantMap PokeHubBridge::duoPick(const QString& key) const
{
    if (duoPreview)
    {
        const nuzlocke::GameData* d = data();
        return d ? toVariantMap(views::duoPick(*d, duoPreview->shared, duoPreview->mySlot, key.toStdString())) : QVariantMap();
    }
    PokeHubDuo* duo = PokeHubDuo::instance();
    const nuzlocke::GameData* d = data();
    return duo && d ? toVariantMap(duo->host().pick(*d, key.toStdString())) : QVariantMap();
}

void PokeHubBridge::copyText(const QString& text) const
{
    if (QClipboard* clip = QGuiApplication::clipboard())
        clip->setText(text);
}

bool PokeHubBridge::refreshLive(nuzlocke::Session* session)
{
    const bool running = emu && emu->getEmuThread() && emu->getEmuThread()->emuIsActive();
    const nuzlocke::Session::Live l = session ? session->live() : nuzlocke::Session::Live{};

    QString state;
    if (!running)
        state = "none";
    else if (loaded.contains("code") && !loaded.value("supported").toBool())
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
                  nuzlocke::readLive(*d, *liveSave)))
            : nullptr;
    }
    liveDataRev = rev;

    liveMap = d ? toVariantMap(views::live(*d, state.toStdString(), liveSave.get(), liveContents.get()))
                : QVariantMap{{"state", state}};
    liveRev++;
    emit liveChanged();
    return true;
}

void PokeHubBridge::buildRunLog()
{
    const nuzlocke::GameData* d = data();
    runLogList = d ? toVariantList(views::runLog(*d, runState.get())) : QVariantList();
}

void PokeHubBridge::buildRunMap()
{
    const nuzlocke::GameData* d = data();
    runMap = d ? toVariantMap(views::runSummary(*d, runState.get(), liveContents.get()))
               : QVariantMap{{"dead", QVariantMap()}};
}

void PokeHubBridge::buildRunPage()
{
    const nuzlocke::GameData* d = data();
    runPageMap = d ? toVariantMap(views::runPage(*d, runState.get(), liveContents.get())) : QVariantMap();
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
    const nuzlocke::GameData* d = data();
    return d ? toVariantList(views::box(*d, liveContents.get(), box)) : QVariantList();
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
    const nuzlocke::GameData* original = nullptr;
    const nuzlocke::GameData* romNow = nullptr;
    std::string summary;
    melonDS::NDS* nds = emu ? emu->getNDS() : nullptr;
    auto* cart = nds ? nds->NDSCartSlot.GetCart() : nullptr;
    if (cart)
    {
        const QString code = QString::fromLatin1(cart->GetHeader().GameCode, 4);
        const nuzlocke::GameId game = nuzlocke::identifyGame(code.toStdString());
        // Originaldaten des Spiels (S2/W2: eine Datei, die Edition wählt die wilden Pokémon)
        original = game.dataFile.empty() ? nullptr : pokehub::originalData(game.dataFile, game.key);
        const bool hasData = original != nullptr;
        now = {
            {"code", code},
            {"key", qs(game.key)},
            {"name", game.key.empty() ? QStringLiteral("kein Pokémon-Spiel") : qs(game.nameDe)},
            {"hasData", hasData},
            // PokéHub kann das Spiel live lesen (es gibt ein Spielmodul)
            {"supported", nuzlocke::moduleForCode(code.toStdString()) != nullptr},
        };
        // Daten aus der ROM (Platin, S2/W2 – für andere Spiele liefert romData nichts)
        if (hasData)
            romNow = pokehub::romData(emu, original, &summary);
    }
    // Ohne geladenes Spiel bleiben die Daten des zuletzt geladenen stehen (Spiel nur beendet, nicht gewechselt)
    if (cart && original != gameData)
    {
        gameData = original;
        rev++;
        emit dataChanged();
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
    // Spiel ohne eigene Daten (Diamant …) oder keins geladen: Platin
    return gameData ? gameData : pokehub::originalData();
}

int PokeHubBridge::generation() const
{
    const nuzlocke::GameData* d = data();
    return d ? d->generation : 4;
}

int PokeHubBridge::speciesCount() const
{
    const nuzlocke::GameData* d = data();
    return d ? d->speciesCount() : 0;
}

QString PokeHubBridge::spriteBase() const
{
    const nuzlocke::GameData* d = data();
    return d ? qs(d->spriteBase) : QString();
}

bool PokeHubBridge::dataReady() const
{
    return data() != nullptr;
}

// ── Nachschlage-Seiten: nur Kern aufrufen und umwandeln ─────────────────────────────────────────────────────────

QVariantList PokeHubBridge::types() const
{
    const nuzlocke::GameData* d = data();
    return d ? toVariantList(views::types(*d)) : QVariantList();
}

double PokeHubBridge::effectiveness(int atk, int def1, int def2) const
{
    const nuzlocke::GameData* d = data();
    return d ? nuzlocke::typeEffectiveness(*d, atk, def1, def2) : 1.0;
}

QVariantMap PokeHubBridge::defenseProfile(int def1, int def2) const
{
    const nuzlocke::GameData* d = data();
    return d ? toVariantMap(views::defenseProfile(*d, def1, def2)) : QVariantMap();
}

QVariantMap PokeHubBridge::offenseProfile(int atk) const
{
    const nuzlocke::GameData* d = data();
    return d ? toVariantMap(views::offenseProfile(*d, atk)) : QVariantMap();
}

QVariantList PokeHubBridge::speciesWithTypes(int t1, int t2) const
{
    const nuzlocke::GameData* d = data();
    return d ? toVariantList(views::speciesWithTypes(*d, t1, t2)) : QVariantList();
}

QVariantList PokeHubBridge::searchSpecies(const QString& query) const
{
    const nuzlocke::GameData* d = data();
    return d ? toVariantList(views::searchSpecies(*d, query.toStdString())) : QVariantList();
}

QVariantMap PokeHubBridge::speciesDetail(int id, int form) const
{
    const nuzlocke::GameData* d = data();
    return d ? toVariantMap(views::speciesDetail(*d, id, form)) : QVariantMap();
}

QVariantMap PokeHubBridge::catchChances(const QVariantMap& input) const
{
    const nuzlocke::GameData* d = data();
    return d ? toVariantMap(views::catchChances(*d, pokehub::toJson(input))) : QVariantMap();
}

QVariantList PokeHubBridge::natureOptions() const
{
    const nuzlocke::GameData* d = data();
    return d ? toVariantList(views::natureOptions(*d)) : QVariantList();
}

QVariantList PokeHubBridge::abilityOptions(int species, int form) const
{
    const nuzlocke::GameData* d = data();
    return d ? toVariantList(views::abilityOptions(*d, species, form)) : QVariantList();
}

QVariantList PokeHubBridge::itemOptions(int species, bool attacker) const
{
    const nuzlocke::GameData* d = data();
    return d ? toVariantList(views::itemOptions(*d, species, attacker)) : QVariantList();
}

QVariantMap PokeHubBridge::damageMove(int id) const
{
    const nuzlocke::GameData* d = data();
    return d ? toVariantMap(views::damageMove(*d, id)) : QVariantMap();
}

QVariantList PokeHubBridge::moveOptions(int species, int form, const QString& query) const
{
    const nuzlocke::GameData* d = data();
    return d ? toVariantList(views::moveOptions(*d, species, form, query.toStdString())) : QVariantList();
}

QVariantMap PokeHubBridge::damage(const QVariantMap& input) const
{
    const nuzlocke::GameData* d = data();
    if (!d)
        return {{"ok", false}, {"message", "Spieldaten fehlen."}};
    return toVariantMap(views::damage(*d, pokehub::toJson(input)));
}
