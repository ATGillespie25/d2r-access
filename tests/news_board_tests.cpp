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

void Late() {
	Bench bench;
	bench.Note(Say(Kind::Kill, "Killed Fallen", 1));
	bench.Note(Say(Kind::Outcome, "Used, Chest", 2));
	bench.Note(Say(Kind::Notice, "Bob: over here"));
	bench.Note(Say(Kind::Gold, "12 gold"));
	bench.now += PromptMs;
	Check(bench.board.Waits(Kind::Kill), "three seconds are not too late");
	++bench.now;
	Check(bench.Finish() == Lines{"Bob: over here", "12 gold"}, "after them a death and an outcome are not said, what lasts is");
	Check(bench.Dropped(Reason::Stale, Kind::Kill) == 1 && bench.Dropped(Reason::Stale, Kind::Outcome) == 1, "and each is logged once");
	bench.Note(Say(Kind::Notice, "Bob: over here"));
	bench.now += MessageMs + 1;
	Check(bench.Finish().empty(), "a minute is too late for a message");
}

void Calm() {
	Bench bench;
	bench.Note(Say(Kind::Level, "Level 3"));
	bench.Note(Say(Kind::Outcome, "Dead"));
	Check(bench.Finish(Fighting) == Lines{"Dead"} && bench.board.Waits(Kind::Level), "what is only new waits for the fight to be over");
	bench.now += MessageMs * 5;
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
	bench.board.EnterArea(bench.now);
	bench.Note(Say(Kind::Townsfolk, "Warriv, down left, 7", 1));
	bench.Note(Say(Kind::Life, "Life 40", OwnLife));
	Check(bench.Finish() == Lines{"Life 40"} && bench.Dropped(Reason::AreaLeft, Kind::Drop) == 1, "until the area is named nothing but life is said of it");
	bench.Note(Say(Kind::Area, "Entering The Rogue Encampment"));
	Check(bench.Finish() == Lines{"Entering The Rogue Encampment", "Level 3", "Warriv, down left, 7"}, "then the rest, without what lay in the old one");
	bench.board.EnterArea(bench.now + 100);
	bench.Note(Say(Kind::Outcome, "Arrived, Akara"));
	Check(bench.Finish() == Lines{"Arrived, Akara"}, "a name said just before the change of area counts as its name");
	bench.now += Board::NamingMs;
	bench.board.EnterArea(bench.now);
	bench.Note(Say(Kind::Notice, "Bob: hi"));
	bench.now += Board::NamingMs - 1;
	Check(bench.Finish().empty(), "an area that is not named is waited for");
	++bench.now;
	Check(bench.Finish() == Lines{"Bob: hi"}, "for five seconds");
	bench.Note(Say(Kind::Level, "Level 4"));
	bench.board.LeaveGame();
	Check(bench.Finish().empty() && bench.Dropped(Reason::GameLeft, Kind::Level) == 1, "and a game that is left has no news");
}

// Every phrase an outcome can be told by stands without the name of its thing, in every language.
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
	Truth(); Order(); Late(); Calm(); Together(); ToldByAKey(); Areas(); Bare();
	Passed();
	return 0;
}
