#pragma once

#include <cstdint>
#include <string>
#include <utility>

// How long a menu waits for what a click or a turn of the wheel changes. What ends each wait is something that shows;
// the limits are for a click that changes nothing, which nothing tells of. Pure; tests/menu_answer_tests.cpp.
// docs/menus.md#how-soon-a-menu-answers
namespace D2RAccess::MenuAnswer {

// The limit of a wait. Both have to pass: updates alone are as long as the player's screen makes them, a tenth of a
// second at 144 a second where 7 a second take two, and time alone can pass between two of them.
class Patience {
public:
	constexpr Patience(int updates, uint64_t ms) : updates_(updates), ms_(ms) {}
	constexpr void Begin(uint64_t now) { seen_ = 0; since_ = now; }
	// Once in each update of the wait.
	constexpr bool Over(uint64_t now) { return ++seen_ >= updates_ && now - since_ >= ms_; }
private:
	int updates_, seen_ = 0;
	uint64_t ms_, since_ = 0;
};

// After a click the menu is read again in every update, for as long as an answer is likely: the game shows most in the
// update the button comes up in, a host's server one or two later (docs/answer-times.md). What comes later still, as a
// guest's can, is found by the look that every open menu has at its own pace.
class Lookout {
public:
	// Policy. A look takes 0.4 to 3 ms, 6.5 at most (MEASURED 2026-12-31), too much for every update of an open menu.
	static constexpr int Updates = 15;
	static constexpr uint64_t LookMs = 250;
	// `panel`: how the name of the window begins that the click is to open. Until it is there the menu isn't looked at, or
	// the cursor would land on whatever stands in between.
	void Begin(uint64_t now, std::string panel = {}) {
		on_ = true;
		panel_ = std::move(panel);
		patience_.Begin(now);
	}
	void End() { on_ = false; panel_.clear(); }
	bool On() const { return on_; }
	const std::string& Panel() const { return panel_; }
	// Once in each update, before the menu is looked at. `clicking`: the game has yet to have the click. `open`: the window
	// waited for is there.
	void Tick(bool clicking, bool open, uint64_t now) {
		if (!on_) return;
		if (clicking) return patience_.Begin(now);
		if (!panel_.empty() && open) {
			panel_.clear();
			return patience_.Begin(now);
		}
		if (patience_.Over(now)) End();
	}
	// The window waited for is not there yet.
	bool Blind() const { return on_ && !panel_.empty(); }
private:
	bool on_ = false;
	std::string panel_;
	Patience patience_{Updates, LookMs};
};

// A list the wheel turned, until its rows are drawn elsewhere, or it has ended and they never will be.
class ListTurn {
public:
	enum class Answer { Waits, Moved, Ended };
	static constexpr int Updates = 6;    // GUESS: more than any list was seen to take
	static constexpr uint64_t EndMs = 120; // GUESS, the same
	// `rows`: how they stand, in any words that change with it.
	void Begin(std::string rows, uint64_t now) {
		before_ = last_ = std::move(rows);
		patience_.Begin(now);
	}
	// Once in each update after the game was given the wheel. Rows that glide are taken once they stand.
	Answer Look(const std::string& rows, uint64_t now) {
		const bool stands = std::exchange(last_, rows) == rows;
		const bool over = patience_.Over(now);
		if (rows != before_ && (stands || over)) return Answer::Moved;
		return over ? Answer::Ended : Answer::Waits;
	}
private:
	std::string before_, last_;
	Patience patience_{Updates, EndMs};
};
}
