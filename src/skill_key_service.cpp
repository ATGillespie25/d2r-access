#include "skill_key_service.h"

#include "act_watch.h"
#include "async_log.h"
#include "cast_gate.h"
#include "cast_service.h"
#include "combat_service.h"
#include "ground_item_layout.h"
#include "hand_restore.h"
#include "keyboard_service.h"
#include "movement_service.h"
#include "native_skill_bar.h"
#include "native_skill_hand.h"
#include "native_skill_hotkeys.h"
#include "native_weapon_set.h"
#include "play_scene.h"
#include "screen_reader.h"
#include "skill_aim.h"
#include "skill_cast_plan.h"
#include "skill_facts.h"
#include "skill_turns.h"
#include "speech_strings.h"
#include "steer_service.h"
#include "target_service.h"
#include "teleport_probe.h"
#include "tutorial.h"

#include <atomic>
#include <optional>
#include <utility>

namespace D2RAccess::SkillKeyService {
namespace {
using MovementService::Mode;
using NativeActions::Hand;
using Play::Command;
using Play::Format;
using Radar::Position;
using SkillCastPlan::Hands;
using SkillCastPlan::NoSkill;

// Policy, not game constants.
constexpr uint64_t RepeatMs = 250;  // how often a held key gives a cast that is no fight again
constexpr uint64_t FreeMs = 2000;   // a cast waits this long for the character to be free for it

const D2RL::PluginContext* g_context = nullptr;
std::atomic<int> g_try{-1};
SkillCastPlan::Plan g_plan;
HandRestore::Restore g_restore;
CastGate::Gate g_gate;
uint64_t g_session = 0, g_seenStrike = 0;
bool g_secondSet = false;
NativeSkillHand::Hand g_listed = NativeSkillHand::Hand::None; // whose list of skills is open

// What the key pressed last is at.
enum class Phase : uint8_t {
	Idle,
	Selecting, // the hand does not hold its skill yet
	Waiting,   // it does, and the character is not free yet
	Fighting,  // CombatService has it
	Repeating, // cast, and cast again while the key is held
};
Phase g_phase = Phase::Idle;
struct Press {
	Play::HeldPress key;
	int slot = -1, skill = NoSkill;
	Hand hand = Hand::Left;
	bool again = false;   // the hand was lost once already, and asked for again
	bool resumed = false; // it goes on after a later key came up
	uint64_t since = 0, next = 0;
	unsigned refusals = 0;
};
Press g_press;
SkillTurns::Turns g_turns;
bool g_cut = false; // a key that walks took the character from a held one, and has yet to give it back

struct Now { // what an update reads once
	uint64_t ms = 0;
	Hands hands;
	bool acting = false, busy = false, dead = false;
};
Now g_now;

void Look(const Lifecycle& state, const Play::Requests& requests, uint64_t now) {
	if (state.session != g_session) {
		Clear();
		g_session = state.session;
	}
	g_now = {.ms = now, .hands = {NativeActions::SelectedSkill(Hand::Left), NativeActions::SelectedSkill(Hand::Right)}};
	if (const auto body = NativeActions::ReadMoveState(); body.read) {
		g_now.acting = GroundItemLayout::Acts(body.mode);
		g_now.busy = GroundItemLayout::Busy(body.mode);
		g_now.dead = body.mode == GroundItemLayout::Death || body.mode == GroundItemLayout::Dead;
	}
	g_secondSet = NativeWeaponSet::SecondSet().value_or(g_secondSet);
	g_restore.See(now, g_secondSet, g_now.hands);
	for (int slot = 0; slot < Play::SkillSlots; ++slot) g_turns.Look(slot, requests.Held(Play::SkillOf(slot)));
}

void Given() {
	g_gate.Sent(g_now.ms);
	g_restore.Cast(g_now.ms);
	// The act key's blow is no skill key's.
	if (g_phase != Phase::Idle) Tutorial::Post(Tutorial::Signal::SkillCast);
}

// The key has done its work; held on, it does nothing more.
void Finish() {
	g_plan.Cancel();
	if (g_phase != Phase::Idle) g_turns.Done(g_press.slot);
	g_phase = Phase::Idle;
}

void Refuse(int skill, const char* why) {
	AsyncLog::InfoF(g_context, "[skill-key] slot=%d skill=%d refused: %s", g_press.slot, skill, why);
	ScreenReader::Speak(Format(Strings::Current().outcomeRefused, NativeSkillBar::SkillName(skill).c_str()), true);
	Finish();
}

void Start(const Play::HeldPress& key, bool resumed) {
	// Whatever a key before it had going must not go on with a hand that is about to change.
	if (MovementService::CurrentMode() == Mode::Fight) MovementService::End("another skill key", true);
	g_press = {.key = key, .slot = Play::SkillSlot(key.command), .resumed = resumed, .since = g_now.ms, .refusals = ActWatch::Refusals()};
	if (!resumed) g_turns.Pressed(g_press.slot);
	g_cut = false;
	g_phase = Phase::Selecting;
	g_plan.Begin(g_now.ms);
	(void)TeleportProbe::TakeStill();
}

void Select() {
	const auto& strings = Strings::Current();
	const int skill = NativeSkillBar::KeyboardSkill(g_press.slot).value_or(NoSkill);
	const auto answer = g_plan.Tick(g_now.ms, skill, g_now.hands, g_restore.Unanswered());
	using SkillCastPlan::Step;
	switch (answer.step) {
	case Step::Idle:
	case Step::Wait: return;
	case Step::Empty:
		// With a pad in use the game has no keyboard slots to read.
		ScreenReader::Speak(NativeSkillBar::ControllerSkills() ? strings.unavailable : strings.slotEmpty, true);
		Finish();
		return;
	case Step::Select:
		if (!NativeSkillHotkeys::CanSelect()) {
			ScreenReader::Speak(strings.actionsUnavailable, true);
			Finish();
			return;
		}
		g_restore.Asked(g_now.ms, g_secondSet, g_now.hands, answer.skill);
		if (!NativeSkillHotkeys::SelectSlot(g_press.slot)) {
			g_restore.Unsent();
			Refuse(answer.skill, "the game did not take the slot");
		}
		return;
	case Step::Refused: Refuse(answer.skill, "no hand holds it"); return;
	case Step::Ready: break;
	}
	AsyncLog::InfoF(g_context, "[skill-key] slot=%d skill=%d hand=%s selected=%u waited=%llums in_place=%u", g_press.slot, answer.skill,
		answer.hand == Hand::Left ? "left" : "right", answer.selected ? 1u : 0u, static_cast<unsigned long long>(answer.waited), g_press.key.inPlace ? 1u : 0u);
	g_press.skill = answer.skill;
	g_press.hand = answer.hand;
	g_phase = Phase::Waiting;
}

// Whether the hand still holds the skill. If not it is asked for once more: another skill must not go off.
bool Holds() {
	if (SkillFacts::Same(g_now.hands.Of(g_press.hand), g_press.skill)) return true;
	if (MovementService::CurrentMode() == Mode::Fight) MovementService::End("the hand changed", true);
	if (std::exchange(g_press.again, true)) {
		Refuse(g_press.skill, "the hand changed again");
		return false;
	}
	AsyncLog::InfoF(g_context, "[skill-key] slot=%d: the hand holds %d instead of %d; asked for again", g_press.slot,
		g_now.hands.Of(g_press.hand), g_press.skill);
	g_phase = Phase::Selecting;
	g_plan.Begin(g_now.ms);
	return false;
}

void Cast(const Lifecycle& state, const Play::Requests& requests, Position heading, bool first) {
	const bool away = requests.Held(Command::Away);
	std::optional<Position> arrow, back;
	if (heading.x != 0 || heading.y != 0) arrow = heading;
	else if (away && (SkillFacts::MovesPlayer(g_press.skill) || SkillFacts::StrikesOnTheMove(g_press.skill))) {
		Play::Scene scene;
		if (Play::Look(state, scene, false, false, true)) back = SteerService::AwayWay(state, scene);
		// Nothing to back away from must not turn into a hop toward it.
		if (!back && SkillFacts::MovesPlayer(g_press.skill)) {
			ScreenReader::Speak(Strings::Current().targetNone, true);
			Finish();
			return;
		}
	}
	const auto aim = SkillAim::Choose(g_press.skill, arrow, back, TargetService::Held().Get() != nullptr);
	if (aim.go == SkillAim::Go::Fight) {
		// The player who walks by a held key is not to be walked up to the enemy as well.
		CombatService::BeginFight(state, g_press.hand, {.inPlace = g_press.key.inPlace || away || arrow,
			.atFeet = g_press.key.inPlace && !Generated::SkillRequiresEnemy(g_press.skill)}, g_now.ms);
		if (MovementService::CurrentMode() == Mode::Fight) g_phase = Phase::Fighting;
		else Finish();
		return;
	}
	const bool given = CastService::Cast(state, g_press.hand, g_press.skill, aim, first, g_now.ms);
	if (given) Given();
	if (!given || aim.go == SkillAim::Go::Here || !requests.Held(g_press.key.command)) { Finish(); return; }
	g_phase = Phase::Repeating;
	g_press.next = g_now.ms + RepeatMs;
}

void GiveBack(bool may) {
	if (g_restore.Idle()) return;
	HandRestore::Look look{.now = g_now.ms, .hands = g_now.hands, .secondSet = g_secondSet, .may = may && !g_now.dead, .acting = g_now.acting};
	for (size_t slot = 0; slot < look.slots.size(); ++slot) look.slots[slot] = NativeSkillBar::KeyboardSkill(static_cast<int>(slot)).value_or(NoSkill);
	const auto answer = g_restore.Tick(look);
	const char* hand = answer.hand == Hand::Left ? "left" : "right";
	switch (answer.step) {
	case HandRestore::Step::None: break;
	case HandRestore::Step::Select: {
		const bool taken = NativeSkillHotkeys::CanSelect() && NativeSkillHotkeys::SelectSlot(answer.slot);
		if (!taken) g_restore.Unsent();
		AsyncLog::InfoF(g_context, "[skill-key] giving the %s hand back skill %d by slot %d: taken=%u", hand, answer.skill, answer.slot, taken ? 1u : 0u);
		break;
	}
	case HandRestore::Step::Back: AsyncLog::InfoF(g_context, "[skill-key] the %s hand holds %d again", hand, answer.skill); break;
	case HandRestore::Step::Kept: AsyncLog::InfoF(g_context, "[skill-key] the %s hand was given %d by the player", hand, answer.skill); break;
	case HandRestore::Step::Lost:
		AsyncLog::InfoF(g_context, "[skill-key] skill %d could not be given back to the %s hand", answer.skill, hand);
		// An aura lost in a fight is one the party stands without.
		if (SkillFacts::IsAura(answer.skill))
			ScreenReader::Tell(Format(Strings::Current().auraOff, NativeSkillBar::SkillName(answer.skill).c_str()), {"fight", {0}});
		break;
	}
}

void Step(const Lifecycle& state, const Play::Requests& requests, Position heading) {
	const bool held = requests.Held(g_press.key.command);
	switch (g_phase) {
	case Phase::Idle: return;
	case Phase::Selecting:
		Select();
		if (g_phase != Phase::Waiting) return;
		[[fallthrough]];
	case Phase::Waiting:
		if (SkillFacts::IsAura(g_press.skill)) {
			// It is what the player wants there from now on.
			g_restore.Keep(g_secondSet, g_press.hand);
			if (!g_press.resumed) ScreenReader::Speak(NativeSkillBar::SkillName(g_press.skill), true);
			Finish();
			return;
		}
		if (!Holds()) return;
		// A fight waits for the character by itself, while it walks up.
		if (g_gate.Shut() || (g_now.busy && !SkillFacts::Fights(g_press.skill))) {
			if (g_now.ms - g_press.since >= FreeMs) Refuse(g_press.skill, "the character was never free");
			return;
		}
		Cast(state, requests, heading, true);
		return;
	case Phase::Fighting:
		if (MovementService::CurrentMode() != Mode::Fight || CombatService::StrikingOwn()) {
			// A key that walks gives the character back when it comes up; anything else has ended this.
			const auto last = requests.Latest();
			if (last && Play::SkillSlot(last->command) < 0) { g_phase = Phase::Idle; g_cut = true; }
			else Finish();
			return;
		}
		if (!Holds()) return;
		if (!held) CombatService::Release(state, g_now.ms);
		if (MovementService::CurrentMode() != Mode::Fight) Finish();
		return;
	case Phase::Repeating:
		if (const Mode mode = MovementService::CurrentMode(); mode != Mode::Idle && mode != Mode::Steer) { Finish(); return; }
		if (!held || ActWatch::Refusals() != g_press.refusals || TeleportProbe::TakeStill()) { Finish(); return; }
		if (g_now.ms < g_press.next || g_gate.Shut() || g_now.busy || !Holds()) return;
		Cast(state, requests, heading, false);
		return;
	}
}
}

void Register(const D2RL::PluginContext* context) { g_context = context; }

void Clear() noexcept {
	g_try = -1;
	g_plan.Cancel();
	g_restore.Clear();
	g_gate.Clear();
	g_phase = Phase::Idle;
	g_turns.Drop();
	g_cut = false;
	g_seenStrike = CombatService::LastStrike();
}

void Drop() {
	g_plan.Cancel();
	g_phase = Phase::Idle;
	g_turns.Drop();
	g_cut = false;
}

void Tick(const Lifecycle& state, Play::Requests& requests, Position heading, uint64_t now) {
	auto begun = requests.TakeBegun(Play::SkillHolds);
	g_listed = NativeSkillHand::Hand::None;
	Look(state, requests, now);
	if (const int slot = g_try.exchange(-1); slot >= 0 && !begun) begun = Play::HeldPress{Play::SkillOf(slot), false};
	if (const uint64_t strike = CombatService::LastStrike(); strike != g_seenStrike) {
		g_seenStrike = strike;
		Given();
	}
	g_gate.Tick(g_now.acting, now);
	if (g_now.dead) {
		// A key held through a death must not begin a fight after it.
		if (MovementService::CurrentMode() == Mode::Fight) MovementService::End("the player died", false);
		Drop();
		GiveBack(false);
		return;
	}
	if (SteerService::GaveBack()) g_cut = false;
	if (begun) {
		Start(*begun, false);
	} else if (g_phase == Phase::Idle && !g_gate.Shut() && !g_cut) {
		// The key pressed before the one that came up has the character again.
		if (const auto next = g_turns.Next(requests.Latest())) Start(*next, true);
	}
	Step(state, requests, heading);
	GiveBack(g_phase == Phase::Idle);
}

void Rest(const Lifecycle& state, Play::Requests& requests, uint64_t now) {
	(void)requests.TakeBegun(Play::SkillHolds);
	Drop();
	if (!state.ready) return;
	Look(state, requests, now);
	// The player takes the hand in charge whose skills they have opened. Once: a skill of ours that comes into it
	// after that is none they chose.
	const auto hand = KeyboardService::SkillListOpen() ? NativeSkillHand::Chosen() : NativeSkillHand::Hand::None;
	if (hand != std::exchange(g_listed, hand) && hand != NativeSkillHand::Hand::None)
		g_restore.Keep(g_secondSet, hand == NativeSkillHand::Hand::Left ? Hand::Left : Hand::Right);
	GiveBack(false);
}

bool Busy() { return g_gate.Shut() || g_phase == Phase::Repeating; }
bool Owes(Hand hand) { return NativeSkillHotkeys::CanSelect() && g_restore.Owes(g_secondSet, hand); }
void Chosen(int skill) { g_restore.Chosen(g_secondSet, skill); }
void Try(int slot) { g_try = slot; }
}
