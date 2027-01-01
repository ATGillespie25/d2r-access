#include "drops.h"
#include "entity_model.h"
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

Snapshot Seen(std::vector<Item> lying, std::vector<Item> falling = {}, GroundItems::Point player = {}) {
	Snapshot snapshot{1, player, std::move(lying)};
	snapshot.falling = std::move(falling);
	return snapshot;
}
// A watch that has just arrived, with `there` already lying about.
Drops::Watch Arrived(std::vector<Item> there = {}) {
	Drops::Watch watch;
	Check(watch.Update(Seen(std::move(there)), Level::RareUp, 0).empty(), "nothing is said on arrival");
	return watch;
}

void Landing() {
	auto watch = Arrived({Rare});
	Check(watch.Update(Seen({Rare}), Level::RareUp, 0).empty(), "what lay there on arrival is no drop");
	Check(watch.Update(Seen({Rare}, {Unique}), Level::RareUp, 0).empty() && watch.Waits(), "one that falls is owed, and said once it lies there");
	const auto drops = watch.Update(Seen({Rare, Unique}), Level::RareUp, 0);
	Check(drops.size() == 1 && drops[0].id == Unique.id, "in the very look that finds it landed, without what was there before");
	Check(!watch.Waits() && watch.Update(Seen({Rare, Unique}), Level::RareUp, 0).empty(), "and once");
	auto late = Arrived();
	for (int look = 0; look < 1000; ++look) Check(late.Update(Seen({}), Level::RareUp, 0).empty(), "an empty floor");
	Check(late.Update(Seen({Rare}), Level::RareUp, 0).empty(), "what comes into sight lying there is no drop, however long after arriving");
	auto early = Drops::Watch{};
	Check(early.Update(Seen({}, {Unique}), Level::RareUp, 0).empty() && early.Update(Seen({Unique}), Level::RareUp, 0).size() == 1, "and what falls in the first look is one");
}

void Merging() {
	auto watch = Arrived();
	const auto second = Make(11, Sound::Rare, Q::Rare, {7, 0}), later = Make(12, Sound::Rare, Q::Rare, {8, 0});
	Check(watch.Update(Seen({}, {Rare, second, Magic}), Level::RareUp, 0).empty(), "a pile falls");
	for (int look = 0; look < 1000; ++look) Check(watch.Update(Seen({Rare}, {second}), Level::RareUp, 0).empty(), "the first of it waits for the rest as long as that falls");
	Check(watch.Update(Seen({Rare, second}, {later}), Level::RareUp, 0).size() == 2, "then it is one phrase, and another pile begun meanwhile does not hold it up");
	Check(watch.Update(Seen({Rare, second, later}), Level::RareUp, 0).size() == 1, "which is said by itself");
	auto caught = Arrived();
	(void)caught.Update(Seen({}, {Rare, second}), Level::RareUp, 0);
	(void)caught.Update(Seen({Rare}, {second}), Level::RareUp, 0);
	Check(caught.Update(Seen({Rare}), Level::RareUp, 0).size() == 1, "one that never lands is not waited for");
	auto white = Arrived();
	(void)white.Update(Seen({}, {Rare, Magic}), Level::RareUp, 0);
	Check(white.Update(Seen({Rare}, {Magic}), Level::RareUp, 0).size() == 1, "nor is one that isn't said");
	auto best = Arrived();
	const auto rune = Make(4, Sound::Rune, Q::Normal, {6, 0}, "Ist Rune"), set = Make(5, Sound::Legendary, Q::Set, {6, 0}), quest = Make(6, Sound::Quest, Q::Normal, {6, 0}, "Horadric Malus");
	(void)best.Update(Seen({}, {Rare, rune, set, Unique, quest}), Level::RareUp, 0);
	const auto drops = best.Update(Seen({Rare, rune, set, Unique, quest}), Level::RareUp, 0);
	Check(drops.size() == 5 && drops[0].id == quest.id && drops[1].id == Unique.id && drops[2].id == set.id && drops[3].id == rune.id && drops[4].id == Rare.id,
		"the best first: quest item, unique, set, rune, rare");
}

void NotDrops() {
	auto held = Arrived();
	(void)held.Update(Seen({}), Level::RareUp, Rare.id);
	(void)held.Update(Seen({}, {Rare}), Level::RareUp, 0);
	Check(!held.Waits() && held.Update(Seen({Rare}), Level::RareUp, 0).empty(), "what the player puts down is no drop");
	auto taken = Arrived();
	(void)taken.Update(Seen({}, {Unique}), Level::RareUp, 0);
	Check(taken.Update(Seen({}), Level::RareUp, 0).empty() && !taken.Waits(), "one somebody took at once is not said");
	auto far = Arrived();
	const auto distant = Make(9, Sound::Legendary, Q::Unique, {Drops::OnScreen + 1, 0});
	(void)far.Update(Seen({}, {distant}), Level::RareUp, 0);
	(void)far.Update(Seen({distant}), Level::RareUp, 0);
	Check(far.Update(Seen({distant}, {}, {5, 0}), Level::RareUp, 0).empty(), "nor is one walked up to");
	auto teleport = Arrived();
	const auto there = Make(9, Sound::Legendary, Q::Unique, {60, 0});
	teleport.Missed();
	Check(teleport.Update(Seen({there}, {}, {50, 0}), Level::RareUp, 0).empty(), "nor what lies where the player teleports to");
	Check(teleport.Update(Seen({there}, {Rare}, {50, 0}), Level::RareUp, 0).empty() && teleport.Update(Seen({there, Rare}, {}, {12, 0}), Level::RareUp, 0).size() == 1,
		"but what was falling as the player jumped still is");
	auto menu = Arrived({Rare});
	menu.Missed();
	const auto behind = menu.Update(Seen({Rare, Unique}), Level::RareUp, 0);
	Check(behind.size() == 1 && behind[0].id == Unique.id, "one that fell while a menu was open, the player standing there, still is");
}

// A drop nobody saw fall is silent, so it must at least be in the log.
void Unseen() {
	auto watch = Arrived();
	Check(watch.Update(Seen({Rare}), Level::RareUp, 0).empty() && watch.Unseen() == std::vector<uint32_t>{Rare.id}, "one that lies there at once, on ground looked at before, is noted");
	Check(watch.Update(Seen({Rare}), Level::RareUp, 0).empty() && watch.Unseen().empty(), "once");
	(void)watch.Update(Seen({Rare}, {Unique}), Level::RareUp, 0);
	Check(watch.Update(Seen({Rare, Unique}), Level::RareUp, 0).size() == 1 && watch.Unseen().empty(), "one that was seen to fall is said instead");
	auto walk = Arrived();
	Check(walk.Update(Seen({Make(8, Sound::Rare, Q::Rare, {30, 0})}, {}, {8, 0}), Level::RareUp, 0).empty() && walk.Unseen().empty(), "one that comes into sight as the player walks is not");
	auto hand = Arrived();
	(void)hand.Update(Seen({}), Level::RareUp, Rare.id);
	(void)hand.Update(Seen({Rare}), Level::RareUp, 0);
	Check(hand.Unseen().empty(), "nor what the player laid down");
}

void Levels() {
	Check(!Drops::Rank(Magic, Level::RareUp) && Drops::Rank(Magic, Level::MagicUp), "magic items are said only when asked for");
	Check(!Drops::Rank(Rare, Level::SetUnique) && Drops::Rank(Unique, Level::SetUnique), "rares can be left out");
	Check(!Drops::Rank(Unique, Level::Off), "and everything can be off");
	Check(!Drops::Rank(Make(7, Sound::Normal, Q::Normal, {}), Level::MagicUp) && !Drops::Rank(Make(7, Sound::Gold, Q::Normal, {}), Level::MagicUp),
		"the rest is a sound");
}

void Words() {
	Check(Drops::Say(Unique, {}, English) == "unique, Ring, right", "quality, name, direction");
	Check(Drops::Say(Unique, {-60, 0}, English).empty(), "off the screen it is no use to say");
	Check(Drops::Say(Unique, {6, 0}, English) == "unique, Ring, here", "underfoot has no direction");
	Check(Drops::Say(Make(4, Sound::Rune, Q::Normal, {0, -6}, "Ist Rune"), {}, English) == "Ist Rune, up", "a rune is its name");
	Check(Drops::Say(Make(4, Sound::Rare, Q::Rare, {6, 0}, ""), {}, English) == "right", "a name that could not be read leaves no empty word");
}

}

int main() {
	Landing(); Merging(); NotDrops(); Unseen(); Levels(); Words();
	Passed();
}
