// PokéHub Emu – Teil des melonDS-Forks, GPL-3.0
//
// Begegnungen (Phase 8, Regeln von Nico und Freund: CLAUDE.md 10.1): aus einem Kampf (battle.h) wird ein Eintrag im
// Run (RunEncounter) – nur Wildkämpfe, Trainer/Link/Kampfzone/Pal-Park/Fang-Tutorial zählen nicht.
// Kein Qt, kein melonDS, keine Threads.

#pragma once

#include <cstdint>
#include <optional>
#include <string>

#include "nuzlocke/core/battle.h"
#include "nuzlocke/core/run_state.h"

namespace nuzlocke {

class GameData;

// Art der Begegnung (RunEncounter::kind) aus Kampfart und Kampf-Status; "" = keine Wildbegegnung (Trainer usw.)
std::string encounterKind(const LiveBattle& b);

// Beendeter Kampf → Eintrag für den Run; nullopt = keine Wildbegegnung oder kein Gegner lesbar
std::optional<RunEncounter> encounterFromBattle(const GameData& d, const LiveBattle& b, int64_t nowMs);

// Lesbare Zeile fürs Log: „Wildkampf: Staralili (Lv 3) auf Route 201“ (+ „ – geflohen“, wenn beendet)
std::string describeBattle(const GameData& d, const LiveBattle& b);

} // namespace nuzlocke
