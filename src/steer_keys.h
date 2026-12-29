#pragma once

#include "direction_frame.h"

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>

// Who has the character among the keys that move it while held, and when a held walk has got there.
// Pure, unit-tested without the game (tests/steer_keys_tests.cpp); steer_service.h uses it.
namespace D2RAccess::SteerKeys {
enum class Key : uint8_t { None, Arrows, Toward, Away };

// The key pressed last has the character; when it comes up, the one pressed before it that is still
// held has it again.
class Held {
public:
	struct Keys { bool arrows = false, toward = false, away = false; };
	// `down`: those held now. `pressed`: those that went down since the last update, though they may be
	// up again; a second arrow added to the first counts as pressed. Of several pressed at once the
	// arrows come first, being the plainest order, then S.
	void Update(Keys down, Keys pressed) {
		const auto take = [&](Key key, bool held, bool fresh) {
			if (!fresh && held) return;
			Drop(key);
			if (fresh) keys_[count_++] = key;
		};
		take(Key::Toward, down.toward, pressed.toward);
		take(Key::Away, down.away, pressed.away);
		take(Key::Arrows, down.arrows, pressed.arrows);
	}
	Key Current() const { return count_ ? keys_[count_ - 1] : Key::None; }
	// Those held do nothing more until they are pressed again.
	void Drop() { count_ = 0; }
	void Drop(Key key) {
		const auto end = std::remove(keys_.begin(), keys_.begin() + static_cast<std::ptrdiff_t>(count_), key);
		count_ = static_cast<size_t>(end - keys_.begin());
	}
private:
	std::array<Key, 3> keys_{};
	size_t count_ = 0;
};

// The arrows that count as held. They are read directly, so one pressed in a menu or a chat is seen there: it moves the
// cursor, and must not walk when play is back until it is pressed again. One held since before goes on.
class ArrowGate {
public:
	using Arrows = DirectionFrame::Arrows;
	Arrows Pass(Arrows down, bool plays) {
		Arrows passed;
		for (const auto arrow : {&Arrows::up, &Arrows::right, &Arrows::down, &Arrows::left}) {
			if (!(down.*arrow)) spent_.*arrow = false;
			else if (!plays && !(before_.*arrow)) spent_.*arrow = true;
			passed.*arrow = plays && down.*arrow && !(spent_.*arrow);
		}
		before_ = down;
		return passed;
	}
private:
	Arrows before_, spent_;
};

// Walking up to something that may move: there once within `reach`, and off again only when it is
// Slack farther, so that a step of its own doesn't set the character going.
class Arrival {
public:
	static constexpr double Slack = 2; // GUESS, in subtiles
	enum class Step : uint8_t { Walk, Arrived, Stay }; // Arrived the first time only
	Step Look(double distance, double reach) {
		if (distance > reach + (there_ ? Slack : 0)) { there_ = false; return Step::Walk; }
		there_ = true;
		if (said_) return Step::Stay;
		said_ = true;
		return Step::Arrived;
	}
private:
	bool there_ = false, said_ = false;
};
}
