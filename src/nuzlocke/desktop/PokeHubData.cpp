// PokéHub Emu – Teil des melonDS-Forks, GPL-3.0

#include "nuzlocke/desktop/PokeHubData.h"
#include "nuzlocke/core/game_data.h"
#include "nuzlocke/core/game_platinum.h"
#include "nuzlocke/core/log.h"
#include "nuzlocke/core/rom_data.h"

#include <map>
#include <memory>
#include <mutex>
#include <string>
#include <vector>

#include <QElapsedTimer>
#include <QFile>

#include "EmuInstance.h"
#include "NDS.h"
#include "NDSCart.h"

namespace pokehub {

const nuzlocke::GameData* originalData(const std::string& name, const std::string& variant)
{
    // Je Datei und Edition einmal laden (auch ein Fehlschlag wird gemerkt). Die Daten bleiben bis zum Programmende
    // liegen – Zeiger darauf dürfen also überall hin (Seiten, Run-Worker, Duo).
    static std::mutex mutex;
    static std::map<std::string, std::unique_ptr<nuzlocke::GameData>> loaded;
    std::lock_guard<std::mutex> lock(mutex);
    const std::string key = name + "#" + variant;
    if (auto it = loaded.find(key); it != loaded.end())
        return it->second.get();
    std::unique_ptr<nuzlocke::GameData>& data = loaded[key];

    QElapsedTimer timer;
    timer.start();

    QFile file(":/pokehub/data/" + QString::fromStdString(name));
    if (!file.open(QIODevice::ReadOnly))
    {
        nuzlocke::Log::write("Spieldaten fehlen in der Programmdatei (" + name + ")");
        return nullptr;
    }
    const QByteArray bytes = file.readAll();

    std::string error;
    data = nuzlocke::GameData::fromJson(bytes.toStdString(), &error, variant);
    if (!data)
    {
        nuzlocke::Log::write("Spieldaten konnten nicht gelesen werden (" + name + "): " + error);
        return nullptr;
    }

    nuzlocke::Log::write("Spieldaten geladen (" + name + (variant.empty() ? "" : ", " + data->gameName) + "): "
                         + std::to_string(data->speciesCount()) + " Pokémon, "
                         + std::to_string(data->moveCount()) + " Attacken, "
                         + std::to_string(data->types.size()) + " Typen ("
                         + std::to_string(timer.elapsed()) + " ms)");
    return data.get();
}

const nuzlocke::GameData* originalData()
{
    return originalData(nuzlocke::platinumModule().dataFile());
}

const nuzlocke::GameData* romData(EmuInstance* inst, const nuzlocke::GameData* original, std::string* summary)
{
    // Zwischenspeicher: dieselbe ROM (gleicher Fingerabdruck der gelesenen Dateien) mit denselben Originaldaten wird
    // nur einmal gelesen. Der Zeiger bleibt gültig, bis romData mit einer anderen ROM aufgerufen wird.
    static std::unique_ptr<nuzlocke::GameData> cached;
    static uint64_t cachedPrint = 0;
    static const nuzlocke::GameData* cachedOriginal = nullptr;
    static std::string cachedSummary;

    melonDS::NDS* nds = inst ? inst->getNDS() : nullptr;
    auto* cart = nds ? nds->NDSCartSlot.GetCart() : nullptr;
    if (!original || !cart || !cart->GetROM() || cart->GetROMLength() < 0x200)
        return nullptr;

    const uint64_t print = nuzlocke::romDataFingerprint(cart->GetROM(), cart->GetROMLength());
    if (!print)
        return nullptr;
    if (print != cachedPrint || original != cachedOriginal)
    {
        cachedPrint = print;
        cachedOriginal = original;
        cachedSummary.clear();
        QElapsedTimer timer;
        timer.start();
        nuzlocke::RomDataReport rep;
        std::string error;
        cached = nuzlocke::gameDataFromRom(*original, cart->GetROM(), cart->GetROMLength(), &rep, &error);
        if (!cached)
            nuzlocke::Log::write("ROM-Daten nicht gelesen: " + error);
        else
        {
            cachedSummary = nuzlocke::romDataSummary(rep);
            nuzlocke::Log::write("ROM-Daten gelesen (" + rep.gameCode + ", " + std::to_string(timer.elapsed()) + " ms): "
                                 + (cachedSummary.empty() ? "wie das Original" : cachedSummary));
        }
    }
    if (summary)
        *summary = cachedSummary;
    return cached.get();
}

} // namespace pokehub
