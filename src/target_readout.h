#pragma once

#include "entity_model.h"
#include "collision_world.h"
#include "speech_strings.h"

#include <string>
#include <string_view>

// How a thing and where it is are said, the same for the jumps, the scanner, Home and a walk's end: what sets it apart,
// name, direction, number. Details (docs/speech-design.md#101-jumps-scan-and-read-target). Pure.
namespace D2RAccess::TargetReadout {
// What a thing is called. A way out is called after where it leads, `destination`, the game's name of
// that area, empty when it is not known.
std::string Name(const EntityModel::Entity& entity, std::string_view destination, const Strings::Table& strings);
// `name` behind an enemy's rank, "Unique, Bishibosh". For where the thing is told; an outcome says the name alone.
std::string Ranked(const EntityModel::Entity& entity, const std::string& name, const Strings::Table& strings);
// "Unique, Bishibosh, up, 12. Magic Resistant, Fire Enchanted", then `detail`. `asked`: the player asks after this very
// thing, and hears whether it is a demon or undead too.
std::string Full(const EntityModel::Entity& entity, const std::string& name, CollisionWorld::Position offset, double distance,
	const std::string& detail, bool asked, const Strings::Table& strings);
// "Fallen, up right, 4". The number is bare in yards; units and steps keep their word, so that they
// are not taken for yards. Underfoot there is no direction: "Chest, here".
std::string Say(const std::string& name, CollisionWorld::Position offset, double distance, const Strings::Table& strings);
// Name and direction alone, "Fallen, left": an enemy a key takes by itself is near, and the direction tells it from the last.
std::string Way(const std::string& name, CollisionWorld::Position offset, double distance, const Strings::Table& strings);
}
