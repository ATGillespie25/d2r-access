#pragma once
#include "entity_radar.h"
#include "quest_bosses.h"
#include <cstdint>
#include <vector>

// The kill quests' bosses: which are loaded, seen or killed this game, and where the level's maps place them.
// The rules are in quest_bosses.h; docs/quest-bosses.md
namespace D2RAccess::NativeEntities {
// A kill quest's boss among the loaded monsters: where it stands alive, or kept as
// defeated for the rest of the game once seen dying or dead.
void NoteQuestBoss(uintptr_t unit, uintptr_t room, uint64_t session, std::vector<QuestBosses::Live>& live);
// The kill quests' bosses this level's maps place, their rooms built or not (docs/quest-bosses.md).
void AddQuestBosses(uintptr_t room, uintptr_t level, const std::vector<QuestBosses::Live>& live, uint64_t session,
	std::vector<EntityRadar::Entity>& entities);
}
