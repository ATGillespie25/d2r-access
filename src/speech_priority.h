#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <string_view>
#include <vector>

// How far each kind of news may push past other speech, chosen by the player in
// the settings list (a tester and the user, 2026-10-19). docs/speech-priority.md
namespace D2RAccess::SpeechPriority {

enum class Kind { StatusBegins, StatusEnds, LifeAlerts, BossLife, EnemyNames, GameNotices, QuestAlerts, Places, NearbyItems, Tutorial, Arrivals, Durability, Count };
inline constexpr size_t KindCount = static_cast<size_t>(Kind::Count);

// Waits its turn; cuts in only when the mod judges it urgent; always cuts in; cuts in and is not cut off.
enum class Level { Queued, WhenUrgent, CutsIn, Holds, Count };
inline constexpr int LevelCount = static_cast<int>(Level::Count);

// Almost everything waits its turn (docs/speech-design.md, 2.5). What may cut in: the player's life
// running out, an arrival, which answers a key, and a place asked for by one.
inline constexpr std::array<Level, KindCount> Defaults = [] {
	std::array<Level, KindCount> levels{};
	levels.fill(Level::Queued);
	levels[static_cast<size_t>(Kind::LifeAlerts)] = Level::WhenUrgent;
	levels[static_cast<size_t>(Kind::Places)] = Level::WhenUrgent;
	levels[static_cast<size_t>(Kind::Arrivals)] = Level::CutsIn;
	return levels;
}();

// How long a held phrase keeps later interruptions waiting (a tester, 2026-10-15: a status
// effect's beginning, "with increased priority over other notifications").
inline constexpr uint64_t HoldMs = 1500;

// About a screen reader's default pace, which the tutorial's words are timed by (docs/tutorial.md).
inline constexpr uint64_t MsPerCharacter = 60;
constexpr uint64_t SpokenMs(std::string_view text) { return text.size() * MsPerCharacter; }

struct Delivery { bool interrupt = false; uint64_t holdMs = 0; };

// A pause in speech that news has waited out, and how long a message waits for one at most: in
// a fight speech may never pause (the tutorial's, MEASURED 2026-10-21; docs/tutorial.md).
inline constexpr uint64_t QuietMs = 1500, PatienceMs = 10000;

// Holds a message until other speech has paused `quietMs`, but `patienceMs` at most: then it
// goes in line behind what is said.
struct Pause {
	uint64_t quietMs = QuietMs, patienceMs = PatienceMs, heldSince = 0;
	// True when the message may go now; `waited` gets how long it was held when patience ran out.
	// `speaking`: the reader is still at what it was given, for a message that would cut it off.
	bool Due(uint64_t now, uint64_t lastSpoken, uint64_t* waited = nullptr, bool speaking = false) {
		if (!speaking && now - lastSpoken >= quietMs) { heldSince = 0; return true; }
		if (!heldSince) heldSince = now;
		if (now - heldSince < patienceMs) return false;
		if (waited) *waited = now - heldSince;
		heldSince = 0;
		return true;
	}
};

// What `level` makes of a phrase the mod would cut in with when `urgent`.
constexpr Delivery For(Level level, bool urgent) {
	switch (level) {
	case Level::Queued: return {};
	case Level::WhenUrgent: return {urgent, 0};
	case Level::CutsIn: return {true, 0};
	case Level::Holds: return {true, HoldMs};
	default: return {urgent, 0};
	}
}

// Each kind's name in the log ("[speech] silent, stale, quest: ...") and in SpeechQueue.
inline constexpr std::array<std::string_view, KindCount> Names{"status begins", "status ends", "life", "boss life",
	"enemy name", "game message", "quest", "place", "ground items", "tutorial", "arrival", "durability"};

// Kinds that tell only how things stand now, so waiting news of them always gives way to newer.
constexpr bool NewestOnly(Kind kind) { return kind == Kind::EnemyNames || kind == Kind::Places; }

// What life alerts are about: a newer one replaces a waiting one only if it covers all of its.
enum LifeSubject : uint32_t { OwnLife, OwnMana, MercenaryLife, MercenaryLevel };

Level Get(Kind kind);
void Set(Kind kind, Level level);
// Speaks `text` as its kind's level says. It is news (ScreenReader::Tell): an interruption that comes
// before it has begun leaves it waiting. `about` numbers what it is about (LifeSubject, a boss's id): newer
// news of its kind about all the same replaces it while it waits.
void Say(Kind kind, std::string_view text, bool urgent = false, std::vector<uint32_t> about = {});
// The player's own life falling low: a life alert that cuts in at once whatever is held, the tutorial
// included, unless the player has life alerts wait their turn.
void Danger(std::string_view text, std::vector<uint32_t> about);
// Speaks `text` so that nothing cuts it off while it is said, cutting in unless its kind waits its
// turn: for news said once that the player cannot have again. Only danger cuts it off, and then it is
// said again from the start.
// `first`: cuts in even on a phrase another holds, as the tutorial's words do (the user, 2026-11-02).
void SayWhole(Kind kind, std::string_view text, bool first = false);

}
