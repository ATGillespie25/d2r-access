#pragma once

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

// What a test's set-up can change, as the mod reads it, and what changed between two readings. Pure.
// Unit-tested (tests/situation_facts_tests.cpp).
namespace D2RAccess::SituationFacts {
struct Thing {
	uint32_t id = 0;
	std::string name; // and for an item its code
	int x = 0, y = 0; // subtiles of the world, or a cell of the bag
	int life = -1;    // of a monster, in percent; -1 for none, or unknown
	std::string code; // of an item, which is what a set-up asks for
};
struct Meter { int now = 0, most = 0; bool operator==(const Meter&) const = default; };
// What could not be read has no value, and is never told as 0.
struct Facts {
	std::optional<int> level;
	std::optional<Thing> player; // its place alone
	std::optional<int> mode;     // the player's, as GroundItemLayout has them: 0 dying, 17 dead
	std::optional<Meter> life, mana;
	std::optional<int> rank, attributes, skills, gold; // rank: the character's level
	std::optional<std::vector<Thing>> enemies, ground, bag;
};
// All of it on one line. Of enemies and items the nearest `Listed`, and how many there are.
inline constexpr size_t Listed = 12;
std::string Text(const Facts& facts);

// Follows the readings after a set-up, and tells each fact the first time it differs from before, and each new or gone
// thing once: life comes back and monsters walk by themselves.
class Watch {
public:
	void Begin(Facts before);
	void End() { left_ = 0; }
	bool Runs() const { return left_ > 0; }
	// One update later. `turns`: how often the game's own thread has had its turn since the beginning.
	std::vector<std::string> Next(const Facts& now, unsigned turns);
	// Policy: how many updates it goes on. More than a server's answer needs, and a second at 60 updates.
	static constexpr unsigned Updates = 60;

private:
	void Tell(std::vector<std::string>& lines, const char* what, bool& told, const std::string& before, const std::string& now);
	void Compare(std::vector<std::string>& lines, const char* what, std::vector<uint32_t>& told, const std::optional<std::vector<Thing>>& before,
		const std::optional<std::vector<Thing>>& now);

	Facts before_;
	unsigned left_ = 0;
	bool level_ = false, place_ = false, mode_ = false, life_ = false, mana_ = false, rank_ = false, attributes_ = false, skills_ = false, gold_ = false;
	std::vector<uint32_t> enemies_, ground_, bag_; // told of already
};
}
