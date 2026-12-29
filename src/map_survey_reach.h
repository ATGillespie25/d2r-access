#pragma once

#include "entity_model.h"
#include "map_survey.h"
#include "collision_world.h"
#include "room_catalogue.h"

#include <D2RLPlugin/api.h>

#include <vector>

// What of the scanner's list can be got to on foot: what is cut off, the unexplored rooms with no way in, the
// ways round through a neighbouring level, and the ways through teleport pads.
namespace D2RAccess::MapSurveyService {
// The filter for what cannot be reached. 2026-10-02, the Arcane Sanctuary: its
// walkways are joined by teleport pads alone, and the scanner listed all twenty
// pads loaded, 34 walks to one ending with no way. Left out: what the loaded floor
// has no steps to and the map of the level shows cut off from where the player
// stands. What cannot be told stays listed -- a place past ground the game has
// not shown yet, or past a door, which can be opened.
void LeaveOutCutOff(const D2RL::PluginContext* context, const CollisionWorld::World& world, std::vector<MapSurvey::Landmark>& landmarks);
// Unexplored rooms the level's map shows no way into, walled off or with no floor
// at all: no route ends in one and it is never explored (a tester's log, 2026-10-27:
// the Outer Cloister's roofed blocks). What cannot be told stays listed. docs/entity-scan.md
// The rooms left out are returned: a neighbouring level may lead into them.
std::vector<EntityModel::Entity> LeaveOutShutRooms(const D2RL::PluginContext* context, const CollisionWorld::World& world,
	std::vector<EntityModel::Entity>& rooms);
// The rooms left out that a neighbouring level leads into, as the crossings to take. Where nothing
// unexplored is left in reach of a level mostly never shown, the nearest of all its rooms that has
// such a way: a river's bank may show none of the far bank's rooms. docs/detours.md
void AddDetours(const D2RL::PluginContext* context, const CollisionWorld::World& world, const std::vector<RoomCatalogue::Entry>& entries,
	std::vector<EntityModel::Entity>& rooms, const std::vector<EntityModel::Entity>& left, bool mostlyUnseen);
// The Arcane Sanctuary's teleport pads, as the automap and the eye tell a sighted
// player (docs/keyboard-play.md#where-a-pad-leads-said): each says whether it
// leads where the player has stood, and an unexplored room past them is as far
// as the way through them, in either mode.
void PadWays(const CollisionWorld::World& world, std::vector<MapSurvey::Landmark>& landmarks);
}
