#pragma once

#include "entity_model.h"
#include "speech_strings.h"

#include <optional>
#include <string>

// What the describe key says of a thing: its name, then its details, never where it is (docs/speech-design.md, 10.9).
// Pure, unit-tested (tests/describe_words_tests.cpp).
namespace D2RAccess::DescribeWords {
// Policy: below this percent of its life an ordinary enemy is nearly dead. The speech design names the bands and no limit.
inline constexpr int NearlyDeadBelow = 20;

// What was read of a thing. Anything not read stays empty and is left out.
struct Thing {
	EntityModel::Kind kind = EntityModel::Kind::Object;
	std::string name;        // an enemy's with its rank before it
	std::optional<int> life; // percent; an enemy's or a player's
	bool boss = false;       // a boss's life is said as a percentage, an ordinary enemy's as a band
	std::string nature, traits; // an enemy's: demon or undead; minion, enchantments, immunities
	std::string area;        // a player's, when it is another than ours
	bool unexplored = false; // a way out never taken
	std::string leads;       // where a way out leads
	std::string detail;      // what the scanner adds to it, as where a teleport pad leads
	std::string seals;       // how many seals are left, of a seal
	bool quest = false;      // a townsperson with the "!" overhead
};

// "Fallen. Over half. Fire Enchanted"; "Chest. Nothing more" when there is nothing to add.
std::string Say(const Thing& thing, const Strings::Table& strings);
// "Fire Bolt. creates a magical flaming missile"; "Fire Bolt. Nothing more" without a text.
std::string Skill(const std::string& name, const std::optional<std::string>& text, const Strings::Table& strings);
}
