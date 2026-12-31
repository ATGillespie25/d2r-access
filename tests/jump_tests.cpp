#include "jump.h"
#include "native_level_exits.h"
#include "test_support.h"

#include <algorithm>
#include <string>

using namespace D2RAccess;
using namespace D2RAccess::Jump;
using EntityModel::Category;
using Thing = EntityModel::Kind;

namespace {
Entity Make(uint32_t id, const char* name, Thing kind = Thing::Enemy, CollisionWorld::Position at = {}) {
	Entity entity;
	entity.id = id;
	entity.kind = kind;
	entity.name = name;
	entity.position = at.x || at.y ? at : CollisionWorld::Position{id * 100.0, 0};
	entity.unit = 1;
	if (kind == Thing::Item) entity.category = Category::Item;
	return entity;
}

// Keys pressed over a world that changes between them.
struct Player {
	Pass pass;
	std::vector<Entity> world; // nearest first
	std::optional<CollisionWorld::Position> at = CollisionWorld::Position{500, 500};
	std::optional<CurrentTarget::Tracked> held;

	std::string Press(int delta, Kind kind = Kind::Enemy, uint64_t session = 1, int level = 2) {
		std::vector<const Entity*> things;
		for (const auto& entity : world) things.push_back(&entity);
		const auto pick = pass.Step(kind, session, level, at, things, held ? &*held : nullptr, delta);
		if (!pick) return "none";
		held.emplace();
		held->entity = world[*pick];
		return world[*pick].name;
	}
	std::string Next() { return Press(1); }
	std::string Back() { return Press(-1); }
};
Player Among(std::vector<Entity> world) {
	Player player;
	player.world = std::move(world);
	return player;
}
const Entity A = Make(1, "A"), B = Make(2, "B"), C = Make(3, "C"), D = Make(4, "D");

void OutwardAndPastTheEnds() {
	auto player = Among({A, B, C});
	Check(player.Next() == "A" && player.Next() == "B" && player.Next() == "C", "presses step outward, nearest first");
	Check(player.Next() == "A" && player.Next() == "B", "past the last it goes round to the nearest");
	Check(player.Back() == "A", "back goes to the one heard before");
	Check(player.Back() == "C" && player.Back() == "B" && player.Back() == "A" && player.Back() == "C", "back past the first goes to the farthest");
	Check(player.Next() == "A", "on from the farthest begins again");
	auto first = Among({A, B, C});
	Check(first.Back() == "A", "a first press names the nearest, whichever way");
}

void OrderChanges() {
	auto player = Among({A, B, C});
	Check(player.Next() == "A", "the nearest");
	player.world = {B, A, C};
	Check(player.Next() == "B" && player.Next() == "C", "two that swap places are each heard once");
	Check(player.Back() == "B" && player.Back() == "A", "and back goes the way they were heard");
	Check(player.Next() == "B" && player.Next() == "C", "on again goes over the same ones");
	player.world = {D, B, A, C};
	Check(player.Next() == "D", "one that comes nearer is not heard already");
	Check(player.Next() == "D", "and is the nearest now");
}

void VanishedOnes() {
	auto player = Among({A, B, C, D});
	Check(player.Next() == "A" && player.Next() == "B" && player.Next() == "C", "three heard");
	player.world = {A, C, D};
	Check(player.Back() == "A", "back passes over one that is gone");
	Check(player.Next() == "C", "and so does going on");
	player.world = {A, D};
	Check(player.Next() == "A" && player.Next() == "D", "when the one just heard dies, on begins at the nearest again");
	player.world = {D};
	Check(player.Back() == "D", "with the others gone the last one is said to begin again");
	player.world.clear();
	Check(player.Next() == "none" && player.Back() == "none", "nothing there is said each time");
	player.world = {B, C};
	Check(player.Next() == "B", "what comes after that is a new list");
}

void AloneOrNone() {
	auto player = Among({A});
	Check(player.Next() == "A" && player.Next() == "A" && player.Back() == "A", "a list of one is said at each press");
	auto none = Among({});
	Check(none.Next() == "none" && none.Back() == "none", "an empty list has nothing to step to");
}

void NewPass() {
	auto player = Among({A, B, C});
	Check(player.Next() == "A" && player.Next() == "B", "two heard");
	player.at->x += 20;
	Check(player.Next() == "C", "still going a few steps on");
	player.at->x += 40;
	Check(player.Next() == "A" && player.Next() == "B", "a screen further on, it begins at the nearest and says no edge");
	for (const char* name : {"A", "B", "C"}) { player.at->x += 20; Check(player.Next() == name, "pressed on the run, each press goes on from the last"); }
	player.at.reset();
	Check(player.Next() == "A", "and where the player is not known, on it goes");
	player.at = CollisionWorld::Position{900, 500};
	Check(player.Next() == "B", "a screen on, with the target the nearest still, the next nearest is named");
	player.held.reset();
	player.at->x += 500;
	Check(player.Next() == "A", "and with no target the nearest");
	player.world = {Make(9, "Charm", Thing::Item)};
	Check(player.Press(1, Kind::Loot) == "Charm", "another kind");
	player.world = {A, B, C};
	Check(player.Next() == "A", "and back to the first kind begins at the nearest");
	Check(player.Next() == "B" && player.Next() == "C", "all heard");
	player.held.reset(); // as a new level or game lets go of the target
	Check(player.Press(1, Kind::Enemy, 1, 3) == "A" && player.Press(1, Kind::Enemy, 1, 3) == "B", "another level begins anew");
	player.held.reset();
	Check(player.Press(1, Kind::Enemy, 2, 3) == "A", "and another game");
	Check(player.Press(1, Kind::Enemy, 2, 3) == "B", "two heard");
	player.pass.Clear();
	player.held.reset();
	Check(player.Press(1, Kind::Enemy, 2, 3) == "A", "a cleared pass begins at the nearest");
}

void AlwaysTheNearest() {
	auto player = Among({A, B, C});
	const auto nearest = [&] { // as JumpService::Nearest asks
		player.pass.Clear();
		player.held.reset();
		return player.Next();
	};
	Check(player.Next() == "A" && player.Next() == "B" && player.Next() == "C", "at the end of the list");
	Check(nearest() == "A" && nearest() == "A", "the nearest, and the same again, with no word of an edge");
	Check(player.Next() == "B" && player.Next() == "C", "the plain key goes on outward from it");
	player.world = {B, A, C};
	Check(nearest() == "B" && player.Next() == "A", "what is nearest now is taken, and all others are to be heard");
	player.world.clear();
	Check(nearest() == "none", "none is said");
}

void GoesOnFromAnothersChoice() {
	auto player = Among({A, B, C});
	const auto choose = [&](const Entity& entity) {
		player.held.emplace();
		player.held->entity = entity;
	};
	choose(A);
	Check(player.Next() == "B", "the enemy an attack just took is not named again");
	choose(C);
	Check(player.Next() == "A", "a choice made in between counts as heard");
	auto late = Among({A, B, C});
	late.held.emplace();
	late.held->entity = A;
	late.at->x += 500;
	Check(late.Next() == "B", "so does one chosen long ago and far away, while it is the target");
	auto lost = Among({A, B});
	lost.held.emplace();
	lost.held->entity = A;
	lost.held->loss = CurrentTarget::Loss::Dead;
	Check(lost.Next() == "A", "nor one that is lost");
}

void Lookalikes() {
	// Two of a name on one spot, and a thing the game gave a new id.
	auto player = Among({Make(5, "Ring", Thing::Item, {10, 10}), Make(6, "Ring", Thing::Item, {10, 10}), Make(7, "Axe", Thing::Item, {30, 10})});
	Check(player.Press(1, Kind::Loot) == "Ring" && player.held->entity.id == 5, "the first of two alike");
	Check(player.Press(1, Kind::Loot) == "Ring" && player.held->entity.id == 6, "the second is not taken for the first");
	player.world.erase(player.world.begin());
	Check(player.Press(-1, Kind::Loot) == "Axe", "nor is it once the first is picked up");
	auto again = Among({Make(5, "Ring", Thing::Item, {10, 10}), Make(7, "Axe", Thing::Item, {30, 10})});
	Check(again.Press(1, Kind::Loot) == "Ring", "an item");
	again.world[0].id = 50;
	Check(again.Press(1, Kind::Loot) == "Axe", "read again under a new id it is still heard");
}

void WhatEachOffers() {
	auto detour = Make(1, "round", Thing::Exit);
	detour.category = Category::UnexploredRoom;
	auto room = detour;
	room.kind = Thing::Room;
	auto known = room;
	known.category = Category::Room;
	auto doorway = Make(2, "doorway", Thing::Object);
	doorway.doorway = true;
	auto route = Make(3, "where you died, by the stairs", Thing::Exit);
	route.category = Category::Corpse;
	const Entity all[] = {A, room, detour, known, Make(4, "Charm", Thing::Item), Make(5, "Chest", Thing::Object), doorway,
		Make(6, "Corpse", Thing::Corpse), route, Make(7, "Stairs", Thing::Exit), Make(8, "Raine", Thing::Player), Make(9, "Akara", Thing::Npc)};
	const auto offered = [&](Kind kind) {
		std::string names;
		for (size_t i = 0; i < std::size(all); ++i) if (Offers(kind, all[i])) names += std::to_string(i) + " ";
		return names;
	};
	Check(offered(Kind::Enemy) == "0 " && offered(Kind::Loot) == "4 " && offered(Kind::Player) == "10 " && offered(Kind::Townsfolk) == "11 ", "one kind each");
	Check(offered(Kind::Unexplored) == "1 2 ", "unexplored rooms and the ways round to them");
	Check(offered(Kind::Object) == "5 7 8 ", "objects and the dead, but no doorway");
	Check(offered(Kind::Exit) == "9 ", "only what leads out");
}

void OwnDeathComesFirst() {
	const auto listed = [](Entity entity) { MapSurvey::Landmark place; place.entity = std::move(entity); return place; };
	const auto names = [](const std::vector<MapSurvey::Landmark>& places) {
		std::string all;
		for (const auto& place : places) all += place.entity.name + " ";
		return all;
	};
	auto friends = Make(1, "Raine's", Thing::Corpse), own = Make(2, "own", Thing::Corpse), died = Make(3, "died", Thing::Corpse), way = Make(4, "way", Thing::Exit);
	for (auto* corpse : {&friends, &own, &died, &way}) corpse->category = Category::Corpse;
	own.ownCorpse = true;
	died.placeId = UINT64_MAX;
	died.position = {own.position.x + 30, own.position.y};
	std::vector places{listed(Make(5, "chest", Thing::Object)), listed(friends), listed(died), listed(Make(6, "urn", Thing::Object)), listed(own)};
	OwnDeathFirst(places);
	Check(names(places) == "own died chest Raine's urn ", "the player's own corpse, then where they died, then the rest nearest first");
	// The corpse on the spot itself is all that is listed for it.
	places = {listed(died), listed(own)};
	places[0].entity.position = {100, 100};
	places[1].entity.position = {103, 104};
	OwnDeathFirst(places);
	Check(names(places) == "own ", "the corpse and the place of death at one spot are listed once");
	places = {listed(died), listed(own)};
	places[1].entity.position = {places[0].entity.position.x + 30, places[0].entity.position.y};
	OwnDeathFirst(places);
	Check(names(places) == "own died ", "a corpse that lies elsewhere leaves the place listed");
	places = {listed(Make(5, "stash", Thing::Object)), listed(way)};
	OwnDeathFirst(places);
	Check(names(places) == "way stash ", "elsewhere the way there comes first");
}

MapSurvey::Landmark Place(uint64_t id, Thing kind = Thing::Room) {
	MapSurvey::Landmark place;
	place.entity.kind = kind;
	place.entity.category = Category::UnexploredRoom;
	place.entity.placeId = id;
	return place;
}
std::vector<uint64_t> Ids(const std::vector<MapSurvey::Landmark>& places) {
	std::vector<uint64_t> ids;
	for (const auto& place : places) ids.push_back(place.entity.placeId);
	return ids;
}
void WhereToExplore() {
	const std::vector<MapSurvey::Landmark> listed{Place(9, Thing::Exit), Place(1), Place(2), Place(3), Place(4), Place(5)};
	using List = std::vector<uint64_t>;
	Check(Ids(InOrderToExplore(listed, List{3, 1}, {5, 4}, {})) == List{3, 1, 4, 5, 9},
		"by rooms away, then past pads nearest first, then round by a neighbour; one with no way is left out");
	Check(Ids(InOrderToExplore(listed, List{3, 1}, {5}, {3, 5})) == List{1, 9}, "none already given up on");
	Check(Ids(InOrderToExplore(listed, std::nullopt, {}, {2})) == List{1, 3, 4, 5, 9}, "nearest first when the player's room is not known");
	Check(InOrderToExplore({}, List{}, {}, {}).empty(), "nothing left");
	auto chest = Place(7);
	chest.entity.category = Category::Treasure;
	Check(InOrderToExplore({chest}, std::nullopt, {}, {}).empty(), "nothing that is not unexplored");
}

void Seals() {
	const auto& strings = Strings::For(Strings::Language::enUS);
	const auto seal = [](uint8_t number, CollisionWorld::Position at) {
		auto entity = Make(100u + number, "", Thing::Object, at);
		entity.name = "Seal " + std::to_string(number);
		entity.category = Category::Quest;
		entity.questObject = true;
		entity.seal = number;
		return entity;
	};
	std::vector<Entity> things{seal(1, {10, 10}), seal(2, {60, 10}), seal(3, {90, 10})};
	// Kept from an earlier game on the same map: a place, with no number.
	auto kept = seal(4, {120, 10});
	kept.seal = 0;
	kept.unit = Entity::NoUnit;
	kept.placeId = NativeLevelExits::Identity(kept.position);
	things.push_back(kept);
	const auto names = [&] {
		std::string all;
		for (const auto& thing : things) if (Offers(Kind::Object, thing)) all += thing.name + "; ";
		return all;
	};
	ListOpened(things, {}, strings);
	Check(names() == "Seal 1; Seal 2; Seal 3; Seal 4; ", "shut seals go by their number");
	ListOpened(things, {{2, {60, 10}, "Seal 2"}, {4, {120, 10}, "Seal 4"}, {5, {150, 10}, "Seal 5"}}, strings);
	Check(names() == "Seal 1; Seal 3; Opened, Seal 2; Opened, Seal 4; Opened, Seal 5; ", "open ones say so first, once each, seen shut or not");
	const auto& opened = things.back();
	CurrentTarget::Tracked target;
	target.entity = opened;
	Check(!CurrentTarget::Usable(opened) && CurrentTarget::ForUse(&target) == CurrentTarget::Act::Walk, "an open seal is walked to and not used");
	Player player = Among(things);
	Check(player.Press(1, Kind::Object) == "Seal 1" && player.Press(1, Kind::Object) == "Seal 3" && player.Press(1, Kind::Object) == "Opened, Seal 2",
		"the seals are stepped through");
	// The one just heard is opened: it is still the same seal, and is not named a second time.
	Player opening = Among({seal(1, {10, 10}), seal(2, {60, 10})});
	Check(opening.Press(1, Kind::Object) == "Seal 1", "a shut seal");
	ListOpened(opening.world, {{1, {10, 10}, "Seal 1"}}, strings);
	Check(opening.Press(1, Kind::Object) == "Seal 2" && opening.Press(-1, Kind::Object) == "Opened, Seal 1", "going back tells that it is open now");
}
}

int main() {
	OutwardAndPastTheEnds();
	OrderChanges();
	VanishedOnes();
	AloneOrNone();
	NewPass();
	AlwaysTheNearest();
	GoesOnFromAnothersChoice();
	Lookalikes();
	WhatEachOffers();
	OwnDeathComesFirst();
	WhereToExplore();
	Seals();
	Passed();
}
