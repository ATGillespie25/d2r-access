// The set-ups as text, the lines they send to the loader's console, and what counts as made (situation_command.h).
#include "situation_command.h"
#include "test_support.h"

#include <string>

using namespace D2RAccess;
using namespace D2RAccess::SituationCommand;
using SituationFacts::Facts;
using SituationFacts::Thing;

namespace {
Setup Of(const std::string& text) {
	const auto setup = Parse(text);
	Check(setup.has_value(), text);
	return *setup;
}
Facts At(int level, int x, int y) {
	Facts facts;
	facts.level = level;
	facts.player = Thing{.x = x, .y = y};
	facts.mode = 1;
	facts.enemies.emplace();
	facts.ground.emplace();
	facts.bag.emplace();
	return facts;
}
}

int main() {
	for (const char* text : {"place blood-moor", "place 2", "place 2 5235,6143", "clear", "monster fallen1 up 10", "monster brute1 2 down-left 12 still",
			"item r01 ground", "item cst rare bag", "item hp1 bag", "bag full", "bag full hp1", "bag empty", "life 30", "skill-points 1", "gold 256", "gold 500",
			"character-level 12", "item rin rare unidentified bag", "dead"})
		Check(Parse(text).has_value(), std::string("a set-up: ") + text);
	for (const char* text : {"", " ", "clear now", "place", "place Blood Moor", "place 2 5,x", "monster fallen1", "monster fallen1 north 3", "monster fallen1 up 0",
			"monster fallen1 up 41", "monster fallen1 0 up 3", "monster a,b up 3", "item r01", "item r01 rare ground", "item toolong ground", "item r01 fine bag",
			"bag", "bag empty hp1", "life 0", "life 101", "skill-points 0", "dead now", "gold", "gold 255", "gold 10001", "character-level 1", "character-level 100", "item rin rare unknown bag", "item rin unidentified bag", "item rin rare unidentified ground",
			"revealmap", "freeze 1", "console help", "life  30"})
		Check(!Parse(text).has_value(), std::string("no set-up: ") + text);
	const auto monster = Of("monster brute1 2 down-left 12 still");
	Check(monster.name == "brute1" && monster.number == 2 && monster.way == Way::DownLeft && monster.distance == 12 && monster.still, "a monster with all of it");
	Check(Of("monster fallen1 up 10").number == 1 && !Of("monster fallen1 up 10").still, "one group, moving, when nothing else is said");
	Check(Of("item cst rare bag").quality == TestCommand::Item::Quality::Rare && Of("bag full").name == "gcv", "the quality and the filler");
	Check(Of("item cst rare bag").identified && !Of("item cst rare unidentified bag").identified, "identified, unless it is said");
	for (const auto& row : Rows()) Check(!row.name.empty(), "each row has its word");
	Check(Rows().size() == 12, "one row for each kind");

	Check(Slug("Blood Moor") == "blood-moor" && Slug("Tal Rasha's Tomb") == "tal-rashas-tomb" && Slug("") == "", "a level's name as a set-up spells it");
	Check(Town(1) && Town(109) && !Town(2), "the towns");
	Check(Toward({100, 100}, Way::Up, 10) == std::pair{100, 90} && Toward({100, 100}, Way::Right, 10) == std::pair{110, 100}
		&& Toward({100, 100}, Way::DownLeft, 10) == std::pair{93, 107}, "the ways are the arrows'");
	Check(LifePoints(93, 48) * 100 / 93 == 48 && LifePoints(93, 23) * 100 / 93 == 23 && LifePoints(93, 9) * 100 / 93 == 9 && LifePoints(10, 1) == 1,
		"the points that the mod calls that percent");

	const Where where{.level = 2, .spot = {110, 90}, .points = 45};
	const std::pair<const char*, const char*> lines[] = {{"place 2", "goto 2"}, {"place 2 5,6", "goto 2,5,6"}, {"clear", "cheat skillTestCleanup"},
		{"monster brute1 up 10", "cheat mspawn brute1,1 @ 110,90"}, {"monster brute1 2 up 10 still", "cheat mspawn brute1,2,Idle @ 110,90"},
		{"item gcv ground", "cheat spawn gcv,num=1"}, {"item gcv bag", ""}, {"bag full", ""}, {"bag empty", ""}, {"life 48", "cheat sethealth 45"},
		{"skill-points 2", "cheat skillpoints 2"}, {"gold 500", "cheat stat gold,500"}, {"character-level 9", "cheat level 9"}, {"dead", "cheat killme"}};
	for (const auto& [text, line] : lines) {
		const auto sent = Line(Of(text), where);
		Check(sent == line, std::string(text) + " sends " + sent);
		Check(sent.empty() || TestCommand::MayConsole(sent), sent + " is on the closed lists");
	}
	const auto back = Line(Of("clear"), where, true);
	Check(back == "goto 2,110,90" && TestCommand::MayConsole(back), "after clearing the player is put where it stood");

	const auto judge = [&](const char* text, const Facts& before, const Facts& now, bool back = false) { return Judge(Of(text), where, before, now, back); };
	const auto before = At(2, 100, 100);
	Check(judge("place 2", At(1, 5, 5), before).shows && !judge("place 2", before, At(1, 5, 5)).shows && !judge("place 2", before, {}).shows, "a place is the level");
	Check(!judge("place 2 5,5", before, before).shows && judge("place 2 100,101", before, before).shows, "and the subtile, when one is named");

	auto now = before;
	Check(judge("clear", before, now).shows, "nothing about is cleared");
	now.enemies->push_back({.id = 4, .x = 105, .y = 100});
	Check(!judge("clear", before, now).shows && judge("clear", before, now).now == 1, "an enemy on screen is not");
	now.enemies->at(0) = {.id = 4, .x = 200, .y = 100};
	Check(judge("clear", before, now).shows, "one far off is left alone");
	now.ground->push_back({.id = 5, .x = 101, .y = 100});
	Check(!judge("clear", before, now).shows, "nor is an item on the ground");
	Check(judge("clear", before, At(2, 110, 90), true).shows && !judge("clear", before, At(1, 110, 90), true).shows, "back on its place");

	now = before;
	now.enemies->push_back({.id = 7, .x = 111, .y = 92});
	auto made = judge("monster brute1 up 10", before, now);
	Check(made.shows && made.ids == std::vector<uint32_t>{7} && made.at == std::pair{111, 92} && made.before == 0 && made.now == 1, "a new enemy at the spot");
	Check(!judge("monster brute1 2 up 10", before, now).shows, "as many groups as asked, at least");
	Check(!judge("monster brute1 up 10", now, now).shows, "one that was there is not it");
	now.enemies->at(0).x = 130;
	Check(!judge("monster brute1 up 10", before, now).shows, "nor one far from the spot");

	now = before;
	now.ground->push_back({.id = 8, .x = 102, .y = 100, .code = "gcv"});
	Check(judge("item gcv ground", before, now).shows && !judge("item hp1 ground", before, now).shows, "a new item of that code on the ground");
	Check(!judge("item gcv bag", before, now).shows, "which is not in the bag");
	now.bag->push_back({.id = 9, .code = "gcv"});
	Check(judge("item gcv bag", before, now).shows, "until it is");

	Check(!judge("bag empty", now, now).shows && judge("bag empty", now, before).shows && judge("bag empty", now, before).before == 1 && !judge("bag empty", now, {}).shows,
		"an empty bag is one that was read and has nothing");

	auto low = before;
	low.life = SituationFacts::Meter{45, 93};
	auto full = before;
	full.life = SituationFacts::Meter{93, 93};
	Check(judge("life 48", full, low).shows && !judge("life 48", full, full).shows && !judge("life 48", full, before).shows, "life as asked, and unread is not");
	auto healed = low, much = low; // some came back before the look
	healed.life = SituationFacts::Meter{49, 93};
	much.life = SituationFacts::Meter{60, 93};
	Check(judge("life 48", full, healed).shows && !judge("life 48", full, much).shows && !judge("life 48", healed, healed).shows,
		"a little over what was asked, only of life that fell");
	auto points = before, more = before;
	points.skills = 0;
	more.skills = 1;
	Check(judge("skill-points 1", points, more).shows && !judge("skill-points 1", points, points).shows && !judge("skill-points 2", points, more).shows, "as many more");
	auto poor = before, rich = before;
	poor.gold = 0, poor.rank = 5;
	rich.gold = 500, rich.rank = 9;
	Check(judge("gold 500", poor, rich).shows && judge("gold 500", rich, rich).shows && !judge("gold 500", rich, poor).shows && !judge("gold 500", poor, before).shows, "so much gold, and unread is not none");
	Check(judge("character-level 9", poor, rich).shows && !judge("character-level 9", poor, poor).shows, "the character's level");
	auto dead = before;
	dead.mode = 17;
	Check(judge("dead", before, dead).shows && !judge("dead", before, before).shows, "dead");
	Passed();
	return 0;
}
