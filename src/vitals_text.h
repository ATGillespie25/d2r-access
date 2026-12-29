#pragma once

#include "collision_world.h"
#include "speech_strings.h"
#include "vitals.h"

#include <optional>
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
// What fell, life first: "Life 23. Mana 18". `mercenary` is the game's word for one; without it a death
// is said as no life left. `level` is what is said of a level just gained.
std::string Fallen(const Vitals::Alert& alert, const Vitals::MercenaryMeter::Alert& mercenary, const std::string& mercenaryName,
	std::string_view level, const Strings::Table& strings);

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
