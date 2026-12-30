#include "cast_service.h"

#include "act_watch.h"
#include "async_log.h"
#include "border_crossing.h"
#include "combat_target.h"
#include "generated/level_flags.h"
#include "kill_notice.h"
#include "known_ground_service.h"
#include "movement_service.h"
#include "native_entities.h"
#include "native_skill_bar.h"
#include "news.h"
#include "play_scene.h"
#include "screen_reader.h"
#include "speech_strings.h"
#include "target_service.h"
#include "spoken_direction.h"
#include "teleport_aim.h"
#include "hop_watch.h"
#include "walk_orders.h"
#include "zone_transitions.h"

#include <optional>
#include <string>
#include <vector>

namespace D2RAccess::CastService {
namespace {
using EntityModel::Entity;
using NativeActions::Hand;
using NativeActions::Unit;
using Play::Distance;
using Play::Format;
using Play::Look;
using Play::Scene;
using CollisionWorld::Position;

const D2RL::PluginContext* g_context = nullptr;

std::optional<uint32_t> NearestCorpse(const Lifecycle& state) {
	Scene scene;
	if (!Look(state, scene, false)) return std::nullopt;
	const auto usable = NativeEntities::LastUsableCorpses();
	const auto nearest = CombatTarget::NearestOnScreen(usable.player, usable.corpses);
	if (!nearest || usable.playerId != state.player) return std::nullopt;
	return usable.ids[*nearest];
}

// `name`: what it was at, or the skill's where it was at nothing.
bool NotTaken(const std::string& name) {
	ScreenReader::Speak(Format(Strings::Current().outcomeRefused, name.c_str()), true);
	return false;
}

// A cast that names nobody is watched for by the character's own motion, and refused by the skill's name.
void WatchCast(const Lifecycle& state, int skill, uint64_t now) {
	Entity itself;
	itself.kind = EntityModel::Kind::Enemy; // watched as a blow is (ActOutcome::Kind::Strike)
	itself.name = NativeSkillBar::SkillName(skill);
	ActWatch::Start(state, itself, now);
}

// The enemies a hop away must not land beside, off the screen too. What cannot come after the player nor shoot is none.
std::vector<Position> FoesOf(const Scene& scene) {
	std::vector<Position> foes;
	for (const auto& entity : scene.entities)
		if (entity.kind == EntityModel::Kind::Enemy && (!entity.immobile || entity.enemy.ranged)) foes.push_back(entity.position);
	return foes;
}

// As far that way, or toward the target, as the skill reaches, on ground the player can stand on
// (docs/teleport.md), and toward a target, as a walk to it, on ground they know. `away`: clear of the enemies, on any
// ground. What came of it is ActWatch's to say.
bool Hop(const Lifecycle& state, Hand hand, int skill, const std::optional<Position>& way, bool away, uint64_t now) {
	const auto& strings = Strings::Current();
	Scene scene;
	if (!Look(state, scene, false, true)) { ScreenReader::Speak(strings.worldUnread, true); return false; }
	auto& world = scene.world;
	Entity target;
	if (way) {
		target.name = SpokenDirection::Of(*way, strings);
		target.position = {world.player.x + way->x * TeleportAim::AxisReach, world.player.y + way->y * TeleportAim::AxisReach};
	} else {
		const auto* chosen = Play::TargetNow(state, scene);
		if (!chosen) { ScreenReader::Speak(strings.targetMissing, true); return false; }
		if (Play::SayAbsent(*chosen)) return false;
		target = chosen->entity;
		// An area border is aimed at where it is crossed, as a walk heads for it (BorderOf).
		if (ZoneTransitions::Crosses(target)) (void)BorderCrossing::Place(state.player, state.session, state.level, world, target);
		// Judged by itself, as a walk that sets out: an earlier walk that went free is not this hop's.
		if (target.kind != EntityModel::Kind::Player) KnownGroundService::Limit(state, world, Play::Errand{&target, &target, false, true});
	}
	using TeleportAim::Outcome;
	TeleportAim::Result aim;
	if (away) {
		if (const auto spot = SkillAim::Escape(world, skill, *way, FoesOf(scene), Generated::FindLevelFlags(state.level).teleport)) aim = {Outcome::Aim, *spot};
	} else if (skill == TeleportAim::Skill) {
		// Levels.txt Teleport: Duriel's Lair lets it only with nothing between (docs/teleport.md).
		aim = TeleportAim::Toward(world, target.position, Generated::FindLevelFlags(state.level).teleport);
	} else if (Distance(world.player, target.position) < TeleportAim::MinHop) {
		aim.outcome = Outcome::Close;
	} else if (const auto spot = SkillAim::Spot(world, target.position, SkillAim::SpotReach, SkillFacts::StrikesOnTheMove(skill))) {
		aim.outcome = Outcome::Aim;
		aim.aim = *spot;
	} else {
		aim.outcome = Outcome::NoGround;
	}
	const char* outcome = aim.outcome == Outcome::Aim ? "aim" : aim.outcome == Outcome::Close ? "close" : "no ground";
	AsyncLog::InfoF(g_context, "[teleport] skill %d toward %s at %.0f,%.0f from %.0f,%.0f: %s %.0f,%.0f (%+.0f,%+.0f), %.0f left of %.0f", skill,
		target.name.c_str(), target.position.x, target.position.y, world.player.x, world.player.y, outcome, aim.aim.x, aim.aim.y,
		aim.aim.x - world.player.x, aim.aim.y - world.player.y, Distance(aim.aim, target.position), Distance(world.player, target.position));
	const std::string name = way ? target.name : Play::NameOf(target);
	if (aim.outcome == Outcome::Close) { ScreenReader::Speak(Format(strings.teleportClose, name.c_str()), true); return false; }
	if (aim.outcome == Outcome::NoGround) {
		ScreenReader::Speak(Format(way ? strings.walkBlocked : strings.teleportNoGround, name.c_str()), true);
		return false;
	}
	if (!NativeActions::SkillAt(hand, aim.aim)) return NotTaken(way ? NativeSkillBar::SkillName(skill) : name);
	HopWatch::Cast(world.player, aim.aim, "toward " + target.name);
	const std::string cast = NativeSkillBar::SkillName(skill);
	ActWatch::StartHop(state, cast, skill == TeleportAim::Skill ? strings.teleportStill : Format(strings.outcomeRefused, cast.c_str()), world.player, now);
	return true;
}
}

bool OnCorpse(const Lifecycle& state, Hand hand, int skill) {
	if (const auto corpse = NearestCorpse(state)) {
		AsyncLog::InfoF(g_context, "[keyboard] skill %d on the corpse id=%u", skill, *corpse);
		return NativeActions::SkillOn(hand, Unit::Monster, *corpse) || NotTaken(NativeSkillBar::SkillName(skill));
	}
	AsyncLog::InfoF(g_context, "[keyboard] skill %d: no usable corpse on screen", skill);
	ScreenReader::Speak(Format(Strings::Current().usableCorpses, 0), true);
	return false;
}

namespace {
// On the current target itself, whatever it is; the game judges whether the skill can do anything with it.
bool OnTarget(const Lifecycle& state, Hand hand, int skill, bool inPlace, bool first, uint64_t now) {
	const auto& strings = Strings::Current();
	Scene scene;
	if (!Look(state, scene, false, true)) { ScreenReader::Speak(strings.worldUnread, true); return false; }
	const auto* chosen = Play::TargetNow(state, scene);
	if (!chosen) { ScreenReader::Speak(strings.targetMissing, true); return false; }
	if (Play::SayAbsent(*chosen)) return false;
	const Entity& target = chosen->entity;
	AsyncLog::InfoF(g_context, "[keyboard] skill %d on the target: unit=%u id=%u in_place=%u name=%s", skill, target.unit, target.id, inPlace ? 1u : 0u, target.name.c_str());
	if (target.unit == Entity::NoUnit) {
		// A place, or a player too far off to be loaded: there is nothing there to cast at.
		ScreenReader::Speak(Format(strings.targetOutOfReach, Play::NameOf(target).c_str()), true);
		return false;
	}
	if (CurrentTarget::Warps(target)) {
		// Telekinesis would take it, past MovementService's guard against a second way out at once, which can close the game.
		AsyncLog::InfoF(g_context, "[keyboard] skill %d not cast at a way out: F takes it", skill);
		Play::SayRefused(target);
		return false;
	}
	if (!NativeActions::SkillOn(hand, static_cast<Unit>(target.unit), target.id, inPlace)) return NotTaken(Play::NameOf(target));
	// Telekinesis does to a thing what F would, so the thing shows what came of it. Of the others only the cast is known.
	const bool does = SkillFacts::NeedsOf(skill) == SkillFacts::Needs::Target && target.kind != EntityModel::Kind::Player;
	if (does && target.kind == EntityModel::Kind::Enemy) KillNotice::Struck(state, target, now);
	if (first && does) ActWatch::Start(state, target, now, true);
	else if (first) WatchCast(state, skill, now);
	return true;
}
}

bool Cast(const Lifecycle& state, Hand hand, int skill, const SkillAim::Aim& aim, bool first, uint64_t now) {
	using SkillAim::Go;
	if (aim.go == Go::Fight) return false;
	if (aim.go == Go::NoFoes) {
		KillNotice::SayNone();
		return false;
	}
	if (aim.go == Go::NoTarget) {
		// "No target" only where choosing something would help.
		if (SkillFacts::NeedsOf(skill) == SkillFacts::Needs::Own || TargetService::Held().Get())
			ScreenReader::Speak(Format(Strings::Current().outcomeRefused, NativeSkillBar::SkillName(skill).c_str()), true);
		else ScreenReader::Speak(Strings::Current().targetMissing, true);
		return false;
	}
	if (!MovementService::Ready(FeatureReport::Group::Fighting)) return false;
	News::Fought();
	// A repeat ends no outcome: that of the first may still be owed.
	// Nor does a hop that of one before it, which StartHop judges together with it.
	const bool hops = aim.go == Go::Way || aim.go == Go::Target;
	if (first && !(hops && ActWatch::OwesHop())) ActWatch::Cancel("replaced");
	if (first || MovementService::CurrentMode() != MovementService::Mode::Idle) MovementService::End("a cast", true);
	bool given = false, watched = false; // `watched`: what comes of it is waited for by the way it was given
	switch (aim.go) {
	case Go::Way:    given = watched = Hop(state, hand, skill, aim.way, aim.away, now); break;
	case Go::Target: given = watched = Hop(state, hand, skill, std::nullopt, false, now); break;
	case Go::Corpse: given = OnCorpse(state, hand, skill); break;
	case Go::Unit:   given = watched = OnTarget(state, hand, skill, aim.inPlace, first, now); break;
	default:
		// Not an attack: a cry, an armour, a summons. It needs neither terrain nor an enemy; the game
		// owns town, mana and form rules.
		AsyncLog::InfoF(g_context, "[keyboard] skill %d is not an attack: used once", skill);
		given = NativeActions::SkillHere(hand) || NotTaken(NativeSkillBar::SkillName(skill));
		break;
	}
	if (given) WalkOrders::Overtaken();
	if (given && first && !watched) WatchCast(state, skill, now);
	return given;
}

void Register(const D2RL::PluginContext* context) { g_context = context; }
}
