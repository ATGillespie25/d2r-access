#include "combat_service.h"

#include "async_log.h"
#include "auto_walk.h"
#include "battle/skill_cast.h"
#include "beacon.h"
#include "beacon_service.h"
#include "combat_target.h"
#include "current_target.h"
#include "equipment_census.h"
#include "generated/level_flags.h"
#include "generated/skill_attacks.h"
#include "keyboard_service.h"
#include "movement_service.h"
#include "native_entities.h"
#include "native_ground_items.h"
#include "native_hover.h"
#include "play_scene.h"
#include "screen_reader.h"
#include "speech_strings.h"
#include "target_service.h"
#include "teleport_aim.h"
#include "teleport_probe.h"
#include "vitals.h"
#include "weapon_swap.h"
#include "zone_transitions.h"

#include <windows.h>
#include <cstdio>
#include <optional>
#include <string>
#include <tuple>
#include <utility>
#include <vector>

namespace D2RAccess::CombatService {
namespace {
using EntityRadar::Entity;
using NativeActions::Hand;
using NativeActions::Unit;
using Play::Describe;
using Play::Distance;
using Play::Format;
using Play::Lifecycle;
using Play::Look;
using Play::ReadingOf;
using Play::SayAbsent;
using Play::Scene;
using Play::TargetNow;
using Radar::Position;

// Policy, not game constants. Distances are collision subtiles.
constexpr uint64_t StrikeMs = 250;    // how often a held fighting key strikes again
constexpr uint64_t GearMs = 1000;     // how often the weapon in hand is looked at
constexpr double MeleeReach = 3;      // a blow lands from this near
constexpr uint64_t BackMs = 1500;     // how long one fall back may take before the fight goes on
constexpr double RangedReach = 24;    // a shot or a spell is loosed from this near: see docs/keyboard-actions.md

const D2RL::PluginContext* g_context = nullptr;
Hand g_hand = Hand::Left;
AutoWalk::Walker g_walker; // walks up to the enemy fought
CurrentTarget::Attack g_attack;
bool g_attackBegins = false; // the fighting key went down, and its enemy is still to be settled
uint32_t g_fighting = 0;     // the enemy last fought: another one is walked up to afresh
CombatTarget::Settings g_targets;
uint64_t g_nextStrike = 0, g_nextGear = 0;
bool g_closing = false;    // a fight is walking up to its monster
bool g_backing = false;     // a ranged fight is falling back from one
bool g_struck = true;       // a blow was struck since the last fall back
Position g_backTo;
uint64_t g_backStart = 0, g_corneredLog = 0;
CombatTarget::Spacing g_spacing;
bool g_saidNone = false;    // "no enemies" was said for this hold
uint32_t g_saidOutOfReach = 0; // the monster last said to be out of reach
bool g_shooting = false;    // a bow or crossbow is in hand

// Whether the weapon in hand shoots, looked at once a second.
bool Shooting(const D2RL::PluginContext* context, uint64_t now) {
	if (now < g_nextGear) return g_shooting;
	g_nextGear = now + GearMs;
	std::vector<Vitals::Breakage::Item> worn;
	if (EquipmentCensus::Read(context, worn) != EquipmentCensus::Result::Read) return g_shooting;
	g_shooting = false;
	for (const auto& item : worn)
		if ((item.bodyLocation == WeaponSwap::RightHand || item.bodyLocation == WeaponSwap::LeftHand)
			&& Generated::ShootingWeapon(NativeGroundItems::ClassCode(item.classId))) g_shooting = true;
	return g_shooting;
}

Generated::SkillAttack KindOf(Hand hand) {
	const int skill = NativeActions::SelectedSkill(hand);
	// A skill that cannot be read is fought with as the plain Attack would be.
	return skill < 0 ? Generated::SkillAttack::Weapon : Generated::SkillAttackFor(skill);
}

CombatTarget::Reach ReachOf(const D2RL::PluginContext* context, Hand hand, uint64_t now) {
	const auto kind = KindOf(hand);
	const bool ranged = kind == Generated::SkillAttack::Ranged
		|| (kind == Generated::SkillAttack::Weapon && Shooting(context, now));
	return {ranged, ranged ? RangedReach : MeleeReach};
}

std::vector<CombatTarget::Candidate> Monsters(const Scene& scene) {
	auto ranked = CombatTarget::Rank(scene.world, scene.grid, scene.entities, g_targets);
	// As with a mouse: a monster off the screen cannot be clicked, so it is not fought.
	std::erase_if(ranked, [&](const CombatTarget::Candidate& monster) {
		return !CombatTarget::OnScreen(scene.world.player, monster.entity.position);
	});
	return ranked;
}
}

void StepTarget(const Lifecycle& state, int delta) {
	const auto& strings = Strings::Current();
	Scene scene;
	if (!Look(state, scene, false)) { ScreenReader::Speak(strings.targetNone, true); return; }
	const auto ranked = Monsters(scene);
	if (ranked.empty()) { ScreenReader::Speak(strings.targetNone, true); return; }
	std::vector<const Entity*> enemies;
	for (const auto& candidate : ranked) enemies.push_back(&candidate.entity);
	const auto* target = &ranked[CurrentTarget::Step(enemies, TargetService::Held().Get(), delta)];
	TargetService::Choose(target->entity, CurrentTarget::Source::Step, state.level);
	const auto& enemy = target->entity.enemy;
	char slots[3 * std::tuple_size_v<decltype(enemy.enchantments)> + 1]{};
	for (size_t i = 0; i < enemy.enchantments.size(); ++i)
		std::snprintf(slots + 3 * i, sizeof(slots) - 3 * i, "%s%02X", i ? " " : "", enemy.enchantments[i]);
	AsyncLog::InfoF(g_context, "[keyboard] target id=%u steps=%d sight=%u of %zu name=%s flags=%04X slots=%s plate=%s", target->entity.id,
		target->steps, target->sight ? 1u : 0u, ranked.size(), target->entity.name.c_str(), enemy.flags, slots, enemy.plate.c_str());
	ScreenReader::Speak(Describe(scene.world, target->entity, target->steps), true);
}

namespace {
// The id of the nearest usable corpse on screen, read afresh.
std::optional<uint32_t> NearestCorpse(const Lifecycle& state) {
	Scene scene;
	if (!Look(state, scene, false)) return std::nullopt;
	const auto usable = NativeEntities::LastUsableCorpses();
	const auto nearest = CombatTarget::NearestOnScreen(usable.player, usable.corpses);
	if (!nearest || usable.playerId != state.player) return std::nullopt;
	return usable.ids[*nearest];
}

// Aimed at the nearest usable corpse, as the pointer or the pad's aim would: the game casts nothing at a bare cell.
void CastOnCorpse(const Lifecycle& state, Hand hand, int skill) {
	if (const auto corpse = NearestCorpse(state)) {
		AsyncLog::InfoF(g_context, "[keyboard] skill %d on the corpse id=%u", skill, *corpse);
		(void)NativeActions::SkillOn(hand, Unit::Monster, *corpse);
		return;
	}
	AsyncLog::InfoF(g_context, "[keyboard] skill %d: no usable corpse on screen", skill);
	ScreenReader::Speak(Format(Strings::Current().usableCorpses, 0), true);
}

// What an attack's aim has to tell, in one phrase so no part cuts another off: the enemy lost,
// then the one taken in its place, or with `none` that there is none.
void SayAim(const CurrentTarget::Aim& aim, bool none) {
	const auto& strings = Strings::Current();
	std::string text = TargetService::LossText(aim.loss, aim.lost);
	const std::string next = aim.chosen ? aim.at->entity.name : !aim.away.empty() ? Format(strings.targetOutOfReach, aim.away.c_str())
		: none && !aim.at && !aim.stop ? strings.targetNone : "";
	if (!text.empty() && !next.empty()) text += ". ";
	text += next;
	if (!text.empty()) ScreenReader::Tell(text, {"fight", {0}});
}

// The enemy a cast just asked for goes at, by the rules of the attack keys (CurrentTarget::Attack).
std::optional<Entity> AimCast(const Lifecycle& state, int skill) {
	Scene scene;
	const bool needsEnemy = SkillCast::MissingEnemy(skill, false) == SkillCast::WithoutEnemy::Report;
	if (!Look(state, scene, false)) {
		if (needsEnemy) ScreenReader::Speak(Strings::Current().targetNone, false);
		return std::nullopt;
	}
	const auto ranked = Monsters(scene);
	const auto* target = TargetService::Held().Get();
	const auto aim = g_attack.Press(TargetService::Held(), ReadingOf(state, scene, target ? &target->entity : nullptr, true), ranked,
		TargetService::NearestAfterKill());
	TargetService::Log("cast");
	SayAim(aim, needsEnemy);
	return aim.at ? std::optional(aim.at->entity) : std::nullopt;
}
}

// A quick cast goes where the pointer is, and the pointer is parked: the game is given the enemy
// the pointer would be on.
bool AimQuickCast(int skill) {
	if (!KeyboardService::Playing() || !SkillCast::AimsAtMonster(skill)) return false;
	const Lifecycle state = KeyboardService::State();
	const auto enemy = AimCast(state, skill);
	return enemy && NativeHover::Hold(enemy->unit, enemy->id);
}

// The game's hover filter refuses a corpse, so that cast is sent as the skill's key sends it,
// the skill being in hand by now.
void QuickCastOnCorpse(int skill) {
	if (!KeyboardService::Playing() || !Generated::SkillTargetsCorpse(skill)) return;
	CastOnCorpse(KeyboardService::State(), NativeActions::SelectedSkill(Hand::Left) == skill ? Hand::Left : Hand::Right, skill);
}

namespace {
// Teleport goes toward the target: as far along the straight line to it as the skill
// reaches, on open ground (TeleportAim, docs/teleport.md). Walls between do not matter to it.
void CastTeleport(const Lifecycle& state, Hand hand) {
	const auto& strings = Strings::Current();
	Scene scene;
	if (!Look(state, scene, false, true)) { ScreenReader::Speak(strings.unavailable, true); return; }
	const auto* chosen = TargetNow(state, scene);
	if (!chosen) { ScreenReader::Speak(strings.teleportNothing, true); return; }
	if (SayAbsent(*chosen)) return;
	Entity target = chosen->entity;
	const auto& world = scene.world;
	// An area border is aimed at where it is crossed, as a walk heads for it (BorderOf).
	if (ZoneTransitions::Crosses(target)) (void)BeaconService::PlaceBorder(state.player, state.session, state.level, world, target);
	// Levels.txt Teleport: Duriel's Lair lets it only with nothing between (docs/teleport.md).
	const auto aim = TeleportAim::Toward(world, target.position, Generated::FindLevelFlags(state.level).teleport);
	const char* outcome = aim.outcome == TeleportAim::Outcome::Aim ? "aim" : aim.outcome == TeleportAim::Outcome::Close ? "close" : "no ground";
	AsyncLog::InfoF(g_context, "[teleport] toward %s at %.0f,%.0f from %.0f,%.0f: %s %.0f,%.0f (%+.0f,%+.0f), %.0f left of %.0f",
		target.name.c_str(), target.position.x, target.position.y, world.player.x, world.player.y, outcome, aim.aim.x, aim.aim.y,
		aim.aim.x - world.player.x, aim.aim.y - world.player.y, Distance(aim.aim, target.position), Distance(world.player, target.position));
	if (aim.outcome == TeleportAim::Outcome::Close) { ScreenReader::Speak(Format(strings.teleportClose, target.name.c_str()), true); return; }
	if (aim.outcome == TeleportAim::Outcome::NoGround) { ScreenReader::Speak(Format(strings.teleportNoGround, target.name.c_str()), true); return; }
	if (NativeActions::SkillAt(hand, aim.aim))
		TeleportProbe::Cast(world.player, aim.aim, "toward " + target.name);
}
}

void BeginFight(const D2RL::PluginContext* context, const Lifecycle& state, Hand hand, uint64_t now) {
	if (!MovementService::Ready()) return;
	const int skill = NativeActions::SelectedSkill(hand);
	if (skill == TeleportAim::Skill) {
		MovementService::End("teleport", true);
		CastTeleport(state, hand);
		return;
	}
	if (Generated::SkillTargetsCorpse(skill)) {
		MovementService::End("corpse skill", true);
		CastOnCorpse(state, hand, skill);
		return;
	}
	if (KindOf(hand) == Generated::SkillAttack::None) {
		// Not an attack: a cry, an armour, a summons. Used once. A self buff needs
		// neither terrain nor an enemy; the game owns town, mana and form rules.
		MovementService::End("one-shot skill", true);
		AsyncLog::InfoF(g_context, "[keyboard] skill %d is not an attack: used once", skill);
		if (Generated::SkillRequiresEnemy(skill)) {
			// Some non-attacks (Blood Oath) still need a hostile unit.
			if (const auto enemy = AimCast(state, skill)) (void)NativeActions::SkillOn(hand, static_cast<Unit>(enemy->unit), enemy->id);
		} else (void)NativeActions::SkillHere(hand);
		return;
	}
	MovementService::End("fight", false);
	g_hand = hand;
	MovementService::StartFight();
	g_walker.Start();
	g_closing = g_backing = false;
	g_attackBegins = true;
	g_fighting = 0;
	g_saidNone = false;
	g_saidOutOfReach = 0;
	g_struck = true;
	g_nextStrike = 0;
	const auto reach = ReachOf(context, hand, now);
	AsyncLog::InfoF(g_context, "[keyboard] fight: hand=%s skill=%d ranged=%u reach=%.0f", hand == Hand::Left ? "left" : "right",
		skill, reach.ranged ? 1u : 0u, reach.range);
}

void Fight(const D2RL::PluginContext* context, const Lifecycle& state, uint64_t now) {
	const auto& strings = Strings::Current();
	// Shift is the game's stand-still: polled here so it can change during a hold.
	const bool stationary = g_hand == Hand::Left && (GetAsyncKeyState(VK_SHIFT) & 0x8000) != 0;
	const auto missing = SkillCast::MissingEnemy(NativeActions::SelectedSkill(g_hand), stationary);
	const auto stand = [] { if (std::exchange(g_closing, false) | std::exchange(g_backing, false)) (void)NativeActions::Halt(); };
	auto untargeted = [&] {
		stand();
		if (missing == SkillCast::WithoutEnemy::Report) {
			if (!g_saidNone) ScreenReader::Speak(strings.targetNone, true);
			g_saidNone = true;
		} else if (now >= g_nextStrike) {
			g_nextStrike = now + StrikeMs;
			(void)NativeActions::SkillHere(g_hand);
			// Optional-target spells cast once; a stationary hold keeps striking.
			if (missing == SkillCast::WithoutEnemy::CastHere) MovementService::End("untargeted skill", false);
		}
	};
	Scene scene;
	if (!Look(state, scene, false)) {
		if (missing != SkillCast::WithoutEnemy::Report) untargeted();
		return;
	}
	const auto ranked = Monsters(scene);
	const auto* held = TargetService::Held().Get();
	const auto reading = ReadingOf(state, scene, held ? &held->entity : nullptr, false);
	const bool nearestNext = TargetService::NearestAfterKill();
	auto aim = std::exchange(g_attackBegins, false) ? g_attack.Press(TargetService::Held(), reading, ranked, nearestNext)
		: g_attack.Hold(TargetService::Held(), reading, ranked, nearestNext);
	TargetService::Log("fight");
	// Standing still, an enemy out of view leaves the spot to strike.
	if (stationary) { aim.away.clear(); aim.wait = false; }
	if (!aim.away.empty()) {
		// Kept, and struck again once it is back: said once.
		if (std::exchange(g_saidOutOfReach, aim.awayId) == aim.awayId) aim.away.clear();
		SayAim(aim, false);
		stand();
		return;
	}
	const bool alone = aim.loss != CurrentTarget::Loss::None && !aim.at && missing == SkillCast::WithoutEnemy::Report;
	SayAim(aim, alone);
	g_saidNone = g_saidNone || alone;
	if (aim.stop) { MovementService::End("its enemy is gone", g_closing || g_backing); return; }
	if (aim.wait) return;
	const auto* target = aim.at;
	if (!target) {
		untargeted();
		return;
	}
	g_saidNone = false;
	if (std::exchange(g_fighting, target->entity.id) != target->entity.id) g_walker.Start();
	if (stationary) {
		// Before chase and retreat; the stand-still command does not walk up either.
		stand();
		if (now >= g_nextStrike) {
			g_nextStrike = now + StrikeMs;
			(void)NativeActions::SkillOn(g_hand, static_cast<Unit>(target->entity.unit), target->entity.id, true);
		}
		return;
	}
	const auto reach = ReachOf(context, g_hand, now);
	if (reach.ranged && TargetService::KeepsDistance()) {
		// A ranged fight keeps its distance (Ctrl+S keep-distance): a shot, a fall back when a monster
		// closes, the next shot from there. The order is given again until the
		// character is free to move, since a shot under way cannot be broken off.
		if (g_backing) {
			if (Distance(scene.world.player, g_backTo) > 2 && now - g_backStart < BackMs) {
				MovementService::Order(state, scene.world, g_backTo, now);
				return;
			}
			g_backing = false;
		}
		std::vector<Position> threats;
		for (const auto& monster : ranked) threats.push_back(monster.entity.position);
		if (g_struck && CombatTarget::Closing(scene.world.player, threats, g_spacing)) {
			const double here = CombatTarget::Clearance(scene.world.player, threats);
			const auto ground = CombatTarget::FallBack(scene.world, scene.grid, threats, target->entity.position, reach.range, g_spacing);
			if (ground.found) {
				AsyncLog::InfoF(g_context, "[keyboard] fight: falling back to %.0f,%.0f, nearest monster %.1f -> %.1f",
					ground.cell.x, ground.cell.y, here, ground.clearance);
				g_backing = true;
				g_struck = g_closing = false;
				g_backTo = ground.cell;
				g_backStart = now;
				g_walker.Start();
				MovementService::Order(state, scene.world, g_backTo, now);
				return;
			}
			if (now - g_corneredLog >= 2000) {
				g_corneredLog = now;
				AsyncLog::InfoF(g_context, "[keyboard] fight: nowhere to fall back to with a monster at %.1f; standing", here);
			}
			// Asked again only after the next blow, not five times a second.
			g_struck = false;
		}
	}
	switch (CombatTarget::Decide(*target, reach)) {
	case CombatTarget::Move::Strike:
		if (g_closing) { g_closing = false; g_walker.Start(); }
		if (now >= g_nextStrike) {
			g_nextStrike = now + StrikeMs;
			g_struck = true;
			g_saidOutOfReach = 0;
			(void)NativeActions::SkillOn(g_hand, static_cast<Unit>(target->entity.unit), target->entity.id);
		}
		break;
	case CombatTarget::Move::Close: {
		Beacon::Settings settings;
		settings.arrivalDistance = reach.range;
		const auto route = Beacon::FindRoute(scene.world, target->entity.position, settings);
		AutoWalk::Settings closing;
		closing.headwayMs = 0; // a monster backing off keeps its distance: no stall of the walk
		const auto step = route.path.empty() ? AutoWalk::Step{AutoWalk::Event::Blocked, {}}
			: g_walker.Tick(scene.world, route.path, now, closing);
		if (step.event == AutoWalk::Event::Order) {
			g_closing = true;
			MovementService::Order(state, scene.world, step.order, now);
		} else if (step.event == AutoWalk::Event::Blocked && g_saidOutOfReach != target->entity.id) {
			g_saidOutOfReach = target->entity.id;
			ScreenReader::Tell(Format(strings.targetOutOfReach, target->entity.name.c_str()), {"fight", {0}});
			g_walker.Start();
		}
		break;
	}
	case CombatTarget::Move::Unreachable:
		if (g_saidOutOfReach != target->entity.id) {
			g_saidOutOfReach = target->entity.id;
			ScreenReader::Tell(Format(strings.targetOutOfReach, target->entity.name.c_str()), {"fight", {0}});
		}
		break;
	}
}

Hand FightingHand() { return g_hand; }

void Release() {
	// The key is up: the blow under way finishes, a walk toward the monster does not.
	MovementService::End("fighting key released", g_closing || g_backing);
}

void Register(const D2RL::PluginContext* context) { g_context = context; }

void Clear() noexcept { g_attack.Clear(); }

void Reset() {
	Clear();
	g_context = nullptr;
}
}
