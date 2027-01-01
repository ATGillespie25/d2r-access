#pragma once

#include "situation_command.h"
#include "situation_facts.h"

#include <D2RLPlugin/api.h>

#include <optional>
#include <string>
#include <utility>

// What a set-up is judged by, read by the mod's own readers. For test mode alone; UI thread only.
// docs/background/set-ups.md#set-ups
namespace D2RAccess::SituationLook {
// Where the player stands, its life, points and gold, the enemies, what lies on the ground and in the bag, and which
// ground around is open.
std::string Now(const D2RL::PluginContext* context);
SituationFacts::Facts Read(const D2RL::PluginContext* context);
// "level=2 life=93 enemies=3 loot=0 dead=0 skill-points=1", for `status`, each with a space before it: enemies and loot
// on screen. What can't be read is "?", never 0.
std::string Words(const D2RL::PluginContext* context);
// Whether the character is played: no menu, no loading screen. The death screen ends it too.
bool Playing();
bool Loading();
// The game's own name of a level, empty for an id it has none of.
std::string LevelName(int level);
// Whether the game's tables have an item of this code.
bool KnownItem(const std::string& code);
// The open ground that can be walked to nearest `distance` subtiles that way; nothing when there is none within 3 of it.
std::optional<std::pair<int, int>> Spot(const D2RL::PluginContext* context, SituationCommand::Way way, int distance);
// Whether nobody else is in the game. False when that can't be read.
bool Alone();
// Before a set-up: from now on, what changes goes to the log, with how many updates and turns of the game it took.
void Begin(const D2RL::PluginContext* context);
// Each update. One in which a level loads does not count.
void Tick(const D2RL::PluginContext* context);
bool Runs();
void End();
}
