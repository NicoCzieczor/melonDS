// PokéHub Emu – Teil des melonDS-Forks, GPL-3.0
//
// Brücke zwischen QML-Seiten und nuzlocke-core. In QML als Singleton „Hub“ (import PokeHub).
// Rechnet nichts selbst: ruft nur die Kern-Funktionen auf und wandelt die Ergebnisse in QML-Listen/-Objekte um.
// (Android bekommt später dieselben Kern-Funktionen über JNI.)

#pragma once

#include <QObject>
#include <QPointer>
#include <QVariantList>
#include <QVariantMap>

namespace nuzlocke { class GameData; }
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

signals:
    void loadedGameChanged();
    void dataChanged();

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

    EmuInstance* emu = nullptr;
    QVariantMap loaded;
    const nuzlocke::GameData* rom = nullptr;    // gehört pokehub::romData (Zwischenspeicher)
    QString romText;
    bool useRom = true;                         // Standard: Daten aus dem Spiel, sobald es welche gibt
    int rev = 0;
};
