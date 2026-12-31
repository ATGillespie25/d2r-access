// What is said unasked, and when: the rules of news_board.h, and stretches of the owner's play of 2026-12-30 told again by them.
#include "news_board.h"
#include "phrase.h"
#include "test_support.h"

#include <algorithm>
#include <string>
#include <utility>
#include <vector>

using namespace D2RAccess;
using namespace D2RAccess::News;

namespace {
using Lines = std::vector<std::string>;
const auto& English = Strings::For(Strings::Language::enUS);
constexpr bool Calmly = true, Fighting = false;
Fact Say(Kind kind, std::string text, uint32_t about = 0, int rank = 0) {
	return {.kind = kind, .words = [text = std::move(text)] { return text; }, .about = about, .rank = rank};
}

struct Bench {
	Board board;
	uint64_t now = 100000;
	std::vector<Board::Event> events;

	void Note(Fact fact) { board.Note(std::move(fact), now); }
	// All that one silence after another brings.
	Lines Finish(bool calm = Calmly) {
		Lines said;
		while (const auto line = board.Next(now, calm, English)) said.push_back(line->text);
		for (const auto& event : board.TakeEvents()) events.push_back(event);
		return said;
	}
	long long Dropped(Reason reason, Kind kind) const {
		return std::ranges::count_if(events, [&](const Board::Event& event) { return event.reason == reason && event.kind == kind; });
	}
};

// ---- the rules ----

void Truth() {
	Bench bench;
	int life = 40;
	bench.Note({.kind = Kind::Life, .words = [&] { return life <= 50 ? "Life " + std::to_string(life) : std::string{}; }, .about = OwnLife});
	life = 31;
	Check(bench.Finish() == Lines{"Life 31"}, "worded from what is true when it is said");
	Check(bench.Finish().empty(), "and said once, cut off or not");
	bench.Note({.kind = Kind::Life, .words = [&] { return life <= 50 ? "Life " + std::to_string(life) : std::string{}; }, .about = OwnLife});
	life = 70;
	Check(bench.Finish().empty() && bench.Dropped(Reason::Untrue, Kind::Life) == 1, "life that has recovered is not low, and that is logged");
}

void Order() {
	Bench bench;
	bench.Note(Say(Kind::Level, "Level 3"));
	bench.Note(Say(Kind::Drop, "unique, Ring, right"));
	bench.Note(Say(Kind::Notice, "Bob: over here"));
	bench.Note(Say(Kind::Outcome, "Arrived, Akara"));
	bench.Note(Say(Kind::Effect, "Poisoned"));
	Check(bench.Finish() == Lines{"Poisoned", "Arrived, Akara", "Bob: over here", "unique, Ring, right", "Level 3"},
		"am I all right, did it work, my friends, is there something here, what is new");
}

// Nothing waits for a time: what ends a fact is a newer one, its own words, the area or the game.
void Late() {
	Bench bench;
	bool shut = false;
	bench.Note(Say(Kind::Kill, "Killed Fallen", 1));
	bench.Note(Say(Kind::Outcome, "Used, Chest", 2));
	bench.Note(Say(Kind::Notice, "Bob: over here"));
	bench.Note({.kind = Kind::SecretDoor, .words = [&] { return shut ? std::string("A door") : std::string{}; }});
	bench.now += 600'000;
	bench.Note(Say(Kind::Kill, "Killed Shaman", 2));
	bench.Note(Say(Kind::Outcome, "Arrived, Akara", 3));
	Check(bench.Finish() == Lines{"Killed 2", "Arrived, Akara", "Bob: over here"}, "kills add up until there is a gap, of outcomes the newest is said, a message in any case");
	Check(bench.Dropped(Reason::Replaced, Kind::Outcome) == 1 && bench.Dropped(Reason::Untrue, Kind::SecretDoor) == 1, "and what is dropped is logged");

	bench.Note(Say(Kind::Kill, "Killed Fallen", 1));
	bench.Note(Say(Kind::Outcome, "Refused, Chest", 2));
	bench.Note(Say(Kind::Notice, "Bob: over here"));
	bench.board.EnterArea();
	Check(bench.Finish() == Lines{"Bob: over here"} && bench.Dropped(Reason::AreaLeft, Kind::Outcome) == 1 && bench.Dropped(Reason::AreaLeft, Kind::Kill) == 1,
		"deaths and outcomes of an area that was left are not said, however soon");
	bench.Note(Say(Kind::Kill, "Killed Fallen", 1));
	(void)bench.board.Told(Kind::Kill);
	Check(bench.Finish().empty(), "nor deaths a key's answer has told");
}

void Calm() {
	Bench bench;
	bench.Note(Say(Kind::Level, "Level 3"));
	bench.Note(Say(Kind::Outcome, "Dead"));
	Check(bench.Finish(Fighting) == Lines{"Dead"} && bench.board.Waits(Kind::Level), "what is only new waits for the fight to be over");
	bench.now += 600'000;
	Check(bench.Finish(Fighting).empty() && bench.board.Waits(Question::New), "it is kept meanwhile");
	Check(bench.Finish() == Lines{"Level 3"}, "however long that takes");
}

void Together() {
	Bench bench;
	for (uint32_t id : {1u, 2u, 3u}) bench.Note(Say(Kind::Kill, "Killed Fallen", id));
	bench.Note(Say(Kind::EliteKill, "Killed Rakanishu", 4));
	Check(bench.Finish() == Lines{"Killed 3", "Killed Rakanishu"}, "several deaths are a number, but for one with a name of its own");
	bench.Note(Say(Kind::Kill, "Killed Fallen", 5));
	Check(bench.Finish() == Lines{"Killed Fallen"}, "one is named");
	bench.Note(Say(Kind::PickedUp, "Picked up, Ring", 1));
	bench.Note(Say(Kind::PickedUp, "Picked up, Amulet", 2));
	Check(bench.Finish() == Lines{"Picked up 2"}, "and so are things picked up");

	bench.Note(Say(Kind::Life, "Life 44", OwnLife, 1));
	bench.Note(Say(Kind::Life, "Mana 16", OwnMana));
	bench.Note(Say(Kind::Life, "Life 40", OwnLife, 1));
	Check(bench.Finish() == Lines{"Life 40. Mana 16"} && bench.Dropped(Reason::Replaced, Kind::Life) == 1, "life and mana are one line, the newest of each");

	bench.Note(Say(Kind::Drop, "Ring, left", 1, 2));
	bench.Note(Say(Kind::Drop, "unique, Ring, right", 2, 5));
	bench.Note(Say(Kind::Drop, "", 3, 9));
	bench.Note(Say(Kind::Drop, "Amulet, up", 4, 1));
	Check(bench.Finish() == Lines{"unique, Ring, right. 2 more"}, "of drops the best, and how many more still lie there");

	bench.Note(Say(Kind::Notice, "Bob: hi"));
	bench.Note(Say(Kind::Notice, "Bob: hi"));
	Check(bench.Finish() == Lines{"Bob: hi", "Bob: hi"}, "other people's words are all said, as they are");
	bench.Note(Say(Kind::Gold, "3 gold"));
	bench.Note(Say(Kind::Gold, "7 gold"));
	Check(bench.Finish() == Lines{"7 gold"}, "gold is one sum");
}

void ToldByAKey() {
	Bench bench;
	bench.Note(Say(Kind::Life, "Life 40", OwnLife));
	bench.Note(Say(Kind::Life, "Mana 16", OwnMana));
	bench.Note(Say(Kind::Drop, "Ring, left", 7));
	Check(bench.board.Told(Kind::Life, OwnLife) && !bench.board.Told(Kind::Drop, 8), "a key's answer takes what it told");
	Check(bench.Finish() == Lines{"Mana 16", "Ring, left"} && bench.Dropped(Reason::Told, Kind::Life) == 1, "and nothing else");
}

void Areas() {
	Bench bench;
	bench.Note(Say(Kind::Drop, "Ring, left", 1));
	bench.Note(Say(Kind::Level, "Level 3"));
	bench.board.EnterArea();
	bench.Note(Say(Kind::Townsfolk, "Warriv, down left, 7", 1));
	bench.Note(Say(Kind::Life, "Life 40", OwnLife));
	bench.Note(Say(Kind::Area, "The Rogue Encampment"));
	Check(bench.Finish() == Lines{"The Rogue Encampment", "Life 40", "Level 3", "Warriv, down left, 7"} && bench.Dropped(Reason::AreaLeft, Kind::Drop) == 1,
		"the area leads, and what lay in the old one is gone");
	bench.board.EnterArea();
	bench.Note(Say(Kind::Notice, "Bob: hi"));
	Check(bench.Finish() == Lines{"Bob: hi"}, "an area whose name can't be read holds nothing back");
	bench.Note(Say(Kind::Area, "Blood Moor"));
	bench.Note(Say(Kind::Area, "Cold Plains"));
	Check(bench.Finish() == Lines{"Cold Plains"}, "of two gone through before a gap only the last is named");
	bench.Note(Say(Kind::Level, "Level 4"));
	bench.board.LeaveGame();
	Check(bench.Finish().empty() && bench.Dropped(Reason::GameLeft, Kind::Level) == 1, "and a game that is left has no news");
}

// Every phrase an outcome can be told by stands without the name of its thing, in every language.
// 22:58:39, 2026-12-30: "Used, Mana Recharge Shrine" was cut off by the game's own line, one update later.
void AShrine() {
	Bench bench;
	bench.Note(Say(Kind::Outcome, "Used, Mana Recharge Shrine", 55));
	Check(bench.Finish() == Lines{"Used, Mana Recharge Shrine"}, "the use is told");
	bench.Note(Say(Kind::Outcome, "Your spiritual force recovers quickly."));
	Check(bench.Finish() == Lines{"Your spiritual force recovers quickly."}, "and what it gave, behind it");
	bench.Note(Say(Kind::Outcome, "Used, Health Shrine", 37));
	bench.Note(Say(Kind::Outcome, "You feel healthy."));
	Check(bench.Finish() == Lines{"You feel healthy."} && bench.Dropped(Reason::Replaced, Kind::Outcome) == 1, "where both wait, what it gave is all");
}

// 23:03:23, 2026-12-30: "Fallen, left" was noted as the player died, and came 6 s later, behind the death screen's words.
void AfterDeath() {
	Bench bench;
	bench.Note(Say(Kind::NextEnemy, "Fallen, left"));
	bench.Note(Say(Kind::Outcome, "Refused, Chest"));
	bench.Note(Say(Kind::Notice, "Bob: run"));
	bench.Note(Say(Kind::Quest, "Den of Evil, updated"));
	bench.board.LieDead();
	Check(bench.Finish(Fighting) == Lines{"Bob: run"} && bench.Dropped(Reason::Died, Kind::NextEnemy) == 1 && bench.Dropped(Reason::Died, Kind::Outcome) == 1,
		"to the dead nobody is the next enemy, and what others write is still read");
	bench.Note(Say(Kind::NoEnemies, "No enemies"));
	bench.board.LieDead();
	Check(bench.Finish() == Lines{"Den of Evil, updated"}, "nor is a fact of the fight that comes after the death; what was done stays done");
}

void Bare() {
	for (size_t language = 0; language < Strings::LanguageCount; ++language) {
		const auto& strings = Strings::For(static_cast<Strings::Language>(language));
		for (const char* format : {strings.targetDead, strings.targetGone, strings.targetOutOfReach, strings.outcomeUsed, strings.outcomePickedUp,
			strings.outcomeRefused, strings.outcomeWaiting, strings.walkArrived, strings.walkBlocked}) {
			const auto bare = Phrase::Bare(format);
			Check(!bare.empty() && bare.find('%') == std::string::npos && !bare.ends_with(' ') && !bare.ends_with(',') && !bare.ends_with(':')
				&& !bare.ends_with("：") && !bare.ends_with("、") && !bare.ends_with("，"), format);
		}
	}
}
}

int main() {
	Truth(); Order(); Late(); Calm(); Together(); ToldByAKey(); Areas(); AShrine(); AfterDeath(); Bare();
	{
		Bench bench;
		bench.Note(Say(Kind::Level, "Level 3"));
		Check(!bench.board.WaitsForGap(), "news that waits for calm does not count as owed");
		bench.Note(Say(Kind::Outcome, "Arrived, Akara"));
		Check(bench.board.WaitsForGap(), "news that only waits for a silence does");
		(void)bench.board.Next(bench.now, false, English);
		Check(!bench.board.WaitsForGap(), "and no longer once said, fight or not");
	}
	Passed();
	return 0;
}
