#include "battle/skill_cast.h"
#include "current_target.h"
#include "first_answer.h"
#include "teleport_aim.h"
#include "test_support.h"

#include <algorithm>
#include <string>
#include <vector>

using namespace D2RAccess;
using namespace D2RAccess::CurrentTarget;
using CombatTarget::Candidate;
using EntityModel::Category;
using EntityModel::Kind;

namespace {
constexpr uint64_t Session = 7;
constexpr int Level = 2;
constexpr uint64_t Later = 5000; // when a look is taken; things are chosen before
constexpr Position Here{100, 100};
constexpr uint8_t MonsterUnit = 1, ObjectUnit = 2, ItemUnit = 4, PlayerUnit = 0;

Entity Thing(Kind kind, uint32_t id, Position at, const char* name, uint8_t unit) {
	Entity entity;
	entity.kind = kind;
	entity.id = id;
	entity.position = at;
	entity.name = name;
	entity.unit = unit;
	entity.category = kind == Kind::Enemy ? Category::Enemy : kind == Kind::Item ? Category::Item : kind == Kind::Player ? Category::Player
		: kind == Kind::Npc ? Category::Npc : kind == Kind::Exit ? Category::Exit : Category::Interactable;
	return entity;
}
Entity Enemy(uint32_t id, double away, const char* name = "Fallen") { return Thing(Kind::Enemy, id, {Here.x + away, Here.y}, name, MonsterUnit); }
Entity Place(Kind kind, uint64_t place, Position at, const char* name) {
	auto entity = Thing(kind, 0, at, name, Entity::NoUnit);
	entity.placeId = place;
	return entity;
}
Reading See(const std::vector<Entity>& things, bool decisive = false, std::vector<uint32_t> dead = {}) {
	Reading reading;
	reading.now = Later;
	reading.player = Here;
	reading.things = &things;
	reading.dead = std::move(dead);
	reading.decisive = decisive;
	return reading;
}
// What is on screen, nearest first, as the service hands it over.
std::vector<Candidate> Ranked(const std::vector<Entity>& things) {
	std::vector<Candidate> ranked;
	for (const auto& entity : things) {
		if (entity.kind != Kind::Enemy || !CombatTarget::OnScreen(Here, entity.position)) continue;
		Candidate candidate;
		candidate.entity = entity;
		candidate.distance = entity.position.x - Here.x;
		candidate.steps = static_cast<int>(candidate.distance);
		candidate.sight = true;
		ranked.push_back(candidate);
	}
	std::sort(ranked.begin(), ranked.end(), [](const auto& a, const auto& b) { return a.distance < b.distance; });
	return ranked;
}
std::vector<const Entity*> List(const std::vector<Entity>& things) {
	std::vector<const Entity*> list;
	for (const auto& thing : things) list.push_back(&thing);
	return list;
}
Holder With(const Entity& entity, Source source = Source::Scanner, uint64_t now = 1000) {
	Holder holder;
	holder.Enter(Session, Level);
	holder.Choose(entity, source, now);
	return holder;
}
struct Pressed { Aim aim; std::vector<Candidate> ranked; };
// `aim.at` points into `ranked`, so both are kept.
void Press(Attack& attack, Holder& holder, const std::vector<Entity>& things, Pressed& out, bool nearest = true, std::vector<uint32_t> dead = {}) {
	out.ranked = Ranked(things);
	out.aim = attack.Press(holder, See(things, false, std::move(dead)), out.ranked, nearest);
}
void Hold(Attack& attack, Holder& holder, const std::vector<Entity>& things, Pressed& out, bool nearest = true, std::vector<uint32_t> dead = {}) {
	out.ranked = Ranked(things);
	out.aim = attack.Hold(holder, See(things, false, std::move(dead)), out.ranked, nearest);
}
}

int main() {
	const std::vector<Entity> three{Enemy(1, 5), Enemy(2, 10, "Zombie"), Enemy(3, 15, "Quill Rat")};
	{
		// The scanner's choice is the one attacked, not the nearest.
		auto holder = With(three[1]);
		Attack attack;
		Pressed p;
		Press(attack, holder, three, p);
		Check(p.aim.at && p.aim.at->entity.id == 2 && !p.aim.chosen, "the attack goes at the scanner's choice, without naming it again");
		Hold(attack, holder, three, p);
		Check(p.aim.at && p.aim.at->entity.id == 2, "and stays on it while held");
		// Tab during the hold turns it.
		holder.Choose(three[2], Source::Step, 2100);
		Hold(attack, holder, three, p);
		Check(p.aim.at && p.aim.at->entity.id == 3 && !p.aim.chosen, "a held attack follows a new enemy chosen");
		// Looking at an item does not.
		holder.Choose(Thing(Kind::Item, 9, {101, 100}, "Cap", ItemUnit), Source::Pick, 2200);
		Hold(attack, holder, three, p);
		Check(p.aim.at && p.aim.at->entity.id == 3 && holder.Get()->entity.id == 9, "browsing something else leaves a held attack and the choice alone");
		Hold(attack, holder, {three[0], three[1]}, p, true, {3});
		Check(p.aim.loss == Loss::Dead && p.aim.at && p.aim.at->entity.id == 1 && holder.Get()->entity.id == 9, "its next enemy does not overwrite that choice");
	}
	{
		// Without an enemy chosen, the nearest: set and named.
		Holder holder;
		holder.Enter(Session, Level);
		Attack attack;
		Pressed p;
		Press(attack, holder, three, p);
		Check(p.aim.at && p.aim.at->entity.id == 1 && p.aim.chosen, "with no target the nearest is taken, to be named");
		Check(holder.Get() && holder.Get()->entity.id == 1 && holder.Get()->source == Source::Fight, "and becomes the target");
		holder.Choose(Thing(Kind::Object, 40, {102, 100}, "Chest", ObjectUnit), Source::Pick, 1500);
		Press(attack, holder, three, p);
		Check(p.aim.at && p.aim.at->entity.id == 1 && holder.Get()->entity.id == 40, "an attack key takes the nearest and leaves a target that is no enemy in place");
		holder.Choose(three[0], Source::Step, 1600);
		Press(attack, holder, {}, p);
		Check(!p.aim.at && p.aim.loss == Loss::Missing, "one press settles that an enemy is not where it was");
		Press(attack, holder, {}, p);
		Check(!p.aim.at && p.aim.away.empty() && p.aim.loss == Loss::None, "nobody there: nothing to aim at");
	}
	{
		// W walks to a way out while attacks are tapped at what comes near.
		for (const Entity& chosen : {Thing(Kind::Exit, 7, {160, 100}, "Cold Plains", Entity::NoUnit), Thing(Kind::Player, 8, {130, 100}, "Ali", Entity::NoUnit),
			Thing(Kind::Object, 40, {102, 100}, "Chest", ObjectUnit)}) {
			auto holder = With(chosen, Source::Step);
			const auto stays = [&] { return holder.Get() && holder.Get()->entity.kind == chosen.kind && holder.Get()->entity.id == chosen.id; };
			Attack attack;
			Pressed p;
			Press(attack, holder, three, p);
			Check(p.aim.at && p.aim.at->entity.id == 1 && p.aim.chosen && stays(), "a tapped attack goes at the nearest, named, and what was chosen stays");
			Hold(attack, holder, three, p);
			Check(p.aim.at && p.aim.at->entity.id == 1 && stays(), "so does a held one");
			Press(attack, holder, three, p);
			Check(p.aim.at && p.aim.at->entity.id == 1 && !p.aim.chosen && stays(), "the next tap at the same enemy does not name it again");
			Press(attack, holder, {three[1], three[2]}, p, true, {1});
			Check(p.aim.at && p.aim.at->entity.id == 2 && p.aim.chosen && stays(), "at another it does");
			Press(attack, holder, {}, p);
			Check(!p.aim.at && !p.aim.stop && p.aim.away.empty() && p.aim.loss == Loss::None && stays(), "and with nobody about there is nobody to aim at");
		}
	}
	{
		// A quick cast: the same rules for a skill that goes at a monster, and none of them for the others.
		constexpr int Attack0 = 0, FireBolt = 36, RaiseSkeleton = 70, FrozenArmor = 40;
		Check(SkillCast::AimsAtMonster(Attack0) && SkillCast::AimsAtMonster(FireBolt), "a blow and a flying spell are aimed");
		Check(!SkillCast::AimsAtMonster(RaiseSkeleton) && !SkillCast::AimsAtMonster(FrozenArmor)
			&& !SkillCast::AimsAtMonster(TeleportAim::Skill), "a corpse skill, a buff and Teleport are left alone");
		auto holder = With(three[2]);
		Attack attack;
		Pressed p;
		Press(attack, holder, three, p);
		Check(p.aim.at->entity.id == 3 && !p.aim.chosen, "a quick cast goes at the enemy chosen, not at the nearest");
		Press(attack, holder, three, p);
		Check(p.aim.at->entity.id == 3 && !p.aim.chosen, "and so does the next, without a word");
		Press(attack, holder, {three[0], three[1]}, p, true, {3});
		Check(p.aim.loss == Loss::Dead && p.aim.lost == "Quill Rat" && p.aim.lostId == 3 && p.aim.at->entity.id == 1 && p.aim.chosen
			&& holder.Get()->entity.id == 1, "the next one after a kill says the death and names the nearest");
		Press(attack, holder, {three[1]}, p, false, {1});
		Check(p.aim.loss == Loss::Dead && !p.aim.at && p.aim.stop && !holder.Get(), "set to stop, it says the death and goes at nobody");
		Press(attack, holder, {three[1]}, p, false);
		Check(p.aim.at && p.aim.at->entity.id == 2 && p.aim.chosen, "the press after that is a new attack");
	}
	{
		// Tab and the scanner step from the same target.
		auto holder = With(three[0]);
		const std::vector<Entity> scanner{three[0], three[1], three[2]};
		Check(Step(List(three), holder.Get(), 1) == 1, "Tab goes on from what the scanner named");
		holder.Choose(three[1], Source::Step, 1100);
		Check(Step(List(scanner), holder.Get(), 1) == 2, "the scanner goes on from what Tab named");
		Check(Step(List(scanner), holder.Get(), -1) == 0, "and back");
		holder.Choose(three[2], Source::Step, 1200);
		Check(Step(List(three), holder.Get(), 1) == 0, "past the farthest it wraps to the nearest");
		const std::vector<Entity> others{Thing(Kind::Object, 1, {101, 100}, "Barrel", ObjectUnit), Thing(Kind::Object, 3, {103, 100}, "Urn", ObjectUnit)};
		Check(Step(List(others), holder.Get(), 1) == 0, "an object with an enemy's id is not that enemy");
		Check(Step(List(others), nullptr, -1) == 0, "a step back with nothing chosen starts at the nearest too");
		Check(Deliberate(Source::Scanner) && Deliberate(Source::Step) && !Deliberate(Source::Fight) && !Deliberate(Source::Use),
			"only what the player pointed at counts as chosen");
	}
	{
		// Out of sight and back.
		auto holder = With(Enemy(1, 60));
		const std::vector<Entity> none;
		for (int i = 0; i < 10; ++i) holder.Observe(See(none, true));
		Check(holder.Get() && holder.Get()->loss == Loss::None && holder.Get()->seenMs == 1000, "an enemy out of sight is kept");
		Check(holder.Get()->entity.position.x == Here.x + 60, "at its last known place");
		Reading unread;
		unread.player = {Here.x + 60, Here.y};
		unread.decisive = true;
		holder.Observe(unread);
		Check(holder.Get()->loss == Loss::None, "a look that could not be read says nothing");
		const std::vector<Entity> back{Enemy(1, 30)};
		holder.Observe(See(back));
		Check(holder.Get()->seenMs == Later && holder.Get()->entity.position.x == Here.x + 30, "it comes back as the same target, where it is now");
	}
	{
		// Out of sight during a held attack: kept, said, and struck again on its return.
		auto holder = With(three[1]);
		Attack attack;
		Pressed p;
		Press(attack, holder, three, p);
		Hold(attack, holder, {three[0], Enemy(2, 45, "Zombie")}, p);
		Check(!p.aim.at && p.aim.away == "Zombie" && p.aim.awayId == 2 && holder.Get()->entity.id == 2, "an enemy off the screen is not swapped for a nearer one");
		Hold(attack, holder, three, p);
		Check(p.aim.at && p.aim.at->entity.id == 2, "and is fought again when it returns");
		// Not read for a moment.
		Hold(attack, holder, {three[0]}, p);
		Check(p.aim.wait && !p.aim.at && p.aim.loss == Loss::None, "one look without it settles nothing");
		Hold(attack, holder, three, p);
		Check(p.aim.at && p.aim.at->entity.id == 2, "it is there in the next");
		Press(attack, holder, {Enemy(2, 45, "Zombie")}, p);
		Check(!p.aim.at && p.aim.away == "Zombie", "a press with only an enemy off the screen says so");
		Press(attack, holder, {three[0], Enemy(2, 45, "Zombie")}, p);
		Check(!p.aim.at && p.aim.away == "Zombie" && holder.Get()->entity.id == 2, "and with another on screen too: the one chosen is not swapped for it");
		Hold(attack, holder, {three[0], Enemy(2, 45, "Zombie")}, p);
		Check(!p.aim.at && p.aim.away == "Zombie", "nor while the key is held");
		Press(attack, holder, three, p);
		Check(p.aim.at && p.aim.at->entity.id == 2 && !p.aim.chosen, "back on screen it is the one attacked");
		auto took = With(three[1], Source::Fight);
		Press(attack, took, {three[0], Enemy(2, 45, "Zombie")}, p);
		Check(p.aim.at && p.aim.at->entity.id == 1 && p.aim.chosen, "one an attack took by itself gives way to the nearest, named");
	}
	{
		// What the words of a hold do: the answer to its press cuts in, the rest waits.
		FirstAnswer answer;
		Check(!answer.Take(), "nothing pressed, nothing to answer");
		answer.Pressed();
		Check(answer.Take() && !answer.Take(), "the first words answer the press, the next are news");
		answer.Pressed();
		answer.Acted();
		Check(!answer.Take(), "a press the game answered by a blow is answered: a death after it is news");
	}
	{
		// Which way out a cast that names its target must not be sent at (cast_service.cpp).
		const auto exit = [](EntityModel::Category category) { Entity way = Thing(Kind::Exit, 5, {110, 100}, "Way", ObjectUnit); way.category = category; return way; };
		Check(Warps(exit(EntityModel::Category::Portal)) && Warps(exit(EntityModel::Category::Exit)), "a portal and stairs take the player elsewhere");
		Check(!Warps(exit(EntityModel::Category::Waypoint)), "a waypoint opens its menu");
		Check(!Warps(Thing(Kind::Object, 5, {110, 100}, "Chest", ObjectUnit)) && !Warps(Enemy(5, 10)) && !Warps(Thing(Kind::Item, 5, {110, 100}, "Ring", ItemUnit)),
			"and nothing else does");
	}
	{
		// Death while held, by each setting.
		for (const bool nearest : {true, false}) {
			auto holder = With(three[1]);
			Attack attack;
			Pressed p;
			Press(attack, holder, three, p, nearest);
			Hold(attack, holder, {three[0], three[2]}, p, nearest, {2});
			Check(p.aim.loss == Loss::Dead && p.aim.lost == "Zombie", "the death is told either way");
			if (nearest) Check(p.aim.at && p.aim.at->entity.id == 1 && p.aim.chosen && !p.aim.stop && holder.Get()->entity.id == 1, "then the nearest is taken, to be named");
			else Check(!p.aim.at && p.aim.stop && !holder.Get(), "or the attack stops, with no target");
		}
		auto holder = With(three[1]);
		Attack attack;
		Pressed p;
		Press(attack, holder, three, p);
		Hold(attack, holder, {}, p, true, {2});
		Check(p.aim.loss == Loss::Dead && !p.aim.at && !p.aim.chosen, "the last one dead, nobody takes its place");
	}
	{
		// Missing close up, without a corpse: the third look settles it, or a key that acts on it.
		auto holder = With(three[0]);
		const std::vector<Entity> namesake{Enemy(8, 6)};
		holder.Observe(See(namesake));
		holder.Observe(See(namesake));
		Check(holder.Get()->loss == Loss::None, "two looks without it are not enough");
		holder.Observe(See(namesake));
		Check(holder.Get()->loss == Loss::Missing && holder.Get()->entity.id == 1, "the third tells it is gone; another of its name is not taken for it");
		Check(holder.Get()->namesake == 8, "but is noted for the log");
		Check(ForUse(holder.Get()) == Act::Lost, "the act key then says so");
		Check(Step(List(three), holder.Get(), 1) == 0, "and a step starts at the nearest");
		auto chest = With(Thing(Kind::Object, 40, {110, 100}, "Chest", ObjectUnit));
		chest.Observe(See(namesake, true));
		Check(chest.Get()->loss == Loss::Missing, "a key that acts on it settles it at once");
	}
	{
		// The same thing under a new id, and look-alikes that are not it.
		const auto shrine = Thing(Kind::Object, 28, {110, 100}, "Shrine", ObjectUnit);
		auto holder = With(shrine);
		const std::vector<Entity> reloaded{Thing(Kind::Object, 61, {110, 100}, "Shrine", ObjectUnit)};
		holder.Observe(See(reloaded));
		Check(holder.Get()->loss == Loss::None && holder.Get()->entity.id == 61, "an object loaded again under a new id is the same one");
		const auto one = Thing(Kind::Item, 5, {104, 100}, "Cap", ItemUnit), other = Thing(Kind::Item, 6, {104, 100}, "Cap", ItemUnit);
		auto item = With(one);
		const std::vector<Entity> nothing;
		auto reading = See(nothing, true);
		item.Observe(reading);
		Check(item.Get()->loss == Loss::None, "items that were not read are not gone");
		reading.items = {{one, other}};
		item.Observe(reading);
		reading.items = {{other}};
		item.Observe(reading);
		Check(item.Get()->loss == Loss::Missing && item.Get()->entity.id == 5, "of two items alike on one spot, the other is not the one chosen");
	}
	{
		// As the scanner lists a thing and as a plain look reads it.
		auto listed = Place(Kind::Npc, 150, {104, 100}, "Akara");
		listed.id = 150;
		auto holder = With(listed);
		const std::vector<Entity> plain{Thing(Kind::Npc, 77, {109, 100}, "Akara", MonsterUnit)};
		holder.Observe(See(plain, true));
		Check(holder.Get()->entity.id == 77 && holder.Get()->entity.unit == MonsterUnit && holder.Get()->entity.placeId == 150,
			"a townsperson known by place becomes the one standing there");
		Check(Same(holder.Get()->entity, listed) && Same(holder.Get()->entity, plain[0]), "and is the same to both");
		auto border = Place(Kind::Exit, 500, {130, 100}, "Cold Plains");
		auto exit = With(border);
		border.position = {150, 100};
		const std::vector<Entity> read{border};
		exit.Observe(See(read));
		Check(exit.Get()->entity.position.x == 130, "an area border stays at the crossing it was chosen at");
		for (int i = 0; i < 5; ++i) exit.Observe(See(plain, true));
		Check(exit.Get()->loss == Loss::None, "a place never goes missing");
	}
	{
		// Another level.
		auto holder = With(three[0]);
		holder.Enter(Session, 0);
		Check(holder.Get(), "a level not known yet changes nothing");
		holder.Enter(Session, Level + 1);
		Check(!holder.Get(), "a monster is left behind with its level");
		const auto friendly = Thing(Kind::Player, 300, {110, 100}, "Ann", PlayerUnit);
		auto player = With(friendly);
		player.Enter(Session, Level + 1);
		Check(player.Get() && player.Get()->entity.name == "Ann" && !player.Get()->placed, "a player is kept, whereabouts unknown");
		Check(ForUse(player.Get()) == Act::Nowhere, "and not walked to until found");
		const std::vector<Entity> there{Thing(Kind::Player, 300, {180, 100}, "Ann", Entity::NoUnit)};
		player.Observe(See(there));
		Check(player.Get()->placed && player.Get()->entity.position.x == 180 && ForUse(player.Get()) == Act::Walk, "read on the new level, she is");
		auto near = With(friendly);
		near.Observe(See(three, true));
		Check(near.Get()->loss == Loss::None && !near.Get()->placed, "a friend not where she was is not gone, only elsewhere");
		player.Enter(Session + 1, Level + 1);
		Check(!player.Get(), "another game clears a player too");
	}
	{
		// A walk keeps to what it set out for.
		const auto chest = Thing(Kind::Object, 40, {140, 100}, "Chest", ObjectUnit);
		auto holder = With(chest);
		Tracked order = *holder.Get();
		holder.Choose(three[0], Source::Step, 1500);
		const std::vector<Entity> world{three[0], three[1], chest};
		Observe(order, See(world, true));
		Check(order.entity.id == 40 && order.loss == Loss::None && holder.Get()->entity.id == 1, "browsing on the way does not turn a walk");
		const auto pad = Thing(Kind::Object, 70, {120, 100}, "Teleport pad", ObjectUnit);
		Check(ArrivalTakesOver(nullptr, chest, 1000), "a pad reached with nothing chosen is chosen");
		Check(!ArrivalTakesOver(With(chest).Get(), chest, 1000), "a pad on the way to the target is not: the target stays");
		Check(ArrivalTakesOver(With(three[0], Source::Step, 900).Get(), pad, 1000), "it takes over from a target the walk had nothing to do with");
		Check(!ArrivalTakesOver(With(three[0], Source::Step, 1500).Get(), pad, 1000), "but not from one chosen on the way");
		const auto stairs = Thing(Kind::Exit, 80, {120, 100}, "Stairs", 5);
		Check(ArrivalTakesOver(With(three[0], Source::Step, 900).Get(), stairs, 1000), "after a retreat the act key takes the way out, not back to the enemy fled from");
	}
	{
		// What the act key does with each kind of target.
		const auto act = [](Entity entity) { return ForUse(With(entity).Get()); };
		Check(ForUse(nullptr) == Act::Nearest, "with none, the nearest usable thing");
		Check(act(three[0]) == Act::Strike && !Usable(three[0]), "an enemy is struck, never used");
		const auto friendly = Thing(Kind::Player, 300, {110, 100}, "Ann", PlayerUnit);
		Check(act(friendly) == Act::Walk && !Usable(friendly), "a living player is walked to, never used");
		const auto corpse = Thing(Kind::Corpse, 301, {110, 100}, "Your corpse", PlayerUnit);
		Check(act(corpse) == Act::Use && Usable(corpse), "a player's corpse is taken");
		for (const auto kind : {Kind::Item, Kind::Object, Kind::Npc, Kind::Exit}) {
			const auto entity = Thing(kind, 9, {110, 100}, "It", kind == Kind::Item ? ItemUnit : ObjectUnit);
			Check(act(entity) == Act::Use && Usable(entity) && !DoneOnArrival(entity), "items, objects, townspeople and ways out are used");
		}
		const auto border = Place(Kind::Exit, 500, {130, 100}, "Cold Plains");
		Check(act(border) == Act::Walk && !Usable(border) && DoneOnArrival(border), "an area border is walked across");
		const auto room = Place(Kind::Room, 12, {130, 100}, "Unexplored area");
		Check(act(room) == Act::Walk && !Usable(room) && DoneOnArrival(room), "an unexplored area is walked to");
		auto doorway = Place(Kind::Object, 13, {130, 100}, "Doorway");
		doorway.doorway = doorway.mapLandmark = true;
		Check(act(doorway) == Act::Walk && !Usable(doorway) && DoneOnArrival(doorway), "a place on the map is walked to");
		const auto kept = Place(Kind::Object, 14, {130, 100}, "Stash");
		Check(act(kept) == Act::Use && !Usable(kept), "a thing not loaded yet is set out for, and not used until it is");
	}
	{
		// A kill quest's boss, listed as a place, becomes its unit.
		auto entry = Place(Kind::Object, 900, {110, 100}, "Radament");
		entry.questBoss = true;
		auto holder = With(entry);
		Check(ForUse(holder.Get()) == Act::Walk && !DoneOnArrival(entry), "before it is loaded it is walked to");
		auto boss = Enemy(55, 14, "Radament");
		boss.enemy.boss = true;
		const std::vector<Entity> things{Enemy(1, 10), boss};
		Attack attack;
		Pressed p;
		Press(attack, holder, things, p);
		Check(p.aim.at && p.aim.at->entity.id == 55 && !p.aim.chosen && holder.Get()->entity.id == 55, "the attack goes at the boss, not at a nearer monster");
	}
	{
		// The time after a kill, in which the act key means the next enemy.
		Holder holder;
		holder.Enter(Session, Level);
		Check(!holder.AfterKill(1000) && !holder.SayNone(), "there is none before a kill");
		holder.Died(1, 1000);
		Check(holder.AfterKill(1000) && holder.JustKilled(1000 + AfterKillGuardMs - 1) && !holder.JustKilled(1000 + AfterKillGuardMs), "a death opens it, guarded at first");
		Check(holder.SayNone() && !holder.SayNone(), "no enemies is said once for a kill");
		holder.Died(1, 3000);
		Check(!holder.JustKilled(3000) && !holder.SayNone(), "the same death reported again does not begin it anew");
		Check(holder.AfterKill(1000 + AfterKillMs - 1) && !holder.AfterKill(1000 + AfterKillMs), "it runs out");
		holder.Died(1, 20000);
		holder.Choose(three[1], Source::Step, 20100);
		Check(!holder.AfterKill(20100), "anything chosen ends it");
		holder.Died(3, 20200);
		Check(!holder.AfterKill(20200), "a death does not open it while something else lives as the target");
		holder.Died(2, 20300);
		Check(holder.AfterKill(20300), "the target's own death does");
		holder.Enter(Session, Level + 1);
		Check(!holder.AfterKill(20300), "another level ends it");
		holder.Died(4, 20400);
		holder.Enter(Session + 1, Level + 1);
		Check(!holder.AfterKill(20400), "and so does another game");
	}
	Passed();
	return 0;
}
