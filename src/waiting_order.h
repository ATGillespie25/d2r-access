#pragma once

#include "play_command.h"
#include "skill_press.h"

#include <cstdint>
#include <utility>

namespace D2RAccess {
// The one order of the player's that can't be carried out yet. It waits for one of two things:
// - Behind::Cast: for the skill key tapped before it. The tap's cast ends what is under way, and an order begun before it goes
//   out ends the tap, so the order waits until the tap has cast, and both are done. While the tap walks up to its enemy that is
//   so only for an order meant as the next in a row, as it is for a second skill key. docs/skill-hotkeys.md#an-order-after-a-tap
// - Behind::Way: a use of a way out, for the last change of area to settle (warp_guard.h). docs/keyboard-actions.md
// It waits as long as a second skill key does: until the tap has cast or was refused, or can't cast as things stand. Should the
// character not be free for SkillPress::FreeMs, or the walk up take WalkMs, the last thing asked for goes first.
// A newer order takes its place, and so does a skill key or one that walks. Pure, unit-tested (tests/waiting_order_tests.cpp).
class WaitingOrder {
public:
	using Command = Play::Command;
	enum class Behind : uint8_t { Nothing, Cast, Way };
	struct Order {
		Behind behind = Behind::Nothing;
		Command command = Command::None; // of one behind a cast; the way out is WayOut's to know
		explicit operator bool() const { return behind != Behind::Nothing; }
	};

	// The orders that may wait for a cast. Those that get away from something wait for nothing.
	static constexpr bool Waits(Command command) { return Play::IsOrder(command) && command != Command::Retreat && command != Command::Stop; }

	struct Now {
		uint64_t ms = 0;
		bool uncast = false; // a skill key was tapped and has not cast yet
		bool walks = false;  // and is on its way to its enemy
		bool stuck = false;  // or has nothing to cast with or at (SkillPress::Presses::Stuck)
		uint64_t tapped = 0; // when a skill key was last pressed
		bool later = false;  // a skill key or one that walks was pressed since the last look
	};
	struct Answer {
		Command command = Command::None; // to be carried out now
		Order replaced;                  // one that waited, and is not to be any more
		bool drops = false;              // the tap has had its time, and is not to cast any more
	};
	// Every update in play, with the command taken in it.
	Answer Look(Command pressed, const Now& now) {
		const uint64_t last = std::exchange(last_, now.ms);
		if (Play::IsOrder(pressed)) {
			const uint64_t before = order_.behind == Behind::Cast ? pressed_ : now.tapped;
			const Order replaced = Drop();
			const bool rethought = now.walks && last >= before + SkillPress::PairMs; // as SkillPress has it
			if (Waits(pressed) && now.uncast && !rethought) {
				order_ = {Behind::Cast, pressed};
				pressed_ = since_ = now.ms;
				return {.replaced = replaced};
			}
			// The stop key ends the tap itself, and counts it among what it stopped.
			return {pressed, replaced, now.uncast && pressed != Command::Stop};
		}
		if (now.later) return {pressed, Drop()};
		if (pressed != Command::None || order_.behind != Behind::Cast) return {pressed};
		if (now.walks) since_ = now.ms;
		const bool late = now.walks ? now.ms - pressed_ >= SkillPress::WalkMs : now.stuck || now.ms - since_ >= SkillPress::FreeMs;
		if (now.uncast && !late) return {};
		return {.command = Drop().command, .drops = now.uncast};
	}

	// A walk or a press came to a way out too soon. False when an order behind a cast waits, which is the newer: a walk goes on
	// under a tap that has not cast. Else `replaced` is the way out that waited before.
	bool WaitForWay(uint64_t session, int level, Order& replaced) {
		if (order_.behind == Behind::Cast) return false;
		replaced = Drop();
		order_ = {Behind::Way};
		away_ = false;
		session_ = session;
		level_ = level;
		return true;
	}
	enum class Step : uint8_t {
		Wait,
		Go,       // the change of area has settled: to be carried out now
		Gone,     // the way out is no longer there
		Left,     // the player is in another area
		TookOver, // the player opened a menu meanwhile
		NoGame,   // another game, or none
	};
	struct Way {
		uint64_t session = 0;
		int level = 0;       // 0 while it is not known, between two areas
		bool inPlay = false;
		bool busy = false;   // the guard holds
		bool lost = false;   // the way out is known to be gone
	};
	// Every update, out of play too. Anything but Wait is the end of one behind a way out.
	Step LookAtWay(const Way& look) {
		if (order_.behind != Behind::Way) return Step::Wait;
		const Step step = Next(look);
		if (step != Step::Wait) (void)Drop();
		return step;
	}

	Behind What() const { return order_.behind; }
	Order Drop() { return std::exchange(order_, {}); }
	// Another level, or play is over: an order behind a cast ends. One behind a way out judges that by itself, since the menu
	// may be the loading of an area.
	Order Leave() { return order_.behind == Behind::Cast ? Drop() : Order{}; }

private:
	Step Next(const Way& look) {
		if (look.session != session_) return Step::NoGame;
		if (!look.level) return Step::Wait;
		if (!level_) level_ = look.level;
		if (look.level != level_) return Step::Left;
		// A change of area takes the player out of play before it shows: only back in play is it known to have been a menu.
		if (!look.inPlay) { away_ = true; return Step::Wait; }
		if (away_) return Step::TookOver;
		if (look.lost) return Step::Gone;
		return look.busy ? Step::Wait : Step::Go;
	}
	Order order_;
	uint64_t last_ = 0;                // the look before this one
	uint64_t pressed_ = 0, since_ = 0; // behind a cast; `since_`: the tap walks no more
	bool away_ = false;                // and behind a way out
	uint64_t session_ = 0;
	int level_ = 0;
};
}
