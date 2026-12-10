// PokéHub Emu – Teil des melonDS-Forks, GPL-3.0
// Begegnungen – siehe encounters.h.

#include "nuzlocke/core/encounters.h"

#include "nuzlocke/core/game_data.h"
#include "nuzlocke/core/pk4.h"

namespace nuzlocke {

std::string encounterKind(const LiveBattle& b)
{
    using namespace battle;
    if (b.type & (TRAINER | LINK | FRONTIER | PAL_PARK | CATCH_TUTORIAL))
        return "";
    if (b.type & ROAMER)
        return "roamer";
    if (b.type & DOUBLES)
        return "double";   // zwei Wilde oder mit Begleiter (KI-Partner) – zählt nicht (10.1)
    if (b.status & STATUS_HONEY_TREE)
        return "honey";
    if (b.status & (STATUS_LEGENDARY | STATUS_GIRATINA))
        return "static";   // alle Statics außer Rotom und Kryppuk haben das Bit (CLAUDE.md 8.3)
    if (b.type & SAFARI)
        return "safari";
    return "wild";
}

std::optional<RunEncounter> encounterFromBattle(const GameData& d, const LiveBattle& b, int64_t nowMs)
{
    const std::string kind = encounterKind(b);
    if (kind.empty())
        return std::nullopt;
    RunEncounter e;
    e.ms = nowMs;
    e.map = b.map;
    // Ortsname: aus der Karte (Daten), sonst der, den das Spiel in den Kampf geschrieben hat
    const MapInfo* m = d.map(b.map);
    e.loc = m && m->loc ? m->loc : b.label;
    e.kind = kind;
    e.result = battle::resultName(b.result);
    for (const auto& raw : b.enemies)
        if (auto p = readPokemon(d, raw.data(), raw.size()))
            e.foes.push_back({p->key(), p->species, p->form, p->level, p->shiny});
    if (e.foes.empty())
        return std::nullopt;
    return e;
}

std::string describeBattle(const GameData& d, const LiveBattle& b)
{
    const std::string kind = encounterKind(b);
    std::string text = kind.empty() ? "Trainerkampf" : kind == "double" ? "Doppelkampf (wild)" : kind == "static" ? "Static-Kampf"
                     : kind == "honey" ? "Honigbaum-Kampf" : kind == "roamer" ? "Wanderndes Pokémon" : "Wildkampf";
    std::string foes;
    for (const auto& raw : b.enemies)
        if (auto p = readPokemon(d, raw.data(), raw.size()))
        {
            const std::string name = p->species > 0 && p->species <= d.speciesCount() ? d.species[size_t(p->species)].de : "?";
            foes += (foes.empty() ? "" : ", ") + name + (p->shiny ? " ✦" : "") + " (Lv " + std::to_string(p->level) + ")";
        }
    text += ": " + (foes.empty() ? std::string("?") : foes);
    if (const NamePair* at = d.mapLocation(b.map))
        text += " auf " + at->de;
    if (b.ended)
    {
        static const char* const names[] = {"Ende unbekannt", "gewonnen", "verloren", "unentschieden", "gefangen",
                                             "geflohen", "Gegner geflohen"};
        text += std::string(" – ") + (b.result >= 0 && b.result <= 6 ? names[b.result] : "?");
    }
    return text;
}

} // namespace nuzlocke
