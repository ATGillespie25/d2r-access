#pragma once

#include "situation_facts.h"
#include "test_command.h"

#include <array>
#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <utility>

// What can be made for a test or a debug menu: the one table of set-ups, their text form, the line each sends to the
// loader's console, and whether the game then shows it. Pure; unit-tested (tests/situation_command_tests.cpp).
// docs/background/set-ups.md#set-ups
namespace D2RAccess::SituationCommand {
enum class Kind : uint8_t { Place, Clear, Monster, ItemGround, ItemBag, BagFull, BagEmpty, Life, SkillPoints, Gold, Rank, Dead };

// What a parameter is, so that a menu can offer its values.
enum class Parameter : uint8_t { None, Level, Monster, Item, Count, Direction, Distance, Percent, Points, Amount, Rank };
struct Row {
	Kind kind;
	std::string_view name; // the first word of its text
	std::array<Parameter, 4> parameters;
};
std::span<const Row> Rows();

// The eight ways the arrows walk, clockwise from up.
enum class Way : uint8_t { Up, UpRight, Right, DownRight, Down, DownLeft, Left, UpLeft };

struct Setup {
	Kind kind = Kind::Clear;
	std::string name; // Place: the level's slug or id. Monster: its MonStats id. Items: the game's code.
	int number = 0;   // Monster: groups. Life: percent. SkillPoints: how many more. Gold: what is carried. Rank: the character's level.
	Way way = Way::Up;
	int distance = 0; // subtiles
	bool still = false;
	std::optional<std::pair<int, int>> at; // Place: the subtile to stand on
	TestCommand::Item::Quality quality = TestCommand::Item::Quality::Normal;
	bool identified = true;
	bool operator==(const Setup&) const = default;
};
// "place <level> [x,y]", "clear", "monster <id> [groups] <direction> <n> [still]", "item <code> ground",
// "item <code> [quality [unidentified]] bag", "bag full [code]", "bag empty", "life <percent>", "skill-points <n>", "gold <n>", "character-level <n>", "dead".
std::optional<Setup> Parse(std::string_view text);

// The level's name as a set-up spells it: lower case, what is no letter or digit as one "-".
std::string Slug(std::string_view name);
// The five towns, by their ids in levels.txt.
constexpr bool Town(int level) { return level == 1 || level == 40 || level == 75 || level == 103 || level == 109; }
// Where `distance` subtiles that way from a place is.
std::pair<int, int> Toward(std::pair<int, int> from, Way way, int distance);

// What the lines need that only the game knows.
struct Where {
	int level = 0;            // Place: the level asked for. Clear: the one the player is on.
	std::pair<int, int> spot; // Monster: the open ground chosen. Clear: where the player stands.
	int points = 0;           // Life: the points that make the percent
};
// The points that make `percent` of `most`, at least 1.
int LifePoints(int most, int percent);
// The console line that makes it, empty for what is not made by the console. `back`: Clear's second line, which puts the
// player on its own place again, for after monsters were removed it may not walk (docs/engine-facts.md#the-loaders-cheats).
std::string Line(const Setup& setup, const Where& where, bool back = false);

// How far from its spot a monster may stand: the loader puts it within 4 subtiles (docs/engine-facts.md), and it may
// have walked a step since.
inline constexpr int SpotSlack = 6;
struct Verdict {
	bool shows = false;
	std::vector<uint32_t> ids; // of what is new
	std::pair<int, int> at;    // where the first of them is
	int before = 0, now = 0;   // what was counted or read: enemies, items, life, points
};
// Whether what was asked shows in `now` as it did not in `before`. `back` as for Line.
Verdict Judge(const Setup& setup, const Where& where, const SituationFacts::Facts& before, const SituationFacts::Facts& now, bool back = false);
}
