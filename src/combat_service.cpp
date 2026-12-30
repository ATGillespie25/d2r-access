#include "combat_service.h"

#include "act_watch.h"
#include "async_log.h"
#include "attack_reach.h"
#include "battle/skill_cast.h"
#include "body_state.h"
#include "cast_service.h"
#include "combat_target.h"
#include "current_target.h"
#include "first_answer.h"
#include "game_session.h"
#include "generated/skill_attacks.h"
#include "keyboard_service.h"
#include "kill_notice.h"
#include "movement_service.h"
#include "native_attack.h"
#include "native_entities.h"
#include "native_hover.h"
#include "play_scene.h"
#include "screen_reader.h"
#include "skill_aim.h"
#include "skill_facts.h"
#include "skill_press.h"
#include "speech_strings.h"
#include "target_service.h"
#include "walk_leg.h"
#include "walk_orders.h"

#include <windows.h>
#include <algorithm>
#include <cstdio>
#include <optional>
#include <string>
#include <tuple>
#include <utility>
#include <vector>

namespace D2RAccess::CombatService {
namespace {
using EntityModel::Entity;
using NativeActions::Hand;
using NativeActions::Unit;
using Play::Distance;
using Play::Format;
using Play::Lifecycle;
using Play::Look;
using Play::Monsters;
using Play::ReadingOf;
using Play::Scene;
using CollisionWorld::Position;
using WalkOrders::By;

// Policy, not game constants. A GUESS each, never measured, unless its line says otherwise. Distances are collision subtiles.
constexpr uint64_t GearMs = 1000;     // how often the weapon in hand is looked at
constexpr double MeleeReach = 3;      // READ: any weapon and a bare hand reach that far (0x348650, docs/entity-cues.md). Walked up to for a blow, and struck from while the weapon can't be read
constexpr uint64_t BackMs = 1500;     // how long one fall back may take before the fight goes on
constexpr double RangedReach = 24;    // a shot or a spell is loosed from this near; what the game does from farther off is not measured
constexpr uint64_t OutcomeMs = 1500;  // no longer than an outcome with a name takes to say
constexpr uint64_t UnseenMs = 1000;   // a tap or a hold waits this long for a look at the world, and says then that there is none

const D2RL::PluginContext* g_context = nullptr;
Hand g_hand = Hand::Left;
CurrentTarget::Attack g_attack;
bool g_attackBegins = false; // the fighting key went down, and its enemy is still to be settled
uint32_t g_fighting = 0;     // the enemy last fought: another one is walked up to afresh
uint64_t g_nextGear = 0;
bool g_waits = false;      // Waits()
bool g_backing = false;     // a ranged fight is falling back from a monster, not walking up to it
bool g_struck = false;      // a blow was struck since the last fall back
Position g_backTo;
uint64_t g_backStart = 0, g_corneredLog = 0;
CombatTarget::Spacing g_spacing;
FirstAnswer g_answer;       // whether this hold's press was answered
bool g_saidNone = false;    // "no enemies" was said for this hold
Manner g_manner;
uint64_t g_begun = 0, g_strikes = 0;
bool g_released = false;    // the key is up, and the one strike it is owed has no enemy yet
bool g_firstStruck = false; // this hold has struck
std::optional<Entity> g_meant; // the enemy this hold goes at
bool g_named = false;       // and its name was said
uint32_t g_saidOutOfReach = 0; // the monster last said to be out of reach
bool g_shooting = false;    // a bow or crossbow is in hand
std::optional<int> g_melee; // CombatTarget::Reach::melee, with the weapon in hand
// One blow, while it is on its way: the act key's `own` one, or that of a skill key only tapped.
// `seen`: the enemy has been in view; until then MovementService walks there, and no clock runs.
struct Blow { CurrentTarget::Tracked at; bool inPlace = false, own = false, named = false, seen = true; uint64_t since = 0; };
std::optional<Blow> g_blow;
uint64_t g_unseenSince = 0; // the world cannot be read since then; 0 while it can
bool g_saidUnseen = false;  // and this hold said so

// After a look that failed: whether they have for so long that the player is told.
bool Unseen(uint64_t now) {
	if (!g_unseenSince) g_unseenSince = now;
	return now - g_unseenSince >= UnseenMs;
}

// The weapon in hand, looked at once a second. What can't be read stays as it was.
void LookAtGear(const D2RL::PluginContext* context, uint64_t now) {
	if (now < g_nextGear) return;
	g_nextGear = now + GearMs;
	const auto loadout = NativeAttack::ReadLoadout(context);
	if (!loadout || !loadout->handsRead) return;
	g_shooting = loadout->missileWeapon;
	const int melee = AttackReach::MeleeRange(*loadout, NativeEntities::LastPlayerClass());
	if (g_melee != melee) AsyncLog::InfoF(context, "[keyboard] fight: melee range %d", melee);
	g_melee = melee;
}

Generated::SkillAttack KindOf(Hand hand) {
	const int skill = NativeActions::SelectedSkill(hand);
	// A skill that cannot be read is fought with as the plain Attack would be.
	return skill < 0 ? Generated::SkillAttack::Weapon : Generated::SkillAttackFor(skill);
}

CombatTarget::Reach ReachOf(const D2RL::PluginContext* context, Hand hand, uint64_t now) {
	LookAtGear(context, now);
	const auto kind = KindOf(hand);
	// What fights without being an attack, a curse or a wall of fire, is cast from afar.
	const bool ranged = kind == Generated::SkillAttack::Ranged || kind == Generated::SkillAttack::None
		|| (kind == Generated::SkillAttack::Weapon && g_shooting);
	return {ranged, ranged ? RangedReach : MeleeReach, g_melee};
}

// Whether an order to act given now would be lost.
bool BodyBusy() { return BodyState::Busy(BodyState::Now().body); }

// The hand's skill at an enemy, or on the ground it stands on. Whether the game was given it.
bool Send(const Lifecycle& state, Hand hand, const Entity& enemy, bool inPlace, uint64_t now) {
	const bool sent = SkillFacts::OnGround(NativeActions::SelectedSkill(hand)) ? NativeActions::SkillAt(hand, enemy.position)
		: NativeActions::SkillOn(hand, static_cast<Unit>(enemy.unit), enemy.id, inPlace);
	if (!sent) return false;
	WalkOrders::Overtaken();
	++g_strikes;
	KillNotice::Struck(state, enemy, now);
	return true;
}

// A skill that is no blow, cast by a key that fights. It counts as one all the same.
void CastOnce(const Lifecycle& state, int skill, const SkillAim::Aim& aim, uint64_t now) {
	if (CastService::Cast(state, g_hand, skill, aim, true, now)) ++g_strikes;
}

// A look for a fight. The rooms round the player's hold what is on screen, except where the rooms are
// small: the enemy meant is looked for on the whole level before it is said to be gone.
bool LookFor(const Lifecycle& state, Scene& scene, const Entity* meant) {
	if (!Look(state, scene, false)) return false;
	if (!meant || meant->kind != EntityModel::Kind::Enemy || !scene.read) return true;
	if (std::ranges::any_of(scene.entities, [&](const Entity& entity) { return CurrentTarget::Same(entity, *meant); })
		|| std::ranges::find(scene.dead, meant->id) != scene.dead.end()) return true;
	return Look(state, scene, false, true);
}

// What a hold says: the answer to its press cuts in, news after that waits its turn. The death of the last enemy, told a
// moment ago as news (KillNotice), is not cut off by the name of the next.
constexpr const char* FightNews = KillNotice::Kind;
void SayOfHold(const std::string& text) {
	if (text.empty()) return;
	if (g_answer.Take()) ScreenReader::SpeakOver(text, FightNews);
	else ScreenReader::Tell(text, {FightNews, {0}});
}

// What an attack's aim has to tell, in one phrase so no part cuts another off: the enemy lost,
// then the one taken in its place, or with `none` that there is none. A death alone is KillNotice's to say, and one it
// has told already is not told again. While the key is held the next enemy's name tells of the death by itself.
std::string TextOf(const CurrentTarget::Aim& aim, bool none, bool pressed, Position player) {
	const auto& strings = Strings::Current();
	std::string next;
	if (aim.chosen) {
		const Entity& enemy = aim.at->entity;
		const bool alike = aim.loss == CurrentTarget::Loss::Dead && !pressed && enemy.name == aim.lost;
		next = Play::Toward(enemy, player, alike ? std::string(strings.targetNext) : Play::NameOf(enemy));
	} else if (!aim.away.empty()) next = Format(strings.targetOutOfReach, aim.away.c_str());
	else if (none && !aim.at && !aim.stop) next = strings.targetNone;
	std::string text;
	if (aim.loss == CurrentTarget::Loss::Dead) {
		if (next.empty()) KillNotice::Died(aim.lostId, aim.lost, pressed ? KillNotice::By::Key : KillNotice::By::Itself);
		// A press that found it dead: told as news here, and said after the name (SpeakOver).
		else if (aim.chosen && pressed) KillNotice::Died(aim.lostId, aim.lost, KillNotice::By::Itself);
		else if (KillNotice::Claim(aim.lostId, aim.lost, false) && !aim.chosen) text = TargetService::LossText(aim.loss, aim.lost);
	} else if (aim.loss != CurrentTarget::Loss::None) {
		if (pressed || !KillNotice::Told(aim.lostId)) text = TargetService::LossText(aim.loss, aim.lost);
		KillNotice::Said(aim.lostId);
	}
	if (!text.empty() && !next.empty()) text += ". ";
	return text + next;
}

}

// A quick cast goes where the pointer is, and the pointer is parked: the game is given the enemy
// the pointer would be on, by the rules of the attack keys, and with none it is given no cast.
NativeSkillHotkeys::QuickAim AimQuickCast(int skill) {
	using NativeSkillHotkeys::QuickAim;
	if (!KeyboardService::Playing() || !SkillCast::AimsAtMonster(skill)) return QuickAim::Leave;
	const Lifecycle state = GameSession::Now();
	Scene scene;
	const auto* target = TargetService::Held().Get();
	// A world that cannot be read says nothing about enemies.
	if (!LookFor(state, scene, target ? &target->entity : nullptr) || !scene.read) return QuickAim::Leave;
	const auto ranked = Monsters(scene);
	const auto aim = g_attack.Press(TargetService::Held(), ReadingOf(state, scene, target ? &target->entity : nullptr, true), ranked,
		TargetService::NearestAfterKill());
	TargetService::Log("cast");
	if (const auto text = TextOf(aim, true, true, scene.world.player); !text.empty()) ScreenReader::SpeakOver(text, FightNews);
	if (!aim.at) return QuickAim::Withhold;
	const Entity& enemy = aim.at->entity;
	if (!NativeHover::Hold(enemy.unit, enemy.id)) return QuickAim::Leave;
	KillNotice::Struck(state, enemy, GetTickCount64());
	return QuickAim::Aimed;
}

// The game's hover filter refuses a corpse, so that cast is sent as the skill's key sends it,
// the skill being in hand by now.
void QuickCastOnCorpse(int skill) {
	if (!KeyboardService::Playing() || !Generated::SkillTargetsCorpse(skill)) return;
	if (CastService::OnCorpse(GameSession::Now(), NativeActions::SelectedSkill(Hand::Left) == skill ? Hand::Left : Hand::Right, skill)) WalkOrders::Overtaken();
}

namespace {
// The walk up to an enemy in view begins anew. A monster backing off keeps its distance: no stall of the walk.
void WalkAnew() {
	MovementService::Leg().Stop();
	MovementService::Leg().Start(By::Fight, true);
}

// One step of that walk. The enemy is on the loaded floor (Decide), so the remembered map does not lead it anywhere.
enum class Way { Nearer, Round, None };
Way Close(const Lifecycle& state, const Scene& scene, const CombatTarget::Candidate& enemy, const CombatTarget::Reach& reach, uint64_t now) {
	auto& leg = MovementService::Leg();
	// An order would be dropped, and count as one not carried out.
	if (leg.Busy()) { g_waits = true; return Way::Nearer; }
	const auto round = Play::Round(scene, enemy.entity);
	// Near enough already, it is walked up to until it can be seen.
	const double range = enemy.distance <= reach.range ? 0 : reach.range;
	switch (leg.Advance(state, round ? *round : scene, enemy.entity, range, std::nullopt, WalkLeg::Round::Monsters, now)) {
	case WalkLeg::Progress::Blocked:
		if (leg.Reroute(scene, now, true)) return Way::Round;
		leg.Start(By::Fight, true); // a held key goes on trying
		return Way::None;
	case WalkLeg::Progress::NoRoute: return Way::None;
	default: return Way::Nearer;
	}
}

// The fight is over, and its walk with it.
void Finish(const char* reason) {
	MovementService::End(reason, false);
	(void)WalkOrders::Stand(By::Fight);
}

// The one blow is not to be.
void EndBlow(const char* reason) {
	Finish(reason);
	g_blow.reset();
}
// It ends here, and why is said. An order that waited for it begins at once, and its first words are not to cut this off.
void GiveUpBlow(const char* reason, const std::string& said) {
	EndBlow(reason);
	if (KeyboardService::OrderWaits()) ScreenReader::Urge(said, GetTickCount64() + OutcomeMs);
	else ScreenReader::SpeakOver(said, FightNews); // about an enemy
}

// The blow on its way: up to the enemy, then struck once, as soon as the character is free to.
void StrikeOnce(const D2RL::PluginContext* context, const Lifecycle& state, bool free, uint64_t now) {
	const auto& strings = Strings::Current();
	if (!g_blow->seen) {
		const auto enemy = MovementService::Walk(state, now);
		if (!enemy) {
			if (MovementService::CurrentMode() != MovementService::Mode::Fight) g_blow.reset();
			return;
		}
		AsyncLog::InfoF(context, "[keyboard] strike: id=%u is in view", enemy->id);
		g_blow->at = {};
		g_blow->at.entity = *enemy;
		g_blow->seen = true;
		g_blow->since = now;
		WalkAnew();
	}
	if (g_blow->own) {
		// The hand may just have been given back its own skill, so it is asked about here.
		const int skill = NativeActions::SelectedSkill(g_hand);
		if (skill >= 0 && !SkillFacts::Fights(skill)) {
			g_blow.reset();
			Finish("not an attack");
			CastOnce(state, skill, SkillAim::Choose(skill, {}, EntityModel::Kind::Enemy), now);
			return;
		}
	}
	auto& followed = g_blow->at;
	const Entity known = followed.entity;
	const std::string name = Play::NameOf(known);
	const auto outOfReach = [&](const char* why) { GiveUpBlow(why, Format(strings.targetOutOfReach, name.c_str())); };
	const bool late = now - g_blow->since >= SkillPress::WalkMs;
	Scene scene;
	if (!LookFor(state, scene, &known) || !scene.read) {
		if (Unseen(now)) GiveUpBlow("strike: the world cannot be read", strings.terrainUnavailable);
		return;
	}
	g_unseenSince = 0;
	CurrentTarget::Observe(followed, ReadingOf(state, scene, &known, true));
	if (followed.loss != CurrentTarget::Loss::None) {
		const auto loss = followed.loss;
		TargetService::Finish(known, "lost before the blow, and said so");
		if (loss == CurrentTarget::Loss::Dead) {
			// An order that waited for the blow says its name at once, and the death goes with it.
			EndBlow("strike: its enemy is dead");
			KillNotice::Died(known.id, name, KillNotice::By::Order);
			return;
		}
		KillNotice::Said(known.id);
		GiveUpBlow("strike: its enemy is gone", TargetService::LossText(loss, name));
		return;
	}
	const auto ranked = Monsters(scene);
	const auto at = std::ranges::find_if(ranked, [&](const auto& monster) { return CurrentTarget::Same(monster.entity, followed.entity); });
	if (at == ranked.end() || late) { outOfReach(late ? "strike: took too long" : "strike: off the screen"); return; }
	// An order given in the middle of a blow, or of being hit, is lost: this one waits its turn.
	if (!free || BodyBusy()) { g_waits = true; return; }
	if (!g_blow->inPlace) {
		const auto reach = ReachOf(context, g_hand, now);
		switch (CombatTarget::Decide(*at, reach)) {
		case CombatTarget::Move::Strike: break;
		case CombatTarget::Move::Close:
			if (!std::exchange(g_blow->named, true)) TargetService::SayStart(at->entity); // the blow is a while off: heard at once what it is for
			switch (Close(state, scene, *at, reach, now)) {
			case Way::Nearer: break;
			case Way::Round:  ScreenReader::Speak(strings.walkGoingRound, true); break;
			case Way::None:   outOfReach("strike: no way nearer"); break;
			}
			return;
		case CombatTarget::Move::Unreachable: outOfReach("strike: no way"); return;
		}
	}
	const bool sent = Send(state, g_hand, at->entity, g_blow->inPlace, now);
	AsyncLog::InfoF(context, "[keyboard] strike: id=%u in_place=%u sent=%u name=%s", at->entity.id, g_blow->inPlace ? 1u : 0u, sent ? 1u : 0u, name.c_str());
	if (!sent) { GiveUpBlow("strike: not taken", strings.actionsUnavailable); return; }
	const Entity struck = at->entity;
	MovementService::End("struck", false);
	g_blow.reset();
	ActWatch::Start(state, struck, now);
}

// The blow owed for a key only tapped, at the enemy the fight had chosen.
void OweBlow(const Entity& enemy) {
	g_blow = Blow{.inPlace = g_manner.inPlace, .named = g_named, .since = g_begun};
	g_blow->at.entity = enemy;
	g_backing = g_released = false;
}

// `distant`: SetOutToStrike has begun the walk.
void Start(Hand hand, uint64_t now, bool distant = false) {
	g_hand = hand;
	g_blow.reset();
	MovementService::StartFight();
	if (WalkOrders::Walking() == By::Fight) WalkOrders::Overtaken(); // the walk of a fight before this one
	if (!distant) WalkAnew();
	g_backing = g_released = g_saidUnseen = false;
	g_unseenSince = 0;
	g_begun = now;
}

}

void Strike(const Lifecycle& state, const Entity& enemy, bool inPlace, bool inView, uint64_t now, bool named) {
	if (!MovementService::Ready()) return;
	const bool distant = !inPlace && !inView;
	if (distant) {
		if (!MovementService::SetOutToStrike(state, enemy)) return;
	} else {
		ActWatch::Cancel("replaced");
		MovementService::End("strike", false);
	}
	Start(Hand::Left, now, distant);
	g_blow = Blow{.inPlace = inPlace, .own = true, .named = named || distant, .seen = !distant, .since = now};
	g_blow->at.entity = enemy;
}
bool Striking() { return g_blow.has_value() && MovementService::CurrentMode() == MovementService::Mode::Fight; }
bool WalkingUp() { return Striking() && !g_blow->inPlace; }
bool Waits() { return g_waits && MovementService::CurrentMode() == MovementService::Mode::Fight; }
bool WalksUp() { return WalkOrders::Walking() == By::Fight && !g_backing && MovementService::CurrentMode() == MovementService::Mode::Fight; }
bool AtChosen() {
	const auto* held = TargetService::Held().Get();
	const Entity* at = g_blow ? &g_blow->at.entity : g_meant ? &*g_meant : nullptr;
	return !held || held->entity.kind != EntityModel::Kind::Enemy || !at || CurrentTarget::Same(held->entity, *at);
}
bool WalkingFar() { return Striking() && !g_blow->seen; }
bool StrikingOwn() { return Striking() && g_blow->own && g_blow->seen; }
uint64_t Strikes() { return g_strikes; }

void BeginFight(const Lifecycle& state, Hand hand, const Manner& manner, uint64_t now) {
	if (!MovementService::Ready()) return;
	ActWatch::Cancel("replaced");
	MovementService::End("fight", false);
	Start(hand, now);
	g_manner = manner;
	g_meant.reset();
	g_attackBegins = true;
	g_firstStruck = g_named = false;
	g_fighting = 0;
	g_answer.Pressed();
	g_saidNone = false;
	g_saidOutOfReach = 0;
	g_struck = false; // the first strike goes before the first fall back
	AsyncLog::InfoF(g_context, "[keyboard] fight: player=%u hand=%s skill=%d in_place=%u", state.player, hand == Hand::Left ? "left" : "right",
		NativeActions::SelectedSkill(hand), manner.inPlace ? 1u : 0u);
}

void Release(uint64_t now) {
	if (g_blow || MovementService::CurrentMode() != MovementService::Mode::Fight) return;
	// The blow under way finishes, a walk toward the monster does not, unless that is all there was yet.
	if (g_firstStruck || g_saidNone || g_saidOutOfReach) Finish("skill key released");
	else if (g_meant) OweBlow(*g_meant);
	else if (g_unseenSince && Unseen(now)) {
		MovementService::End("tap: the world cannot be read", false);
		if (!g_saidUnseen) ScreenReader::Speak(Strings::Current().terrainUnavailable, true);
	} else g_released = true;
}

void Fight(const D2RL::PluginContext* context, const Lifecycle& state, bool free, uint64_t now) {
	g_waits = false;
	if (g_blow) { StrikeOnce(context, state, free, now); return; }
	const auto& strings = Strings::Current();
	const bool stationary = g_manner.inPlace;
	const auto stand = [] {
		g_backing = false;
		(void)WalkOrders::Stand(By::Fight);
	};
	const auto* held = TargetService::Held().Get();
	Scene scene;
	if (!LookFor(state, scene, held ? &held->entity : nullptr) || !scene.read) {
		if (!Unseen(now) || std::exchange(g_saidUnseen, true)) return;
		if (g_released) MovementService::End("tap: the world cannot be read", false);
		SayOfHold(strings.terrainUnavailable);
		return;
	}
	g_unseenSince = 0;
	const auto strike = [&](const Entity& enemy) {
		// The server drops an order given in the middle of a cast, though the client counts it and shows its mana spent.
		if (!free || BodyBusy()) { g_waits = true; return false; }
		if (!Send(state, g_hand, enemy, stationary, now)) return false;
		g_answer.Acted();
		if (!std::exchange(g_firstStruck, true)) ActWatch::Start(state, enemy, now);
		return true;
	};
	const auto ranked = Monsters(scene);
	const auto reading = ReadingOf(state, scene, held ? &held->entity : nullptr, false);
	const bool nearestNext = TargetService::NearestAfterKill();
	const bool begins = std::exchange(g_attackBegins, false);
	auto aim = begins ? g_attack.Press(TargetService::Held(), reading, ranked, nearestNext)
		: g_attack.Hold(TargetService::Held(), reading, ranked, nearestNext);
	TargetService::Log("fight");
	if (!aim.away.empty()) {
		// Kept, and struck again once it is back: said once.
		if (std::exchange(g_saidOutOfReach, aim.awayId) == aim.awayId) aim.away.clear();
		SayOfHold(TextOf(aim, false, begins, scene.world.player));
		stand();
		return;
	}
	if (aim.loss != CurrentTarget::Loss::None) g_meant.reset();
	const bool none = !aim.at && !aim.wait && !aim.stop;
	if (none && !g_firstStruck && !g_saidNone && g_manner.atFeet) {
		if (aim.loss != CurrentTarget::Loss::None) SayOfHold(TextOf(aim, false, begins, scene.world.player));
		MovementService::End("no enemy: cast here", false);
		CastOnce(state, NativeActions::SelectedSkill(g_hand), {SkillAim::Go::Here}, now);
		return;
	}
	SayOfHold(TextOf(aim, none && !std::exchange(g_saidNone, true), begins, scene.world.player));
	if (aim.stop) {
		ActWatch::Cancel("already named"); // its end was said: a late "Refused" of it would only confuse
		Finish("its enemy is gone");
		return;
	}
	if (aim.wait) return;
	const auto* target = aim.at;
	if (!target) { stand(); return; }
	g_saidNone = false;
	g_meant = target->entity;
	g_named = g_named || aim.chosen;
	if (g_released) { OweBlow(*g_meant); return; }
	if (std::exchange(g_fighting, target->entity.id) != target->entity.id) WalkAnew();
	if (stationary) {
		// Before chase and retreat; the stand-still command does not walk up either.
		stand();
		(void)strike(target->entity);
		return;
	}
	const auto outOfReach = [&] {
		if (std::exchange(g_saidOutOfReach, target->entity.id) != target->entity.id)
			SayOfHold(Format(strings.targetOutOfReach, target->entity.name.c_str()));
	};
	const auto reach = ReachOf(context, g_hand, now);
	if (reach.ranged && TargetService::KeepsDistance()) {
		// A ranged fight keeps its distance (Ctrl+S keep-distance): a shot, a fall back when a monster
		// closes, the next shot from there. The order is given again until the
		// character is free to move, since a shot under way cannot be broken off.
		if (g_backing) {
			if (Distance(scene.world.player, g_backTo) > 2 && now - g_backStart < BackMs) {
				(void)WalkOrders::Order(By::Fight, state, scene.world, g_backTo, now);
				return;
			}
			WalkOrders::Overtaken(); // far enough: no walk up to the enemy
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
				g_struck = false;
				g_backTo = ground.cell;
				g_backStart = now;
				WalkAnew();
				(void)WalkOrders::Order(By::Fight, state, scene.world, g_backTo, now);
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
		if (WalksUp()) { // it is there: the next walk up is another
			WalkOrders::Overtaken();
			WalkAnew();
		}
		if (strike(target->entity)) {
			g_struck = true;
			g_saidOutOfReach = 0;
		}
		break;
	case CombatTarget::Move::Close:
		switch (Close(state, scene, *target, reach, now)) {
		case Way::Nearer: break;
		case Way::Round:  SayOfHold(strings.walkGoingRound); break;
		case Way::None:   outOfReach(); break;
		}
		break;
	case CombatTarget::Move::Unreachable: outOfReach(); break;
	}
}

void Register(const D2RL::PluginContext* context) {
	g_context = context;
	CastService::Register(context);
	KillNotice::Register(context);
}

void Clear() noexcept {
	g_attack.Clear();
	g_blow.reset();
	g_meant.reset();
	KillNotice::Clear();
}

void Reset() {
	Clear();
	g_context = nullptr;
}
}
