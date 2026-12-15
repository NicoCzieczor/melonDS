// PokéHub Emu – Teil des melonDS-Forks, GPL-3.0
//
// ORAS Phase 4: Forschung am 3DS-RAM (Dumps aus dem Azahar-Fork, ram3ds.h). Ergebnisse: CLAUDE.md 8.6.
//   nuzlocke_check <oras.json> scan6 <dump>                 → alle PK6 (verschlüsselt, offen oder offen + sortiert),
//       Folgen (Team-/Box-Abstand), Zeiger auf die Fundstellen, Objekte mit Kampfwerten (+8 → 28 Byte, Startwert EC)
//   nuzlocke_check <oras.json> scan6 <dump> hex 0xADR [LÄNGE]  → Speicher ansehen
//   nuzlocke_check <oras.json> scan6 <dump> blocks [<main>]     → Spielstand-Blöcke im RAM (Verzeichnis „BEEF“, Zeiger-
//       tabelle, CRC der Daten ab Objekt +4/+8, Vergleich mit einer Datei „main“)
//   nuzlocke_check <oras.json> scan6 <dump> diff16 <dump2> A B  → u16 hier A, im zweiten Dump B (z. B. KP)
//   nuzlocke_check <oras.json> scan6 <dump> pt <dump2> H        → laufende Spielzeit (Stunden H) in beiden Dumps
//   nuzlocke_check <oras.json> scan6 <dump> live                → so sieht das ORAS-Modul den Dump (Team, Kampf)

#include <algorithm>
#include <cstdio>
#include <cstring>
#include <iostream>
#include <map>
#include <string>
#include <vector>

#include "nuzlocke/core/game_data.h"
#include "nuzlocke/core/game_oras.h"
#include "nuzlocke/core/locator.h"
#include "nuzlocke/core/pk4.h"
#include "nuzlocke/core/ram3ds.h"
#include "nuzlocke/core/save_block.h"

using namespace nuzlocke;

namespace {

uint32_t rd16(const uint8_t* b) { return uint32_t(b[0]) | uint32_t(b[1]) << 8; }
uint32_t rd32(const uint8_t* b) { return rd16(b) | rd16(b + 2) << 16; }

struct Found
{
    uint32_t addr = 0;
    const char* how = "";      // enc, offen, sortiert
    bool party = false;        // Kampfwerte dahinter glaubhaft
    Pokemon mon;
};

std::string hexs(uint32_t v)
{
    char b[16];
    std::snprintf(b, sizeof b, "%08X", v);
    return b;
}

void hexDump(const ram3ds::Dump& dump, uint32_t addr, uint32_t len)
{
    for (uint32_t a = addr; a < addr + len; a += 16)
    {
        const uint8_t* p = dump.at(a, 16);
        if (!p)
        {
            std::cout << hexs(a) << "  (nicht im Dump)\n";
            continue;
        }
        char line[128];
        int n = std::snprintf(line, sizeof line, "%08X ", a);
        for (int i = 0; i < 16; i++)
            n += std::snprintf(line + n, sizeof line - n, "%s%02X", i % 4 ? "" : " ", p[i]);
        std::cout << line << "\n";
    }
}

} // namespace

int scanRam6(const GameData& data, const char* file, int argc, char** argv)
{
    ram3ds::Dump dump;
    std::string error;
    if (!ram3ds::read(file, dump, &error))
    {
        std::cerr << error << "\n";
        return 1;
    }
    const std::string mode = argc >= 1 ? argv[0] : "";
    if (mode == "hex" && argc >= 2)
    {
        hexDump(dump, uint32_t(std::stoul(argv[1], nullptr, 16)),
                argc >= 3 ? uint32_t(std::stoul(argv[2], nullptr, 0)) : 0x100);
        return 0;
    }

    if (mode == "diff16" && argc >= 4)
    {
        // Stellen, an denen in diesem Dump der u16-Wert a steht und im zweiten Dump b (z. B. KP vorher/nachher)
        ram3ds::Dump other;
        if (!ram3ds::read(argv[1], other, &error))
        {
            std::cerr << error << "\n";
            return 1;
        }
        const uint32_t a = uint32_t(std::stoul(argv[2], nullptr, 0)), b = uint32_t(std::stoul(argv[3], nullptr, 0));
        int hits = 0;
        for (const ram3ds::Region& r : dump.regions)
            for (size_t o = 0; o + 2 <= r.data.size(); o += 2)
            {
                if (rd16(r.data.data() + o) != a)
                    continue;
                const uint8_t* q = other.at(r.base + uint32_t(o), 2);
                if (!q || rd16(q) != b)
                    continue;
                if (++hits > 300)
                    continue;
                std::cout << hexs(r.base + uint32_t(o)) << " " << ram3ds::stateName(r.state) << "\n";
            }
        std::cout << hits << " Treffer\n";
        return 0;
    }

    if (mode == "live")
    {
        // So sieht das ORAS-Modul den Dump: Spielstand, GameData, Live-Team, Kampf (BattleSetup, BattleMons)
        const std::vector<uint8_t> heap = ram3ds::heapImage(dump);
        const uint8_t* r = heap.data();
        const size_t n = heap.size();
        const GameModule& M = orasModule();
        auto nameOf = [&](int s) { return s > 0 && s <= data.speciesCount() ? data.species[size_t(s)].de : std::string("?"); };
        const auto save = oras::findSave(r, n);
        const auto gd = save ? oras::findGameData(r, n, *save) : std::nullopt;
        std::cout << "SaveData " << (save ? hexs(oras::RAM_BASE + uint32_t(save->saveData)) : "-") << ", GameData "
                  << (gd ? hexs(oras::RAM_BASE + uint32_t(*gd)) : "-");
        if (gd)
        {
            const auto t = oras::gameDataPlayTime(r, n, *gd);
            char b[64];
            std::snprintf(b, sizeof b, ", Spielzeit %d:%02d:%02d, Zone %d", t ? t->hours : -1, t ? t->minutes : 0,
                          t ? t->seconds : 0, oras::gameDataZone(r, n, *gd));
            std::cout << b;
        }
        std::cout << "\n";
        for (const PartyCopy& p : M.findParties(r, n))
        {
            std::cout << "Team " << hexs(oras::RAM_BASE + uint32_t(p.offset)) << " (" << p.count << "):";
            for (int i = 0; i < p.count; i++)
            {
                // dec ist schon entschlüsselt und sortiert – readPokemon will die Form wie im Spielstand
                uint8_t enc[PK6_PARTY_SIZE];
                encryptPk6(p.mons[size_t(i)].dec.data(), PK6_PARTY_SIZE, enc);
                const auto m = p.mons[size_t(i)].valid ? readPokemon(data, enc, PK6_PARTY_SIZE) : std::nullopt;
                std::cout << (m ? " " + nameOf(m->species) + " Lv" + std::to_string(m->level) + " "
                                      + std::to_string(m->hp) + "/" + std::to_string(m->stats[0])
                                : std::string(" (ungültig)"));
            }
            std::cout << "\n";
        }
        if (save)
            if (auto bs = oras::findBattleSetup(r, n, *save))
            {
                std::cout << "BattleSetup " << hexs(oras::RAM_BASE + uint32_t(bs->offset)) << "\n";
                for (const BattleMonStats& b : oras::findBattleMons(r, n))
                {
                    char line[96];
                    std::snprintf(line, sizeof line, "  BattleMon %llx-%u-%u: Lv%d KP %d/%d",
                                  (unsigned long long)(b.key >> 32), unsigned((b.key >> 16) & 0xFFFF),
                                  unsigned(b.key & 0xFFFF), b.level, b.hp, b.maxHp);
                    std::cout << line << "\n";
                }
            }
        return 0;
    }

    if (mode == "pt" && argc >= 3)
    {
        // Laufende Spielzeit {u16 Stunden, u8 Minuten, u8 Sekunden}: Stunden = H in beiden Dumps, im zweiten
        // 10 s bis 30 min weiter
        ram3ds::Dump other;
        if (!ram3ds::read(argv[1], other, &error))
        {
            std::cerr << error << "\n";
            return 1;
        }
        const uint32_t h = uint32_t(std::stoul(argv[2], nullptr, 0));
        auto secs = [&](const uint8_t* q) -> long {
            if (rd16(q) != h || q[2] >= 60 || q[3] >= 60)
                return -1;
            return long(h) * 3600 + q[2] * 60 + q[3];
        };
        for (const ram3ds::Region& r : dump.regions)
            for (size_t o = 0; o + 4 <= r.data.size(); o += 2)
            {
                const long a = secs(r.data.data() + o);
                if (a < 0)
                    continue;
                const uint8_t* q = other.at(r.base + uint32_t(o), 4);
                const long b = q ? secs(q) : -1;
                if (b < a + 10 || b > a + 1800)
                    continue;
                char line[120];
                std::snprintf(line, sizeof line, "%08X %s  %ld:%02ld:%02ld → %ld:%02ld:%02ld", uint32_t(r.base + o),
                              ram3ds::stateName(r.state), a / 3600, a / 60 % 60, a % 60, b / 3600, b / 60 % 60, b % 60);
                std::cout << line << "\n";
            }
        return 0;
    }

    if (mode == "blocks")
    {
        // Spielstand-Blöcke im RAM: Verzeichnis („BEEF“ + 58 × {u32 Länge, u16 Nr., u16 CRC} wie am Ende der Datei
        // „main“) und davor eine Tabelle mit 58 Zeigern auf die Block-Objekte. Je Block: CRC der Daten ab Objekt +4
        // und +8 gegen die CRC im Verzeichnis; mit einer „main“ als 2. Argument auch Byte-Vergleich mit der Datei.
        std::vector<uint8_t> mainFile;
        if (argc >= 2)
        {
            FILE* fp = std::fopen(argv[1], "rb");
            if (fp)
            {
                mainFile.resize(0x76000);
                mainFile.resize(std::fread(mainFile.data(), 1, mainFile.size(), fp));
                std::fclose(fp);
            }
        }
        for (const ram3ds::Region& r : dump.regions)
        {
            if (!(r.perms & 1) || r.state == 4 || r.state == 10)
                continue;
            for (size_t o = 0; o + 4 + 58 * 8 <= r.data.size(); o += 4)
            {
                const uint8_t* p = r.data.data() + o;
                if (rd32(p) != 0x42454546)
                    continue;
                bool ids = true;
                for (int i = 0; i < 58 && ids; i++)
                    ids = rd16(p + 4 + i * 8 + 4) == uint32_t(i);
                if (!ids)
                    continue;
                const uint32_t beef = r.base + uint32_t(o);
                std::cout << "Verzeichnis „BEEF“ bei " << hexs(beef) << "\n";
                const uint8_t* table = dump.at(beef - 0x130, 58 * 4);
                size_t filePos = 0;
                for (int i = 0; i < 58; i++)
                {
                    const uint32_t len = rd32(p + 4 + i * 8);
                    const uint32_t crc = rd16(p + 4 + i * 8 + 6);
                    const uint32_t obj = table ? rd32(table + i * 4) : 0;
                    char line[200];
                    int n = std::snprintf(line, sizeof line, "  %2d Datei %05zX Länge %5X  Objekt %08X", i, filePos,
                                          len, obj);
                    for (uint32_t off : {4u, 8u})
                    {
                        const uint8_t* d = dump.at(obj + off, len);
                        if (!d)
                            continue;
                        const bool crcOk = crc16Gen4(d, len) == crc;
                        int same = -1;
                        if (filePos + len <= mainFile.size())
                        {
                            same = 0;
                            for (uint32_t k = 0; k < len; k++)
                                same += d[k] == mainFile[filePos + k];
                        }
                        n += std::snprintf(line + n, sizeof line - n, "  +%u: CRC %s", off, crcOk ? "ok  " : "–   ");
                        if (same >= 0)
                            n += std::snprintf(line + n, sizeof line - n, "%5.1f %% wie Datei", 100.0 * same / len);
                    }
                    std::cout << line << "\n";
                    filePos = (filePos + len + 0x1FF) / 0x200 * 0x200;
                }
            }
        }
        return 0;
    }

    auto name = [&](int s) { return s > 0 && s <= data.speciesCount() ? data.species[size_t(s)].de : std::string("?"); };

    // --- 1. alle PK6 ---
    std::vector<Found> found;
    for (const ram3ds::Region& r : dump.regions)
    {
        if (!(r.perms & 1) || r.state == 4 || r.state == 10 /* Code, AliasCode */)
            continue;
        const uint8_t* base = r.data.data();
        for (size_t o = 0; o + PK6_BOX_SIZE <= r.data.size(); o += 4)
        {
            const uint8_t* p = base + o;
            if (rd32(p) == 0 && rd32(p + 4) == 0 && rd32(p + 8) == 0)
                continue;
            uint8_t dec[PK6_PARTY_SIZE];
            Pk4Status st;
            const bool roomParty = o + PK6_PARTY_SIZE <= r.data.size();
            std::optional<Pokemon> m = readPokemon(data, p, PK6_BOX_SIZE, &st);
            const char* how = nullptr;
            if (m)
            {
                uint8_t enc[PK6_PARTY_SIZE];
                decodePk6(p, PK6_BOX_SIZE, dec);
                encryptPk6(dec, PK6_BOX_SIZE, enc);
                how = std::memcmp(enc + 6, p + 6, PK6_BOX_SIZE - 6) == 0 ? "enc" : "offen";
            }
            else
            {
                // offen und sortiert (Blöcke in Reihenfolge A B C D): Prüfsumme direkt über die Rohdaten
                uint32_t sum = 0;
                for (size_t j = 8; j < PK6_BOX_SIZE; j += 2)
                    sum = (sum + rd16(p + j)) & 0xFFFF;
                const int sp = int(rd16(p + 8));
                if (sum != rd16(p + 6) || sp == 0 || sp > data.speciesCount() || sum == 0)
                    continue;
                // als „offen“ lesbar machen: Blöcke so umsortieren, wie readPokemon sie erwartet, und verschlüsseln
                uint8_t enc[PK6_PARTY_SIZE];
                std::memcpy(dec, p, roomParty ? PK6_PARTY_SIZE : PK6_BOX_SIZE);
                encryptPk6(dec, roomParty ? PK6_PARTY_SIZE : PK6_BOX_SIZE, enc);
                m = readPokemon(data, enc, PK6_BOX_SIZE, &st);
                if (!m)
                    continue;
                how = "sortiert";
            }
            Found f;
            f.addr = r.base + uint32_t(o);
            f.how = how;
            f.mon = *m;
            if (roomParty)
            {
                std::optional<Pokemon> pm;
                if (std::string(how) == "sortiert")
                {
                    uint8_t enc[PK6_PARTY_SIZE];
                    encryptPk6(p, PK6_PARTY_SIZE, enc);
                    pm = readPokemon(data, enc, PK6_PARTY_SIZE, &st, true);
                }
                else
                    pm = readPokemon(data, p, PK6_PARTY_SIZE, &st, true);
                if (pm)
                {
                    f.party = true;
                    f.mon = *pm;
                }
            }
            found.push_back(f);
        }
    }

    // Zufallstreffer (Prüfsumme passt zufällig, 1 : 65 536) aussortieren: echtes Pokémon hat ein Fangdatum
    found.erase(std::remove_if(found.begin(), found.end(),
                               [](const Found& f) {
                                   const Pk4Date& d = f.mon.metDate;
                                   return d.year < 2000 || d.month < 1 || d.month > 12 || d.day < 1 || d.day > 31;
                               }),
                found.end());

    // --- 2. Zeiger auf die Fundstellen (bis 0x20 davor: Kopf einer Struktur) ---
    std::map<uint32_t, std::vector<uint32_t>> slots;   // Ziel → Stellen, an denen ein Zeiger darauf steht
    {
        std::map<uint32_t, bool> targets;
        for (const Found& f : found)
            for (uint32_t back = 0; back <= 0x20; back += 4)
                targets[f.addr - back] = true;
        for (const ram3ds::Region& r : dump.regions)
        {
            if (!(r.perms & 1) || r.state == 4 || r.state == 10)
                continue;
            for (size_t o = 0; o + 4 <= r.data.size(); o += 4)
            {
                const uint32_t v = rd32(r.data.data() + o);
                if (targets.count(v))
                    slots[v].push_back(r.base + uint32_t(o));
            }
        }
    }

    // --- 3. Folgen (Abstand 232 = Box, 260 = Team) ---
    std::cout << found.size() << " PK6 gefunden\n";
    size_t i = 0;
    while (i < found.size())
    {
        size_t j = i + 1;
        uint32_t stride = 0;
        if (j < found.size())
        {
            const uint32_t d = found[j].addr - found[i].addr;
            if (d == PK6_BOX_SIZE || d == PK6_PARTY_SIZE)
                stride = d;
        }
        if (stride)
            while (j < found.size() && found[j].addr - found[j - 1].addr == stride)
                j++;
        const int n = int(j - i);
        char line[240];
        std::snprintf(line, sizeof line, "\n%08X  %d × %s", found[i].addr, n,
                      stride == PK6_PARTY_SIZE ? "Team-Abstand 260" : stride == PK6_BOX_SIZE ? "Box-Abstand 232" : "einzeln");
        std::cout << line << "\n";
        for (uint32_t back = 0; back <= 0x20; back += 4)
            if (auto it = slots.find(found[i].addr - back); it != slots.end() && back)
                for (uint32_t s : it->second)
                {
                    std::snprintf(line, sizeof line, "  Zeiger %08X → Anfang − 0x%X", s, back);
                    std::cout << line << "\n";
                }
        for (size_t k = i; k < j && k < i + 8; k++)
        {
            const Found& f = found[k];
            const Pokemon& m = f.mon;
            std::snprintf(line, sizeof line, "  %08X %-8s %-12s (%-10s) Lv%3d %s KP %d/%d  Ort %d  %s", f.addr, f.how,
                          m.nickname.c_str(), name(m.species).c_str(), m.level, f.party ? "Team" : "Box ", m.hp,
                          m.stats[0], m.metLocation, m.key().c_str());
            std::cout << line << "\n";
            // Objekte, die auf genau diese Daten zeigen: dahinter (+4) evtl. ein Zeiger auf die Kampfwerte (28 Byte,
            // verschlüsselt mit der EC wie der Team-Zusatz)
            if (auto it = slots.find(f.addr); it != slots.end())
                for (uint32_t s : it->second)
                {
                    const uint8_t* obj = dump.at(s - 4, 0x20);
                    if (!obj)
                        continue;
                    int n2 = std::snprintf(line, sizeof line, "      Objekt %08X: %08X %08X %08X %08X %08X", s - 4,
                                           rd32(obj), rd32(obj + 4), rd32(obj + 8), rd32(obj + 12), rd32(obj + 16));
                    if (const uint8_t* calc = dump.at(rd32(obj + 8), 28))
                    {
                        uint8_t c[PK6_PARTY_SIZE] = {};
                        uint8_t raw[PK6_PARTY_SIZE] = {};
                        std::memcpy(raw, dump.at(f.addr, PK6_BOX_SIZE), PK6_BOX_SIZE);
                        std::memcpy(raw + PK6_BOX_SIZE, calc, 28);
                        std::optional<Pokemon> pm = readPokemon(data, raw, PK6_PARTY_SIZE, nullptr, true);
                        if (pm)
                            n2 += std::snprintf(line + n2, sizeof line - n2, "  → Kampfwerte: Lv%d KP %d/%d Status %u",
                                                pm->level, pm->hp, pm->stats[0], pm->status);
                    }
                    (void)n2;
                    std::cout << line << "\n";
                }
        }
        if (j - i > 8)
            std::cout << "  …\n";
        i = j;
    }
    return 0;
}
