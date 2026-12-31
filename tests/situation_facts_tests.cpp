// What a set-up changed (situation_facts.h): told once, with how long it took, and never made up.
#include "situation_facts.h"
#include "test_support.h"

#include <string>
#include <vector>

using namespace D2RAccess::SituationFacts;

int main() {
	Check(Text({}) == "level=? at=? mode=? life=? mana=? character-level=? stat-points=? skill-points=? gold=? enemies=? ground=? bag=?", "what can't be read is never 0");
	Facts camp;
	camp.level = 1;
	camp.player = Thing{.x = 100, .y = 200};
	camp.life = {45, 50};
	camp.gold = 0;
	camp.enemies.emplace();
	camp.bag = std::vector<Thing>{{7, "hp1", 0, 1}};
	Check(Text(camp) == "level=1 at=100,200 mode=? life=45/50 mana=? character-level=? stat-points=? skill-points=? gold=0 enemies=0 ground=? bag=1 [id=7 hp1 at 0,1]", "all on one line");
	auto crowd = camp;
	for (uint32_t id = 1; id <= Listed + 3; ++id) crowd.enemies->push_back({id, "Fallen", 200 - static_cast<int>(id), 200, 100});
	const auto text = Text(crowd);
	Check(text.find("enemies=15 [id=15 Fallen 100% at 185,200; id=14") != std::string::npos && text.find("id=4 ") != std::string::npos && text.find("id=3 ") == std::string::npos,
		"the nearest first, and only so many");

	Watch watch;
	Check(!watch.Runs() && watch.Next(camp, 0).empty(), "nothing is watched before a beginning");
	watch.Begin(camp);
	Check(watch.Next(camp, 0).empty(), "nothing changed");
	auto now = camp;
	now.life = {20, 50};
	now.enemies->push_back({9, "Fallen", 110, 200, 100});
	Check(watch.Next(now, 1) == std::vector<std::string>{"after 2 updates and 1 turns of the game: life 45/50 -> 20/50",
		"after 2 updates and 1 turns of the game: enemy new id=9 Fallen 100% at 110,200"}, "each change with the time it took");
	now.life = {21, 50};
	now.enemies->front().x = 111;
	Check(watch.Next(now, 2).empty(), "life that comes back and a monster that walks are no news");
	Check(watch.Next({}, 2).empty(), "nor is a world that can't be read for a moment");
	now.enemies->clear();
	now.bag->clear();
	Check(watch.Next(now, 3) == std::vector<std::string>{"after 5 updates and 3 turns of the game: bag gone id=7 hp1 at 0,1"}, "what was there before and goes is told");
	unsigned more = 0;
	while (watch.Runs()) { (void)watch.Next(now, 3); ++more; }
	Check(more == Watch::Updates - 5, "it ends after so many updates");
	watch.Begin(camp);
	watch.End();
	Check(!watch.Runs() && watch.Next(now, 0).empty(), "or when it is told to");
	Passed();
	return 0;
}
