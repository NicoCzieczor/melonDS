// PokéHub Emu – Teil des melonDS-Forks, GPL-3.0

#include "nuzlocke/core/session.h"
#include "nuzlocke/core/log.h"

#include <string>

namespace nuzlocke {

void Session::onFrame(const uint8_t* ram, uint32_t mask)
{
    const uint64_t n = frames.fetch_add(1, std::memory_order_relaxed);
    if (n == 0)
    {
        const size_t kb = (size_t(mask) + 1) / 1024;
        Log::write("Modul aktiv – Main-RAM " + std::to_string(kb) + " KB");
    }

    // Normalfall: niemand will eine Kopie → nur ein atomarer Lesezugriff pro Frame.
    if (copyRequested.load(std::memory_order_acquire))
    {
        std::lock_guard<std::mutex> lock(copyMutex);
        if (copyRequested.exchange(false))
        {
            // 4 MB kopieren dauert deutlich unter einer Millisekunde – das Spiel merkt davon nichts.
            copyPromise.set_value(std::vector<uint8_t>(ram, ram + size_t(mask) + 1));
        }
    }
}

std::future<std::vector<uint8_t>> Session::requestRamCopy()
{
    std::lock_guard<std::mutex> lock(copyMutex);
    copyPromise = std::promise<std::vector<uint8_t>>();
    std::future<std::vector<uint8_t>> result = copyPromise.get_future();
    copyRequested.store(true, std::memory_order_release);
    return result;
}

} // namespace nuzlocke
