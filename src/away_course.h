#pragma once

#include "back_away.h"

#include <cstddef>
#include <cstdint>
#include <optional>
#include <vector>

// What S keeps from one look to the next: which enemies count, the way taken and what is to be said of it.
// Pure, like the search it is over (back_away.h). docs/back-away.md
namespace D2RAccess::BackAway {
// Which enemies count, from look to look: those within Near that can reach or see the player, else all
// on screen that can.
class Watch {
public:
	static constexpr double Near = 20;       // the owner's choice (docs/target-design.md)
	static constexpr double StillNear = 24;  // GUESS: one that counted goes on counting to here, so none flickers in and out
	static constexpr uint64_t RememberMs = 3000; // GUESS: out of sight they are still behind the player this long
	// `seen`: those on screen that can reach or see the player. `alive`: every enemy that was read,
	// wherever it is; one remembered that is not among them is dead or gone.
	void Look(Position player, const std::vector<Foe>& seen, const std::vector<uint32_t>& alive, uint64_t now);
	const std::vector<Foe>& Foes() const { return foes_; }
	const std::vector<Foe>& Beyond() const { return beyond_; }
	void Clear() { *this = {}; }
private:
	struct Known { Foe foe; uint64_t seenMs = 0; bool near = false; };
	std::vector<Known> known_;
	std::vector<Foe> foes_, beyond_;
};

// One hold of the key, look after look: the way taken, when it has none, and what is to be said of it.
class Course {
public:
	static constexpr double CorneredAgain = 5;    // GUESS: what was said of being shut in is said again only this far from there
	static constexpr double Turned = 0.55;        // radians off the word last said that make it news: past the half way to the next word, 0.39, by some
	static constexpr uint64_t SayAgainMs = 1000;  // GUESS, to be settled by ear: directions are said no closer together than this
	// Cut: the enemy to cut through. Shut: "Blocked".
	enum class Say { Nothing, Direction, Cut, Shut };
	struct Step {
		const Way* way = nullptr; // null: stand still
		Say say = Say::Nothing;
		uint32_t through = 0;     // Cut
		bool around = false;      // Cut
		bool instead = false;     // `through` took the place of a living one of the same name: nothing to say, but Tab means it now
	};
	void Start() { *this = {}; }
	// `moving`: the character is on its way as this look finds it.
	Step Look(const Ground& ground, const std::vector<Foe>& foes, const std::vector<Foe>& beyond, uint64_t now, bool moving,
		const Settings& settings = {});
	// The answer of the last look; null before the first.
	const Found* Last() const { return last_ ? &*last_ : nullptr; }
private:
	std::optional<Found> last_;
	Position said_{};            // the way of the eight last said, or run through a gap; zero for none
	uint64_t saidMs_ = 0;
	bool turned_ = false;        // the look before found it turned too
	int shutLooks_ = 0;          // looks in a row that found no way
	// What has been said since the player was last CorneredAgain from where it was.
	bool saidShut_ = false;
	uint32_t saidThrough_ = 0; // the one named, or who has taken its place since
	size_t saidName_ = 0;
	Position corneredAt_{};
};
}
