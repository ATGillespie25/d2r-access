#pragma once

#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <utility>

// When a level gained is news, and what became of a skill point the player spent. Pure policy.
// docs/progression.md
namespace D2RAccess::Progress {

// The points of a new level reach the client after the level itself, each stat in a message of its own.
inline constexpr uint64_t PointsMs = 300;

class Levels {
public:
	// True once for each rise, or run of rises, when the points that came with it can be read too. `whole`: the character is
	// here with all its stats, which come one after another as a game is joined. The level it has then is what rises are
	// counted from.
	bool Update(uint64_t session, int level, bool whole, uint64_t now) {
		if (session != session_) { *this = {}; session_ = session; }
		if (!joined_) { joined_ = whole; known_ = level; return false; }
		if (level > known_) dueAt_ = now + PointsMs;
		else if (level < known_) dueAt_ = 0;
		known_ = level;
		if (!dueAt_ || now < dueAt_) return false;
		dueAt_ = 0;
		return true;
	}
private:
	uint64_t session_ = 0, dueAt_ = 0;
	int known_ = 0;
	bool joined_ = false;
};

// Counted from the end of the click. The game sent UseSkillPoint 148 ms after the click it came of (MEASURED 3.4.95041, one point).
inline constexpr uint64_t UnsentMs = 500;
inline constexpr uint64_t AnswerMs = 2000; // and the server's answer, over a network
inline constexpr uint64_t ShownMs = 300;   // the icon shows its new level soon after the point has gone

class Spending {
public:
	enum class Answer { None, Spent, Refused };

	// A click on the skill, with `points` left to spend. The game may do nothing at all with it.
	void Clicked(int skill, int points, uint64_t now) { Begin(skill, points, now); }
	// The click isn't over: the button stays down while the player's key does, and the game asks for the point only as it
	// comes up. Enter held for 1.5 s was "unavailable", and then the skill's new level (2026-12-30).
	void Held(uint64_t now) { if (!sent_) at_ = now; }
	// The game asked for the point: by a click, or by a pad's button that nobody told us of.
	void Sent(int skill, int points, uint64_t now) { Begin(skill, points, now); ++sent_; }
	// `level` is what the icon shows now, 0 when that can't be read.
	Answer Update(int points, int level, uint64_t now) {
		if (!skill_) return Answer::None;
		if (!from_) from_ = level;
		const int spent = points_ - points;
		if (spent > 0 && !spentAt_) spentAt_ = now;
		const bool shown = level > from_.value_or(0) || (spentAt_ && now - spentAt_ >= ShownMs);
		// The game may ask for the point within an update, later than the time the update began with.
		const bool over = now >= at_ + (sent_ ? AnswerMs : UnsentMs);
		if (spent > 0 && shown && (spent >= sent_ || over)) return Answer::Spent;
		return spent <= 0 && over ? Answer::Refused : Answer::None;
	}
	std::optional<int> Skill() const { return skill_; }
	void Clear() { *this = {}; }
private:
	void Begin(int skill, int points, uint64_t now) {
		if (skill_ != skill) { Clear(); skill_ = skill; points_ = points; }
		at_ = now;
	}
	std::optional<int> skill_, from_;
	int points_ = 0, sent_ = 0;
	uint64_t at_ = 0, spentAt_ = 0;
};

// A tree whose first tab or skill nothing reads by then has its choices said without them.
inline constexpr uint64_t UnnamedMs = 1500;

// The choices left, once for each opening of the skill tree: after the tab or skill it opened on,
// unless the branch's name brought them.
class TreeChoices {
public:
	void Closed() { *this = {}; }
	void Named() { named_ = true; }
	void Said() { said_ = true; }
	// What the tree opened on is still to be named, or given up on.
	bool Waits(uint64_t now) const { return openedAt_ && !said_ && !named_ && now < openedAt_ + UnnamedMs; }
	bool Due(bool some, uint64_t now) {
		if (!openedAt_) openedAt_ = now;
		if (said_ || !some || !Follows(now)) return false;
		return said_ = true;
	}
	// Whether what the tree opened on has been said, or nothing will say it: the choices may follow, none left included.
	bool Follows(uint64_t now) const { return openedAt_ && (named_ || now - openedAt_ >= UnnamedMs); }
private:
	bool named_ = false, said_ = false;
	uint64_t openedAt_ = 0;
};

// The number a skill's icon shows is a text of digits alone, unlike the key beside it ("F1").
inline int LevelShown(std::string_view text) {
	constexpr size_t MostDigits = 3;
	if (text.empty() || text.size() > MostDigits) return 0;
	int level = 0;
	for (const char c : text) {
		if (c < '0' || c > '9') return 0;
		level = level * 10 + (c - '0');
	}
	return level;
}

// The first number of the game's own line of points left, "1 Skill Choice Remaining"; -1 for none.
inline int PointsShown(std::string_view text) {
	const auto first = text.find_first_of("0123456789");
	if (first == std::string_view::npos) return -1;
	return LevelShown(text.substr(first, text.find_first_not_of("0123456789", first) - first));
}

// Whether the line of points left is this opening's. A sheet opens with what it showed last, "0 Stat Points Remaining"
// with 5 to spend (2026-12-27), and is filled an update or more later. `unspent`: the character's own count; without
// it the line is believed.
inline bool PointsFilled(std::string_view shown, std::optional<int> unspent) { return !unspent || PointsShown(shown) == *unspent; }
}
