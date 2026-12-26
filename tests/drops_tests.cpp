#include "drops.h"
#include "entity_radar.h"
#include "test_support.h"

#include <D2RLPlugin/item.h>

using namespace D2RAccess;
using Drops::Level;
using GroundItems::Item;
using GroundItems::Snapshot;
using GroundItems::Sound;

namespace {
using Q = D2RL::Items::Quality;
const auto& English = Strings::For(Strings::Language::enUS);

Item Make(uint32_t id, Sound sound, Q quality, GroundItems::Point at, std::string name = "Ring") {
	Item item;
	item.id = id; item.sound = sound; item.quality = static_cast<uint32_t>(quality); item.position = at; item.baseName = item.name = std::move(name);
	return item;
}
const Item Rare = Make(1, Sound::Rare, Q::Rare, {6, 0}), Unique = Make(2, Sound::Legendary, Q::Unique, {6, 0}), Magic = Make(3, Sound::Magic, Q::Magic, {6, 0});

// A watch past its arrival, with `there` already lying about.
Drops::Watch Settled(std::vector<Item> there = {}) {
	Drops::Watch watch;
	(void)watch.Update({1, {}, std::move(there)}, Level::RareUp, 0, 0);
	(void)watch.Update({1, {}, {}}, Level::RareUp, Drops::ArrivalMs, 0);
	return watch;
}
constexpr uint64_t Start = Drops::ArrivalMs;

void Landing() {
	auto watch = Settled({Rare});
	Check(watch.Update({1, {}, {Rare}}, Level::RareUp, Start + 5000, 0).empty(), "what lay there on arrival is no drop");
	Check(watch.Update({1, {}, {Rare, Unique}}, Level::RareUp, Start + 5050, 0).empty(), "a drop waits for the rest of its pile");
	const auto drops = watch.Update({1, {}, {Rare, Unique}}, Level::RareUp, Start + 5050 + Drops::SettleMs, 0);
	Check(drops.size() == 1 && drops[0].id == Unique.id, "then it is said, without what was there before");
	Check(watch.Update({1, {}, {Rare, Unique}}, Level::RareUp, Start + 20000, 0).empty(), "and once");
}

void Merging() {
	auto watch = Settled();
	std::vector<Item> pile;
	uint64_t now = Start;
	std::vector<Item> said;
	for (uint32_t id = 10; said.empty(); ++id, now += Drops::SettleMs / 2) {
		pile.push_back(Make(id, Sound::Rare, Q::Rare, {6, 0}));
		said = watch.Update({1, {}, pile}, Level::RareUp, now, 0);
		Check(now <= Start + 2 * Drops::MergeMs, "a pile that keeps growing is still said");
	}
	Check(said.size() > 1, "as one phrase");
	auto best = Settled();
	const auto rune = Make(4, Sound::Rune, Q::Normal, {6, 0}, "Ist Rune"), set = Make(5, Sound::Legendary, Q::Set, {6, 0}), quest = Make(6, Sound::Quest, Q::Normal, {6, 0}, "Horadric Malus");
	(void)best.Update({1, {}, {Rare, rune, set, Unique, quest}}, Level::RareUp, Start, 0);
	const auto drops = best.Update({1, {}, {Rare, rune, set, Unique, quest}}, Level::RareUp, Start + Drops::SettleMs, 0);
	Check(drops.size() == 5 && drops[0].id == quest.id && drops[1].id == Unique.id && drops[2].id == set.id && drops[3].id == rune.id && drops[4].id == Rare.id,
		"the best first: quest item, unique, set, rune, rare");
}

void NotDrops() {
	auto held = Settled();
	(void)held.Update({1, {}, {}}, Level::RareUp, Start, Rare.id);
	(void)held.Update({1, {}, {Rare}}, Level::RareUp, Start + 100, 0);
	Check(held.Update({1, {}, {Rare}}, Level::RareUp, Start + 5000, 0).empty(), "what the player puts down is no drop");
	auto taken = Settled();
	(void)taken.Update({1, {}, {Unique}}, Level::RareUp, Start, 0);
	Check(taken.Update({1, {}, {}}, Level::RareUp, Start + 5000, 0).empty(), "one somebody took at once is not said");
	auto far = Settled();
	const auto distant = Make(9, Sound::Legendary, Q::Unique, {Drops::OnScreen + 1, 0});
	(void)far.Update({1, {}, {distant}}, Level::RareUp, Start, 0);
	(void)far.Update({1, {5, 0}, {distant}}, Level::RareUp, Start + 500, 0);
	Check(far.Update({1, {5, 0}, {distant}}, Level::RareUp, Start + 5000, 0).empty(), "nor is one walked up to");
	auto teleport = Settled();
	const auto there = Make(9, Sound::Legendary, Q::Unique, {60, 0});
	(void)teleport.Update({1, {50, 0}, {there}}, Level::RareUp, Start, 0);
	Check(teleport.Update({1, {50, 0}, {there}}, Level::RareUp, Start + 5000, 0).empty(), "nor what lies where the player teleports to");
	auto menu = Settled();
	(void)menu.Update({1, {}, {Unique}}, Level::RareUp, Start + 60000, 0);
	Check(menu.Update({1, {}, {Unique}}, Level::RareUp, Start + 61000, 0).size() == 1, "one that fell while a menu was open, the player standing there, still is");
}

void Levels() {
	Check(!Drops::Rank(Magic, Level::RareUp) && Drops::Rank(Magic, Level::MagicUp), "magic items are said only when asked for");
	Check(!Drops::Rank(Rare, Level::SetUnique) && Drops::Rank(Unique, Level::SetUnique), "rares can be left out");
	Check(!Drops::Rank(Unique, Level::Off), "and everything can be off");
	Check(!Drops::Rank(Make(7, Sound::Normal, Q::Normal, {}), Level::MagicUp) && !Drops::Rank(Make(7, Sound::Gold, Q::Normal, {}), Level::MagicUp),
		"the rest is a sound");
}

void Words() {
	Check(Drops::Say({}, {}, English).empty(), "nothing landed, nothing said");
	Check(Drops::Say({Unique}, {}, English) == "unique, Ring, right", "quality, name, direction");
	Check(Drops::Say({Unique, Rare, Rare, Rare}, {}, English) == "unique, Ring, right. 3 more", "the best, then a count");
	Check(Drops::Say({Unique}, {6, 0}, English) == "unique, Ring, here", "underfoot has no direction");
	Check(Drops::Say({Make(4, Sound::Rune, Q::Normal, {0, -6}, "Ist Rune")}, {}, English) == "Ist Rune, up", "a rune is its name");
	Check(Drops::Say({Make(4, Sound::Rare, Q::Rare, {6, 0}, "")}, {}, English) == "right", "a name that could not be read leaves no empty word");
}

void Gold() {
	GroundItems::GoldTally tally;
	Check(tally.Update(0, 0) == 0, "no gold, nothing said");
	Check(tally.Update(100, 1000) == 0 && tally.Update(50, 2000) == 0, "piles gather");
	Check(tally.Update(300, 1000 + GroundItems::GoldTally::GatherMs) == 450, "and are one amount, two seconds after the first");
	Check(tally.Update(0, 10000) == 0, "said once");
	(void)tally.Update(5, 11000);
	tally.Reset();
	Check(tally.Update(0, 20000) == 0, "a new game forgets what was not said");
}
}

int main() {
	Landing(); Merging(); NotDrops(); Levels(); Words(); Gold();
	Passed();
}
