// PokéHub Emu – Teil des melonDS-Forks, GPL-3.0

#include "nuzlocke/core/log.h"

#include <chrono>
#include <deque>
#include <mutex>

namespace nuzlocke {

namespace {

constexpr size_t kMaxLines = 2000;

// Ein Mutex schützt die Liste: Emu-Thread und UI-Thread greifen gleichzeitig zu.
std::mutex g_mutex;
std::deque<LogLine> g_lines;
uint64_t g_next = 0;

int64_t nowUnixMs()
{
    using namespace std::chrono;
    return duration_cast<milliseconds>(system_clock::now().time_since_epoch()).count();
}

} // namespace

void Log::write(const std::string& text)
{
    LogLine line{0, nowUnixMs(), text};

    std::lock_guard<std::mutex> lock(g_mutex);   // gibt den Mutex am Blockende automatisch frei
    line.index = g_next++;
    g_lines.push_back(std::move(line));
    if (g_lines.size() > kMaxLines)
        g_lines.pop_front();
}

std::vector<LogLine> Log::since(uint64_t from)
{
    std::lock_guard<std::mutex> lock(g_mutex);
    std::vector<LogLine> out;
    for (const LogLine& line : g_lines)
    {
        if (line.index >= from)
            out.push_back(line);
    }
    return out;
}

} // namespace nuzlocke
