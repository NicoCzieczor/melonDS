// PokéHub Emu – Teil des melonDS-Forks, GPL-3.0

#include "nuzlocke/desktop/PokeHubBridge.h"
#include "nuzlocke/desktop/PokeHubData.h"
#include "nuzlocke/core/game_data.h"
#include "nuzlocke/core/type_calc.h"

#include <QCoreApplication>
#include <QQmlEngine>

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

void PokeHubBridge::registerForQml()
{
    static bool done = false;
    if (done)
        return;
    done = true;
    // Ein Objekt für das ganze Programm; gehört der Anwendung, damit es alle Fenster überlebt
    auto* bridge = new PokeHubBridge(QCoreApplication::instance());
    qmlRegisterSingletonInstance("PokeHub", 1, 0, "Hub", bridge);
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
