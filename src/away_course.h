#pragma once

#include "back_away.h"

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
	static constexpr uint64_t CorneredMs = 400;   // GUESS, to be settled by ear: nowhere to go for this long is said; the character stops at once
	static constexpr double CorneredAgain = 5;    // GUESS: and said again only once the player has got this far from there
	static constexpr double Turned = 0.55;        // radians off the word last said that make it news: past the half way to the next word, 0.39, by some
	static constexpr uint64_t SayAgainMs = 1000;  // GUESS, to be settled by ear: directions are said no closer together than this
	enum class Say { Nothing, Direction, Cornered };
	struct Step {
		const Way* way = nullptr; // null: stand still
		Say say = Say::Nothing;
	};
	void Start() { *this = {}; }
	Step Look(const Ground& ground, const std::vector<Foe>& foes, const std::vector<Foe>& beyond, uint64_t now,
		const Settings& settings = {});
	const Way* Last() const { return way_ ? &*way_ : nullptr; }
private:
	std::optional<Way> way_;
	Position said_{};            // the way of the eight last said; zero for none
	uint64_t saidMs_ = 0;
	bool turned_ = false;        // the look before found it turned too
	bool looked_ = false, saidCornered_ = false;
	uint64_t corneredMs_ = 0;    // since when there is nowhere to go; 0 while there is
	Position corneredAt_{};
};
}
