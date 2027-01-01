#include "own_drops.h"
#include "test_support.h"

using namespace D2RAccess;
using EntityModel::Entity;

namespace {
Entity Item(uint32_t id, const char* name, double x = 100) {
	return {.id = id, .kind = EntityModel::Kind::Item, .position = {x, 100}, .name = name, .category = EntityModel::Category::Item};
}
Entity Gold(uint32_t id, int amount) {
	auto pile = Item(id, "gold");
	pile.name = std::to_string(amount) + " gold"; // as the reader names one
	pile.gold = amount;
	return pile;
}

// 2026-12-30: a Damaged Buckler was dropped, and the next F picked it up again.
void Things() {
	OwnDrops::Memory memory;
	const auto buckler = Item(27, "Damaged Buckler"), loot = Item(65, "Crude Club", 110);
	memory.Carries(27);
	memory.Sees({loot});
	memory.Sees({buckler, loot});
	Check(memory.Own(buckler) && !memory.Own(loot), "what the player carried and lies there is their own drop, what a monster dropped is not");
	memory.Sees({});
	auto again = buckler;
	again.id = 140;
	memory.Sees({again});
	Check(memory.Own(again), "it still is when its room is loaded again and it has another id");
	auto second = buckler;
	second.id = 141;
	memory.Sees({again, second});
	Check(!memory.Own(second), "another of the name beside it is not");
	Check(memory.Had(buckler.id) && !memory.Had(second.id), "what the player has had is known by its id alone");
	memory.Carries(140);
	memory.Sees({second});
	Check(!memory.Own(second), "nor one that lies where it was, once it was taken up again");
	memory.Reset();
	Check(!memory.Own(buckler), "another game has other ids");
}

void Piles() {
	OwnDrops::Memory memory;
	memory.Purse(500);
	memory.Sees({Gold(1, 200)});
	memory.Sees({Gold(1, 200)});
	memory.Purse(300);
	memory.Sees({Gold(1, 200), Gold(2, 200), Gold(3, 200)});
	Check(!memory.Own(Gold(1, 200)) && memory.Own(Gold(2, 200)) && !memory.Own(Gold(3, 200)), "of piles alike the one that is new is the one dropped, and only one");
	memory.Sees({Gold(4, 50)});
	memory.Purse(250);
	memory.Sees({Gold(4, 50)});
	Check(memory.Own(Gold(4, 50)), "the pile may be seen a look before the purse shows it");
	memory.Purse(100);
	memory.Purse(120);
	memory.Sees({Gold(5, 150)});
	Check(!memory.Own(Gold(5, 150)), "gold spent before the last change is no pile's");
}
}

int main() {
	Things();
	Piles();
	Passed();
}
