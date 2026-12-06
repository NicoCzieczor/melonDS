// PokéHub Emu – Teil des melonDS-Forks, GPL-3.0
//
// Brücke zwischen QML-Seiten und nuzlocke-core. In QML als Singleton „Hub“ (import PokeHub).
// Rechnet nichts selbst: ruft nur die Kern-Funktionen auf und wandelt die Ergebnisse in QML-Listen/-Objekte um.
// (Android bekommt später dieselben Kern-Funktionen über JNI.)

#pragma once

#include <memory>

#include <QObject>
#include <QPointer>
#include <QVariantList>
#include <QVariantMap>

namespace nuzlocke { class GameData; class Session; struct LiveSave; struct Pokemon; struct RunState; struct SaveContents; }
class EmuInstance;

class PokeHubBridge : public QObject
{
    Q_OBJECT
    Q_PROPERTY(bool dataReady READ dataReady CONSTANT)
    // [{ id, key, de, en }] – nur echte Typen (ohne „???“)
    Q_PROPERTY(QVariantList types READ types CONSTANT)
    // Spiel, aus dem die angezeigten Daten stammen („Platin“)
    Q_PROPERTY(QString gameName READ gameName NOTIFY dataChanged)
    // Im Emulator geladenes Spiel: { code: "CPUD", key, name, hasData } – leer, wenn keins geladen ist
    Q_PROPERTY(QVariantMap loadedGame READ loadedGame NOTIFY loadedGameChanged)

    // Datenquelle: "original" (eingebaut) oder "rom" (aus dem geladenen Spiel, z. B. randomisiert)
    Q_PROPERTY(QString dataSource READ dataSource WRITE setDataSource NOTIFY dataChanged)
    // Gibt es lesbare Daten aus der ROM? (nur Platin)
    Q_PROPERTY(bool romAvailable READ romAvailable NOTIFY dataChanged)
    // Was in der ROM anders ist als im Original („490 Pokémon mit anderen Fundorten, …“)
    Q_PROPERTY(QString romSummary READ romSummary NOTIFY dataChanged)
    // „Originaldaten“ / „Daten aus dem Spiel“
    Q_PROPERTY(QString dataLabel READ dataLabel NOTIFY dataChanged)
    // Zählt bei jedem Datenwechsel hoch. QML-Bindungen, die Hub-Methoden aufrufen, lesen sie mit
    // (z. B. „(Hub.revision, Hub.speciesDetail(id, form))“), damit sie beim Umschalten neu rechnen.
    Q_PROPERTY(int revision READ revision NOTIFY dataChanged)

    // Live-Spielstand für die Team-Seite. Die Bridge fragt die Session alle 250 ms ab und baut nur bei Änderung neu:
    // { state: "none" (kein Spiel läuft) | "other" (kein Platin) | "search" | "live" | "lost" (letzter Stand),
    //   inBattle, trainer: { name, tid, badges, playTime }, party: [Pokémon], daycare: [Pokémon], boxed, currentBox,
    //   boxNames: [Text] }. Pokémon: siehe monMap() in PokeHubBridge.cpp.
    Q_PROPERTY(QVariantMap live READ live NOTIFY liveChanged)
    // Zählt bei jedem neuen Live-Stand hoch (für Bindungen an liveBox)
    Q_PROPERTY(int liveRevision READ liveRevision NOTIFY liveChanged)

    // Run-Zustand für die Team-Seite: { dead: { Schlüssel: { level, time } }, cap: { level, name, final, over: [{ nick, level }] } }
    Q_PROPERTY(QVariantMap run READ run NOTIFY runChanged)
    // Protokoll für „Verlauf“ (älteste zuerst): [{ type, name, sub, species, time, chapter, badge }]
    Q_PROPERTY(QVariantList runLog READ runLog NOTIFY runChanged)
    // Run-Seite: { hasRun, next (Index des nächsten Kampfs), doneCount, capLevel,
    //   fights: [{ cls, kind, name, place, ace, cap, badge, done }],
    //   badges: [{ bit, earned }] (Arenen-Reihenfolge), caught, dead, gone,
    //   graves: [{ species, name, level, place, time }], goneList: [{ species, name, level }] }
    Q_PROPERTY(QVariantMap runPage READ runPage NOTIFY runChanged)

public:
    explicit PokeHubBridge(QObject* parent = nullptr);

    // Einmal pro Programm in QML anmelden (vor dem ersten Laden einer QML-Datei)
    static void registerForQml();
    static PokeHubBridge* instance();

    // Welches Emulator-Fenster gerade PokéHub zeigt (für das geladene Spiel)
    void setEmuInstance(EmuInstance* inst);
    // Geladenes Spiel neu lesen (beim Öffnen von PokéHub, nach ROM-Wechsel)
    Q_INVOKABLE void refreshLoadedGame();

    bool dataReady() const;
    QVariantList types() const;
    QString gameName() const;
    QVariantMap loadedGame() const { return loaded; }

    QString dataSource() const { return useRom ? QStringLiteral("rom") : QStringLiteral("original"); }
    void setDataSource(const QString& source);
    bool romAvailable() const { return rom != nullptr; }
    QString romSummary() const { return romText; }
    QString dataLabel() const;
    int revision() const { return rev; }
    QVariantMap live() const { return liveMap; }
    int liveRevision() const { return liveRev; }
    QVariantMap run() const { return runMap; }
    QVariantList runLog() const { return runLogList; }
    QVariantMap runPage() const { return runPageMap; }

    // Tod von Hand zurücknehmen (Nico: K.O. = sofort tot, aber rücknehmbar)
    Q_INVOKABLE void reviveMon(const QString& key);

    // Eine Box des Live-Spielstands: 30 Einträge, Pokémon oder null (leerer Platz)
    Q_INVOKABLE QVariantList liveBox(int box) const;

    // Zeile ins PokéHub-Log (build/pokehub.log) – console.log aus QML sieht man unter Windows nicht
    Q_INVOKABLE void log(const QString& text) const;

signals:
    void loadedGameChanged();
    void dataChanged();
    void liveChanged();
    void runChanged();

public:

    // Typen-Seite
    Q_INVOKABLE double effectiveness(int atk, int def1, int def2) const;
    // { x4: [Typ-Nr.], x2: […], x1, x05, x025, x0 }
    Q_INVOKABLE QVariantMap defenseProfile(int def1, int def2) const;
    Q_INVOKABLE QVariantMap offenseProfile(int atk) const;
    // [{ id, name }] – Pokémon mit genau dieser Typ-Kombination (def2 = -1: nur ein Typ)
    Q_INVOKABLE QVariantList speciesWithTypes(int t1, int t2) const;

    // Pokédex
    // [{ id, name, types: [Typ-Nr.] }] – Suche nach Name oder Nummer, leer = alle
    Q_INVOKABLE QVariantList searchSpecies(const QString& query) const;
    // Alles für die Detailseite; form = -1 Grundform, sonst Index in den Formen
    Q_INVOKABLE QVariantMap speciesDetail(int id, int form) const;

    // Fangrate: input = { species, form, level, hp, falseSwipe, status: "none|sleep|other", firstTurn, dark, diving,
    // caught, turn } → { catchRate, maxHp, balls: [{ key, name, probability, throws, note, multiplier }] }
    Q_INVOKABLE QVariantMap catchChances(const QVariantMap& input) const;

    // Schadensrechner – Auswahllisten als [{ value, text }]
    Q_INVOKABLE QVariantList natureOptions() const;
    Q_INVOKABLE QVariantList abilityOptions(int species, int form) const;
    Q_INVOKABLE QVariantList itemOptions(int species, bool attacker) const;
    // Schadens-Attacken: leere Suche = was das Pokémon lernen kann, sonst alle passenden
    // [{ id, name, type, cat, power, varPower, learn }]
    Q_INVOKABLE QVariantList moveOptions(int species, int form, const QString& query) const;
    // Eine Schadens-Attacke { id, name, type, cat, power, varPower } – leer, wenn es keine (mehr) ist
    Q_INVOKABLE QVariantMap damageMove(int id) const;
    // input = { atk: Seite, def: Seite, move, power, burn, screens, weather: "none|sun|rain", pinch, hp }
    // Seite = { species, form, level, nature, iv: [6], ev: [6], stageAtk, stageSpA, stageDef, stageSpD, stageSpe,
    //           ability, item, par } → fertige Anzeige-Texte und Zahlen
    Q_INVOKABLE QVariantMap damage(const QVariantMap& input) const;

private:
    const nuzlocke::GameData* data() const;
    void pollLive();
    bool refreshLive(nuzlocke::Session* session);   // true = neuer Live-Stand
    void buildRunLog();
    void buildRunMap();
    void buildRunPage();
    std::array<bool, 8> currentBadges() const;   // Orden: aus dem Live-Stand, sonst aus dem Run
    // Story-Kämpfe geschafft: aus dem Live-Stand (Marker), sonst nur über die Orden aus dem Run
    std::vector<bool> currentFightsDone(const nuzlocke::GameData& d) const;
    QVariantMap monMap(const nuzlocke::GameData& d, const nuzlocke::Pokemon& m, bool fromBattle) const;

    // Run-Zustand (aus der Session, nur bei neuer Revision geholt)
    std::shared_ptr<const nuzlocke::RunState> runState;
    nuzlocke::Session* runSession = nullptr;
    uint64_t runSeen = UINT64_MAX;
    int runDataRev = -1;
    QVariantMap runMap;
    QVariantList runLogList;
    QVariantMap runPageMap;

    // Live-Spielstand: zuletzt gelesener roher Stand, entschlüsselt (mit den Daten von dataRevision)
    std::shared_ptr<const nuzlocke::LiveSave> liveSave;
    std::shared_ptr<const nuzlocke::SaveContents> liveContents;
    QVariantMap liveMap;
    QString liveState;
    int liveRev = 0;
    int liveDataRev = -1;

    EmuInstance* emu = nullptr;
    QVariantMap loaded;
    const nuzlocke::GameData* rom = nullptr;    // gehört pokehub::romData (Zwischenspeicher)
    QString romText;
    bool useRom = true;                         // Standard: Daten aus dem Spiel, sobald es welche gibt
    int rev = 0;
};
