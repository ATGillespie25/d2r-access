#include "cast_service.h"

#include "act_watch.h"
#include "border_crossing.h"
#include "kill_notice.h"
#include "known_ground_service.h"
#include "level_fixture.h"
#include "movement_service.h"
#include "native_entities.h"
#include "native_skill_bar.h"
#include "news_stand_in.h"
#include "play_scene.h"
#include "screen_reader.h"
#include "speech_strings.h"
#include "spoken_direction.h"
#include "teleport_aim.h"
#include "hop_watch.h"
#include "test_support.h"
#include "walk_orders.h"
#include "zone_transitions.h"

#include <algorithm>
#include <cmath>
#include <optional>
#include <string>
#include <utility>
#include <vector>

// Where a hop lands, with the ground the player does not know masked out of the world.
using namespace D2RAccess;
using namespace LevelFixture;
using EntityModel::Entity;
using NativeActions::Hand;
using CollisionWorld::Position;
using SkillAim::Aim;
using SkillAim::Go;

namespace {
constexpr int Leap = 132, Wilds = 2; // skills.txt; Levels.txt: the Blood Moor
constexpr int EdgeOfKnown = Left + RoomCells; // the rooms from here on are not known
const Position Start{Left + 20.0, Top + 20.0};

Position standing = Start;
CurrentTarget::Tracked target;
std::optional<Position> aimed;
std::string said;
int limits = 0;
bool limited = true, asLimitedAsAWalkBegun = true;
std::vector<Entity> enemies;
std::optional<std::pair<NativeActions::Unit, uint32_t>> on; // the unit the last cast went at
struct Watched { Entity entity; bool cast = false; };
struct Hopped { std::string name, still; Position from; };
std::optional<Hopped> hopped;   // the same of the last hop
std::optional<Watched> watched; // what the last cast's outcome is looked for on
int struck = 0;                 // enemies whose death is waited for
CurrentTarget::Holder chosen;   // the target, as far as a refusal asks whether there is one
int overtaken = 0;              // walks a cast has taken the place of
int cancelled = 0;              // outcomes of earlier orders given up
bool refuses = false;           // the game takes no order on a unit
}

namespace D2RAccess::KnownGroundService {
void Limit(const Play::Lifecycle&, CollisionWorld::World& world, const Play::Errand& errand) {
	++limits;
	asLimitedAsAWalkBegun = asLimitedAsAWalkBegun && errand.heading && errand.goal && errand.begins && !errand.retreat;
	if (!limited) return;
	for (auto& room : world.rooms)
		if (room.x >= EdgeOfKnown) std::fill(room.cells.begin(), room.cells.end(), CollisionWorld::Collision::Blank);
}
}
namespace D2RAccess::Play {
bool Look(const Lifecycle&, Scene& scene, bool, bool, const std::optional<Errand>& errand) {
	Check(!errand, "a hop looks at the world as it is: only its landing is limited");
	scene.world = Level{}.Loaded(standing, Down);
	for (auto& room : scene.world.rooms) room.nearPlayer = true;
	scene.entities = enemies;
	return scene.read = true;
}
const CurrentTarget::Tracked* TargetNow(const Lifecycle&, const Scene&) { return &target; }
bool SayAbsent(const CurrentTarget::Tracked&, bool) { return false; }
std::string NameOf(const Entity& entity) { return entity.name; }
void SayRefused(const Entity& entity) { said = Format(Strings::Current().outcomeRefused, entity.name.c_str()); }
}
namespace D2RAccess::BorderCrossing {
std::optional<LevelRoute::Area> Place(uint32_t, uint64_t, int, const CollisionWorld::World&, Entity&) { return std::nullopt; }
}
namespace D2RAccess::ZoneTransitions { bool Crosses(const Entity&) { return false; } }
namespace D2RAccess::MovementService {
bool Ready(FeatureReport::Group) { return true; }
Mode CurrentMode() { return Mode::Idle; }
void End(const char*, bool) {}
}
namespace D2RAccess::NativeActions {
bool SkillAt(Hand, Position cell) { aimed = cell; return true; }
bool SkillHere(Hand) { return true; }
bool SkillOn(Hand, Unit type, uint32_t id, bool) { on = {type, id}; return !refuses; }
}
namespace D2RAccess::NativeEntities { UsableCorpses LastUsableCorpses() { return {}; } }
namespace D2RAccess::NativeSkillBar { std::string SkillName(int) { return "Leap"; } }
namespace D2RAccess::ActWatch {
void Start(const Play::Lifecycle&, const Entity& entity, uint64_t, bool cast, int) { watched = {entity, cast}; }
void Cancel(const char*) noexcept { ++cancelled; }
void StartHop(const Play::Lifecycle&, std::string name, std::string still, Position from, uint64_t) { hopped = Hopped{name, still, from}; }
bool OwesHop() { return hopped.has_value(); }
}
namespace D2RAccess::WalkOrders { void Overtaken() noexcept { ++overtaken; } }
namespace D2RAccess::KillNotice {
void Struck(const Play::Lifecycle&, const Entity&, uint64_t) { ++struck; }
void SayNone() { said = Strings::Current().targetNone; }
}
namespace D2RAccess::TargetService { CurrentTarget::Holder& Held() { return chosen; } }
namespace D2RAccess::HopWatch { void Cast(Position, Position, std::string) {} }
namespace D2RAccess::SpokenDirection { const char* Of(Position, const Strings::Table&) { return "right"; } }
namespace D2RAccess::News { void Heard(Kind, const std::string& text) { said = text; } }
namespace D2RAccess::ScreenReader { void Speak(std::string_view text, bool) { said = text; } }

namespace {
bool Hop(int skill, const SkillAim::Aim& aim) {
	aimed.reset();
	said.clear();
	limits = 0;
	return CastService::Cast({true, 42, 1, 0, Wilds, 0, 0}, Hand::Right, skill, aim, true, 1000);
}
void Toward(Position at, EntityModel::Kind kind = EntityModel::Kind::Exit) {
	target = {};
	target.entity.id = 5;
	target.entity.kind = kind;
	target.entity.name = "Den of Evil";
	target.entity.position = at;
}

void TowardTheTarget() {
	Toward({Left + 180.0, Top + 20.0});
	for (const int skill : {TeleportAim::Skill, Leap}) {
		standing = {EdgeOfKnown - 10.0, Top + 20.0};
		Check(Hop(skill, {Go::Target}) && aimed && limits == 1, "a hop toward the target is given");
		Check(aimed->x < EdgeOfKnown && aimed->x > standing.x, "and lands short of the ground not known");
		// At the edge of what is known there is nowhere nearer.
		standing = {EdgeOfKnown - 2.0, Top + 20.0};
		Check(!Hop(skill, {Go::Target}) && !aimed, "no hop is given where all the ground nearer is unknown");
		Check(said == Play::Format(Strings::Current().teleportNoGround, "Den of Evil"), "and that is said");
	}
	Check(asLimitedAsAWalkBegun, "it is limited as a walk to the target that sets out");
	limited = false;
	Check(Hop(TeleportAim::Skill, {Go::Target}) && aimed && aimed->x > EdgeOfKnown, "where walks are free, so is the hop");
	limited = true;
}

void NotLimited() {
	standing = {EdgeOfKnown - 10.0, Top + 20.0};
	Check(Hop(TeleportAim::Skill, {Go::Way, {1, 0}}) && aimed && aimed->x > EdgeOfKnown && limits == 0, "a hop the way of an arrow or of S goes where walking that way would");
	Toward({Left + 180.0, Top + 20.0}, EntityModel::Kind::Player);
	Check(Hop(TeleportAim::Skill, {Go::Target}) && aimed && aimed->x > EdgeOfKnown && limits == 0, "a friend is hopped to over any ground");
}

double Clear(Position at) {
	double least = 1e9;
	for (const auto& enemy : enemies) least = std::min(least, std::hypot(enemy.position.x - at.x, enemy.position.y - at.y));
	return least;
}

// Both rules of a landing at once: clear of the enemies for S, on known ground toward a target.
void AmongEnemies() {
	standing = {EdgeOfKnown - 10.0, Top + 20.0};
	const Aim away{.go = Go::Way, .way = {1, 0}, .away = true};
	enemies.clear();
	Check(Hop(TeleportAim::Skill, away) && aimed, "with nobody ahead");
	const Position farthest = *aimed;
	Entity pack;
	pack.kind = EntityModel::Kind::Enemy;
	pack.position = farthest;
	enemies = {pack};
	Check(Hop(TeleportAim::Skill, away) && aimed && Clear(*aimed) >= SkillAim::FoeNear, "a hop away lands clear of a pack where it would have landed");
	Check(aimed->x > EdgeOfKnown && limits == 0, "over ground not known, which holds nobody back who runs");
	Check(Hop(TeleportAim::Skill, {Go::Way, {1, 0}}) && aimed && aimed->x == farthest.x, "an arrow's hop goes where it points");

	Toward({Left + 180.0, Top + 20.0});
	Check(Hop(TeleportAim::Skill, {Go::Target}) && aimed && aimed->x < EdgeOfKnown && limits == 1, "toward the target the landing is on known ground, enemies or none");
	const Position known = *aimed;
	enemies[0].position = {known.x + 3, known.y};
	Check(Hop(TeleportAim::Skill, {Go::Target}) && aimed && aimed->x == known.x && aimed->y == known.y, "and one the player asked for goes at the enemies too");

	// What cannot follow nor shoot is nobody to keep clear of.
	enemies[0].position = farthest;
	enemies[0].immobile = true;
	Check(Hop(TeleportAim::Skill, away) && aimed && aimed->x == farthest.x, "a barricade is no enemy to it");
	enemies[0].enemy.ranged = true;
	Check(Hop(TeleportAim::Skill, away) && aimed && Clear(*aimed) >= SkillAim::FoeNear, "a tower that shoots is");
	enemies.clear();
}

// Telekinesis and its like go at the target itself.
void OnTheTarget() {
	constexpr int Telekinesis = 43;
	Toward({Left + 24.0, Top + 20.0}, EntityModel::Kind::Item);
	target.entity.unit = 4;
	on.reset();
	Check(Hop(Telekinesis, {.go = Go::Unit, .inPlace = true}) && on && on->first == NativeActions::Unit::Item && on->second == 5, "the skill is used on the item chosen");
	// At a way out it would be taken past the guard against a second one, which can close the game.
	for (const auto category : {EntityModel::Category::Portal, EntityModel::Category::Exit, EntityModel::Category::Waypoint}) {
		const bool takes = category != EntityModel::Category::Waypoint;
		target.entity.kind = EntityModel::Kind::Exit;
		target.entity.category = category;
		target.entity.unit = 2;
		on.reset();
		Check(Hop(Telekinesis, {Go::Unit}) != takes && on.has_value() != takes, "it is not used on a portal or stairs, and is on a waypoint");
		Check(said == (takes ? Play::Format(Strings::Current().outcomeRefused, "Den of Evil") : ""), "and the player hears that");
	}
	Toward({Left + 24.0, Top + 20.0}, EntityModel::Kind::Item);
	target.entity.unit = 4;
	refuses = true;
	Check(!Hop(Telekinesis, {Go::Unit}) && said == Play::Format(Strings::Current().outcomeRefused, "Den of Evil"), "an order the game takes not is refused by the thing's name");
	refuses = false;
	// What came of it shows on the thing itself, for the skills that do to it what F would.
	constexpr int IronGolem = 90;
	Toward({Left + 24.0, Top + 20.0}, EntityModel::Kind::Item);
	target.entity.unit = 4;
	Check(Hop(Telekinesis, {Go::Unit}) && watched && watched->entity.id == 5 && watched->cast && !struck, "the item is watched, to be picked up or refused by its name");
	Check(Hop(IronGolem, {Go::Unit}) && watched && watched->entity.id != 5 && !watched->cast, "of a golem only the cast is known");
	target.entity.kind = EntityModel::Kind::Enemy;
	target.entity.unit = 1;
	Check(Hop(Telekinesis, {Go::Unit}) && watched->entity.id == 5 && struck == 1, "an enemy's death by it is told too");
	target.entity.unit = Entity::NoUnit;
	on.reset();
	Check(!Hop(Telekinesis, {Go::Unit}) && !on && said == Play::Format(Strings::Current().targetOutOfReach, "Den of Evil"), "a place has nothing to use it on, and that is said");
	Check(!Hop(Telekinesis, {Go::NoTarget}) && said == Strings::Current().targetMissing, "nor has no target");
	const std::string refused = Play::Format(Strings::Current().outcomeRefused, "Leap");
	Check(!Hop(3, {Go::NoTarget}) && said == refused, "Unsummon can do nothing with whatever might be chosen");
	Entity enemy;
	enemy.kind = EntityModel::Kind::Enemy;
	chosen.Choose(enemy, CurrentTarget::Source::Step, 1000);
	Check(!Hop(IronGolem, {Go::NoTarget}) && said == refused, "nor a golem's skill with an enemy chosen");
	chosen.Clear();
	Check(!Hop(IronGolem, {Go::NoTarget}) && said == Strings::Current().targetMissing, "with nothing chosen, choosing an item would help");
	Check(!Hop(TeleportAim::Skill, {Go::NoFoes}) && said == Strings::Current().targetNone, "with nothing to get away from no hop is given");
}
}

// A held key's repeats must not hush what became of its first cast.
void Repeats() {
	constexpr int Telekinesis = 43;
	const Play::Lifecycle play{true, 42, 1, 0, Wilds, 0, 0};
	Toward({Left + 24.0, Top + 20.0}, EntityModel::Kind::Enemy);
	target.entity.unit = 1;
	watched.reset();
	cancelled = overtaken = 0;
	Check(CastService::Cast(play, Hand::Right, Telekinesis, {Go::Unit}, true, 1000) && cancelled == 1 && watched, "a cast takes the place of the order before it");
	watched.reset();
	Check(CastService::Cast(play, Hand::Right, Telekinesis, {Go::Unit}, false, 1500) && cancelled == 1 && !watched, "its repeat leaves the first one's outcome to come");
	Check(overtaken == 2, "each has the character from the walk before it");

	// What came of a hop is seen by where the player is, and by nothing else.
	standing = {EdgeOfKnown - 10.0, Top + 20.0};
	watched.reset();
	hopped.reset();
	cancelled = 0;
	for (const int skill : {TeleportAim::Skill, Leap}) {
		Check(CastService::Cast(play, Hand::Right, skill, {Go::Way, {1, 0}}, true, 2000) && hopped && !watched, "a hop has one outcome, and is not looked for as a cast too");
		Check(hopped->from.x == standing.x && hopped->still == (skill == Leap ? Play::Format(Strings::Current().outcomeRefused, "Leap") : Strings::Current().teleportStill),
			"with its own words when it moves nobody");
	}
	Check(cancelled == 1, "the first gives up the order before it, the second not the hop before it");
	Check(CastService::Cast(play, Hand::Right, Telekinesis, {Go::Unit}, true, 2500) && cancelled == 2, "another cast does");
}

int main() {
	TowardTheTarget();
	NotLimited();
	AmongEnemies();
	OnTheTarget();
	Repeats();
	Passed();
	return 0;
}
