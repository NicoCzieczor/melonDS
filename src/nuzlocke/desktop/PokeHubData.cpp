// PokéHub Emu – Teil des melonDS-Forks, GPL-3.0

#include "nuzlocke/desktop/PokeHubData.h"
#include "nuzlocke/core/game_data.h"
#include "nuzlocke/core/log.h"

#include <memory>
#include <string>

#include <QElapsedTimer>
#include <QFile>

namespace pokehub {

const nuzlocke::GameData* originalData()
{
    static std::unique_ptr<nuzlocke::GameData> data;
    static bool tried = false;
    if (tried)
        return data.get();
    tried = true;

    QElapsedTimer timer;
    timer.start();

    QFile file(":/pokehub/data/pt-original.json");
    if (!file.open(QIODevice::ReadOnly))
    {
        nuzlocke::Log::write("Spieldaten fehlen in der Programmdatei (pt-original.json)");
        return nullptr;
    }
    const QByteArray bytes = file.readAll();

    std::string error;
    data = nuzlocke::GameData::fromJson(bytes.toStdString(), &error);
    if (!data)
    {
        nuzlocke::Log::write("Spieldaten konnten nicht gelesen werden: " + error);
        return nullptr;
    }

    nuzlocke::Log::write("Spieldaten geladen: " + std::to_string(data->speciesCount()) + " Pokémon, "
                         + std::to_string(data->moveCount()) + " Attacken, "
                         + std::to_string(data->types.size()) + " Typen ("
                         + std::to_string(timer.elapsed()) + " ms)");
    return data.get();
}

} // namespace pokehub
