// PokéHub Emu – Teil des melonDS-Forks, GPL-3.0
//
// Das Modul für eine Emulator-Instanz. Kein Qt, kein melonDS: bekommt nur den Main-RAM als Bytes.
//
// Threads:
//  - onFrame() läuft im Emu-Thread direkt nach RunFrame(). Dann steht die emulierte CPU und der RAM ist
//    in sich konsistent. Hier nur kurze Arbeit – nie UI, Dateien oder Netzwerk (das Spiel würde ruckeln).
//  - requestRamCopy() darf aus jedem Thread kommen (z. B. aus einem Menü in der Oberfläche).

#pragma once

#include <atomic>
#include <cstdint>
#include <future>
#include <mutex>
#include <vector>

namespace nuzlocke {

class Session
{
public:
    // Emu-Thread, nach jedem RunFrame(). ram = Main-RAM, mask = MainRAMMask (Größe − 1, beim DS 0x3FFFFF = 4 MB).
    void onFrame(const uint8_t* ram, uint32_t mask);

    // Kopie des Main-RAM beim nächsten Frame anfordern. Das Ergebnis kommt über die „future“
    // (wie CompletableFuture in Java): Der Emu-Thread füllt sie, der Aufrufer wartet mit wait_for()/get().
    // Eine neue Anforderung ersetzt eine noch offene alte (deren future meldet dann broken_promise).
    std::future<std::vector<uint8_t>> requestRamCopy();

    uint64_t frameCount() const { return frames.load(std::memory_order_relaxed); }

private:
    std::atomic<uint64_t> frames{0};
    std::atomic<bool> copyRequested{false};   // schnell prüfbar in jedem Frame, ohne Mutex
    std::mutex copyMutex;                      // schützt copyPromise
    std::promise<std::vector<uint8_t>> copyPromise;
};

} // namespace nuzlocke
