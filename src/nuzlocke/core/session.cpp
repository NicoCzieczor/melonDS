// PokéHub Emu – Teil des melonDS-Forks, GPL-3.0

#include "nuzlocke/core/session.h"
#include "nuzlocke/core/log.h"

#include <fstream>
#include <string>

namespace nuzlocke {

Session::~Session()
{
    {
        std::lock_guard<std::mutex> lock(workMutex);
        stopWorker = true;
    }
    workCv.notify_one();
    if (worker.joinable())
        worker.join();   // wartet, bis der Worker seinen Lesevorgang beendet hat (wenige ms)
}

void Session::onFrame(const uint8_t* ram, uint32_t mask)
{
    const uint64_t n = frames.fetch_add(1, std::memory_order_relaxed);
    const size_t size = size_t(mask) + 1;
    if (n == 0)
        Log::write("Modul aktiv – Main-RAM " + std::to_string(size / 1024) + " KB");

    // Normalfall: niemand will eine Kopie → nur ein atomarer Lesezugriff pro Frame.
    if (copyRequested.load(std::memory_order_acquire))
    {
        std::lock_guard<std::mutex> lock(copyMutex);
        if (copyRequested.exchange(false))
        {
            // 4 MB kopieren dauert deutlich unter einer Millisekunde – das Spiel merkt davon nichts.
            copyPromise.set_value(std::vector<uint8_t>(ram, ram + size));
        }
    }

    // Live-Spielstand: alle READ_EVERY Frames eine Kopie für den Worker – nur, wenn er mit der letzten fertig ist
    if (n % READ_EVERY == READ_EVERY - 1 && !workPending.load(std::memory_order_acquire))
    {
        if (!worker.joinable())
            worker = std::thread(&Session::workerLoop, this);
        ramCopy.assign(ram, ram + size);   // gleiche Größe → kein neuer Speicher, nur kopieren
        ramFrame = n;
        {
            // Unter dem Mutex setzen, damit der Worker das Aufwecken nicht verpasst
            std::lock_guard<std::mutex> lock(workMutex);
            workPending.store(true, std::memory_order_release);
        }
        workCv.notify_one();
    }
}

void Session::workerLoop()
{
    for (;;)
    {
        {
            std::unique_lock<std::mutex> lock(workMutex);
            workCv.wait(lock, [this] { return stopWorker || workPending.load(std::memory_order_acquire); });
            if (stopWorker)
                return;
        }

        const bool fresh = locator.update(ramCopy.data(), ramCopy.size(), ramFrame);
        std::string dumpDir;
        {
            std::lock_guard<std::mutex> lock(liveMutex);
            const LocatorStatus& s = locator.status();
            const bool statusChanged = s.state != liveNow.status.state || s.address != liveNow.status.address;
            liveNow.status = s;
            liveNow.save = locator.save();
            if (fresh || statusChanged)
                liveRev.fetch_add(1, std::memory_order_release);
            dumpDir = diagDir;
        }

        // Fehlersuche: hängt der Stand, die RAM-Kopie für die Auswertung ohne Emulator sichern (Datei schreiben ist
        // hier im Worker erlaubt – nie im Emu-Thread)
        const int stuck = locator.unstableReads();
        if (!dumpDir.empty() && dumpsLeft > 0 && (stuck == 20 || stuck == 60))
        {
            dumpsLeft--;
            const std::string path = dumpDir + "/auto-kein-stand-" + std::to_string(ramFrame) + ".bin";
            std::ofstream f(path, std::ios::binary);
            f.write(reinterpret_cast<const char*>(ramCopy.data()), std::streamsize(ramCopy.size()));
            Log::write((f ? "Diagnose-Dump gespeichert: " : "Diagnose-Dump fehlgeschlagen: ") + path + " – "
                       + locator.lastProblem());
        }
        workPending.store(false, std::memory_order_release);   // Puffer zurück an den Emu-Thread
    }
}

Session::Live Session::live() const
{
    std::lock_guard<std::mutex> lock(liveMutex);
    return liveNow;
}

void Session::setDiagnosticsDir(const std::string& dir)
{
    std::lock_guard<std::mutex> lock(liveMutex);
    diagDir = dir;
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
