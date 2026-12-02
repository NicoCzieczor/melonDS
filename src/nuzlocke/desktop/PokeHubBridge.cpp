// PokéHub Emu – Teil des melonDS-Forks, GPL-3.0

#include "nuzlocke/desktop/PokeHubBridge.h"
#include "nuzlocke/desktop/PokeHubData.h"
#include "nuzlocke/core/catch_calc.h"
#include "nuzlocke/core/game_data.h"
#include "nuzlocke/core/games.h"
#include "nuzlocke/core/log.h"
#include "nuzlocke/core/pokedex.h"
#include "nuzlocke/core/type_calc.h"

#include "EmuInstance.h"
#include "NDS.h"
#include "NDSCart.h"

#include <QCoreApplication>
#include <QLocale>
#include <QQmlEngine>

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
    melonDS::NDS* nds = emu ? emu->getNDS() : nullptr;
    auto* cart = nds ? nds->NDSCartSlot.GetCart() : nullptr;
    if (cart)
    {
        const QString code = QString::fromLatin1(cart->GetHeader().GameCode, 4);
        const nuzlocke::GameId game = nuzlocke::identifyGame(code.toStdString());
        const nuzlocke::GameData* d = data();
        now = {
            {"code", code},
            {"key", qs(game.key)},
            {"name", game.key.empty() ? QStringLiteral("kein Pokémon-Spiel") : qs(game.nameDe)},
            {"hasData", d && !game.key.empty() && d->game == game.key},
        };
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
}

QString PokeHubBridge::gameName() const
{
    const nuzlocke::GameData* d = data();
    return d ? qs(d->gameName) : QString();
}

const nuzlocke::GameData* PokeHubBridge::data() const
{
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

    // Formen (nur wenn es welche mit eigenen Werten gibt)
    QVariantList forms;
    if (!s.forms.empty())
    {
        forms.append(QVariantMap{{"index", -1}, {"name", s.formDe.empty() ? QStringLiteral("Normal") : qs(s.formDe)}});
        for (int i = 0; i < int(s.forms.size()); i++)
            forms.append(QVariantMap{{"index", i}, {"name", qs(s.forms[i].de)}});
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
