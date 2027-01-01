#pragma once

#include "entity_model.h"
#include "speech_strings.h"

#include <optional>
#include <span>
#include <string>

// What a pack is called: "Bishibosh, Fallen: 7", and what follows the direction and distance. Pure.
// docs/speech-design.md#101-jumps-scan-and-read-target
namespace D2RAccess::PackWords {
struct Words {
	std::string rank;  // before the name: a champion's
	std::string name;  // before the direction
	std::string after; // its own sentence after the distance: the boss, when another is aimed at
};
// `living`: the members alive, the nearest first. `boss`: the pack's, null with none. `aimedAtBoss`: whose place is told.
// Nothing when one alone is left, which is said as any monster.
std::optional<Words> Of(std::span<const EntityModel::Entity* const> living, const EntityModel::Entity* boss, bool aimedAtBoss,
	const Strings::Table& strings);
}
