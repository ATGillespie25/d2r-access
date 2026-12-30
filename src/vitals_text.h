#pragma once

#include "collision_world.h"
#include "speech_strings.h"
#include "vitals.h"

#include <optional>
#include <span>
#include <string>
#include <string_view>

// The words for life, mana and those who fight beside the player (docs/speech-design.md, 10.4). Pure.
namespace D2RAccess::VitalsText {
// `part` after `text`, a sentence apart; nothing for an empty part.
void Append(std::string& text, std::string_view part);
// A percentage in a format of speech_strings.h that takes one number: "Life 23".
std::string Percent(const char* format, int percent);
// What the player asked for: "Life 23, 47 of 203".
std::string Asked(const char* format, const Vitals::Orb& orb, const Strings::Table& strings);
// A percentage that `fell` through one of `steps`, as it is `now`: nothing once it is above that step again.
// Without steps it is said whatever it is.
std::string Fallen(const char* format, std::span<const int> steps, int fell, int now);

// Someone beside the player: a friend, the mercenary or a summon.
struct Companion {
	std::string name;
	std::optional<CollisionWorld::Position> offset; // from the player, when both are placed
	std::string area; // the name of the area they are in, when it is another one
	int life = -1;    // percent, 0 once dead, -1 unknown
	std::string level; // "Level 12", empty when it isn't said
};
// "Raine, down, 20. Life 40." "Raine, in Lut Gholein. Life 40." Dead, that comes first, without a life.
std::string Say(const Companion& companion, const Strings::Table& strings);
}
