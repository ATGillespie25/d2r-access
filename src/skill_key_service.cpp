#include "skill_key_service.h"

#include "act_watch.h"
#include "async_log.h"
#include "cast_service.h"
#include "combat_service.h"
#include "ground_item_layout.h"
#include "keyboard_service.h"
#include "movement_service.h"
#include "native_skill_bar.h"
#include "native_skill_hand.h"
#include "native_skill_hotkeys.h"
#include "native_weapon_set.h"
#include "play_scene.h"
#include "quick_cast_service.h"
#include "screen_reader.h"
#include "skill_aim.h"
#include "skill_facts.h"
#include "skill_press.h"
#include "speech_strings.h"
#include "steer_service.h"
#include "target_service.h"
#include "teleport_probe.h"
#include "tutorial.h"

#include <atomic>
#include <optional>
#include <string>

namespace D2RAccess::SkillKeyService {
namespace {
using MovementService::Mode;
using NativeActions::Hand;
using Play::Format;
using Radar::Position;
using SkillCastPlan::NoSkill;
using SkillPress::Mover;
using SkillPress::Went;
using SkillPress::Word;

const D2RL::PluginContext* g_context = nullptr;
std::atomic<int> g_try{-1};
SkillPress::Presses g_presses;
uint64_t g_session = 0;
bool g_secondSet = false;
bool g_awaitsQuick = false; // a press for our own way waits for the hands to be back from a quick cast

// The presses' view of the game, for one update.
class Game final : public SkillPress::Game {
public:
	Game(const Lifecycle& state, uint64_t now) : state_(state), now_(now) {}

	int SkillIn(int slot) override { return NativeSkillBar::KeyboardSkill(slot).value_or(NoSkill); }
	bool CanSelect() override { return NativeSkillHotkeys::CanSelect(); }
	bool Select(int slot) override { return NativeSkillHotkeys::SelectSlot(slot); }

	Went Give(const SkillPress::Cast& cast) override {
		SkillAim::Pointed pointed{.away = cast.away};
		if (cast.arrow.x != 0 || cast.arrow.y != 0) pointed.arrow = cast.arrow;
		else if (cast.away && SkillFacts::GoesAWay(cast.skill)) {
			Play::Scene scene;
			// A world that cannot be read says nothing about enemies.
			if (!Play::Look(state_, scene, false, false, Play::Errand{.retreat = true}) || !scene.read) {
				ScreenReader::Speak(Strings::Current().terrainUnavailable, true);
				return Went::Nowhere;
			}
			pointed.back = SteerService::AwayWay(state_, scene);
		}
		std::optional<EntityRadar::Kind> target;
		if (const auto* chosen = TargetService::Held().Get()) target = chosen->entity.kind;
		auto aim = SkillAim::Choose(cast.skill, pointed, target);
		aim.inPlace = cast.inPlace || cast.away || pointed.arrow;
		if (aim.go == SkillAim::Go::Fight) {
			// The player who walks by a held key is not to be walked up to the enemy as well.
			CombatService::BeginFight(state_, cast.hand, {.inPlace = aim.inPlace,
				.atFeet = cast.inPlace && !SkillFacts::RequiresEnemy(cast.skill)}, now_);
			return Has() == Mover::Fight ? Went::Fights : Went::Nowhere;
		}
		if (!CastService::Cast(state_, cast.hand, cast.skill, aim, cast.first, now_)) return Went::Nowhere;
		// A chest or an item is used once; only an enemy is worth more of the same.
		const bool once = aim.go == SkillAim::Go::Here || (aim.go == SkillAim::Go::Unit && target != EntityRadar::Kind::Enemy);
		return once ? Went::Once : Went::Again;
	}

	Mover Has() override {
		switch (MovementService::CurrentMode()) {
		case Mode::Idle:  return Mover::Nobody;
		case Mode::Steer: return Mover::Steering;
		case Mode::Fight: return CombatService::StrikingOwn() ? Mover::ActBlow : Mover::Fight;
		default:          return Mover::Other;
		}
	}
	void EndFight(const char* why, bool halt) override { MovementService::End(why, halt); }
	void Release() override { CombatService::Release(state_, now_); }
	uint64_t Strikes() override { return CombatService::Strikes(); }
	uint64_t CastMs() override { return NativeActions::Skills().lengthMs; }
	void Counted() override { Tutorial::Post(Tutorial::Signal::SkillCast); }
	unsigned Refusals() override { return ActWatch::Refusals(); }
	bool TakeStill() override { return TeleportProbe::TakeStill(); }
	bool GaveBack() override { return SteerService::GaveBack(); }

	void Say(Word word, int skill) override {
		const auto& strings = Strings::Current();
		switch (word) {
		case Word::Refused: ScreenReader::Speak(Format(strings.outcomeRefused, NativeSkillBar::SkillName(skill).c_str()), true); break;
		// With a pad in use the game has no keyboard slots to read.
		case Word::Empty: ScreenReader::Speak(NativeSkillBar::ControllerSkills() ? strings.unavailable : strings.slotEmpty, true); break;
		case Word::NotTaken: ScreenReader::Speak(strings.actionsUnavailable, true); break;
		case Word::Aura: ScreenReader::Speak(NativeSkillBar::SkillName(skill), true); break;
		case Word::Lost:
			// An aura lost in a fight is one the party stands without.
			if (SkillFacts::IsAura(skill)) ScreenReader::Tell(Format(strings.auraOff, NativeSkillBar::SkillName(skill).c_str()), {"fight", {0}});
			break;
		}
	}
	void Note(const std::string& line) override { AsyncLog::InfoF(g_context, "[skill-key] %s", line.c_str()); }

private:
	const Lifecycle& state_;
	uint64_t now_;
};

SkillPress::Now Look(const Lifecycle& state, Position heading, uint64_t now) {
	if (state.session != g_session) {
		Clear();
		g_session = state.session;
	}
	g_secondSet = NativeWeaponSet::SecondSet().value_or(g_secondSet);
	SkillPress::Now read{.ms = now, .hands = {NativeActions::SelectedSkill(Hand::Left), NativeActions::SelectedSkill(Hand::Right)},
		.secondSet = g_secondSet, .heading = heading, .taken = NativeActions::Skills().taken};
	if (const auto body = NativeActions::ReadMoveState(); body.read) {
		read.acting = GroundItemLayout::Acts(body.mode);
		read.busy = GroundItemLayout::Busy(body.mode);
		read.still = body.mode == GroundItemLayout::Neutral || body.mode == GroundItemLayout::TownNeutral;
		read.dead = body.mode == GroundItemLayout::Death || body.mode == GroundItemLayout::Dead;
	}
	return read;
}

// Gives the presses to the game's own quick cast while its trial is on (quick_cast_service.h). True while that has
// the hands: a press for our own way waits then, since it notes what the hands hold.
bool ByQuickCast(const Lifecycle& state, Play::Requests& requests, const SkillPress::Now& read, int& tried) {
	QuickCastService::Look(read);
	if (!QuickCastService::Enabled() && !QuickCastService::Busy() && !QuickCastService::Down()) {
		g_awaitsQuick = false;
		return false;
	}
	const auto last = requests.Latest();
	const bool walks = read.heading.x != 0 || read.heading.y != 0 || (last && Play::SkillSlot(last->command) < 0);
	const auto back = QuickCastService::Tick(state, requests, read, walks);
	if (back && tried < 0) tried = *back;
	if (g_awaitsQuick) {
		g_awaitsQuick = QuickCastService::Busy();
		if (g_awaitsQuick && tried >= 0) g_try = tried;
		return g_awaitsQuick;
	}
	const auto taken = [&](const Play::HeldPress& key) {
		if (!QuickCastService::Enabled() || read.dead) return false;
		if (g_presses.Free()) return QuickCastService::Take(key, read);
		AsyncLog::InfoF(g_context, "[native-click] slot=%d goes the mod's way: an earlier key of its is not done", Play::SkillSlot(key.command));
		return false;
	};
	bool ours = false;
	while (!ours) {
		const auto begun = requests.FirstBegun(Play::SkillHolds);
		if (!begun) break;
		if (!taken(*begun)) { ours = true; break; }
		(void)requests.TakeBegun(Play::SkillHolds);
		g_presses.Served(Play::SkillSlot(begun->command));
	}
	if (!ours && tried >= 0) {
		if (taken({.command = Play::SkillOf(tried)})) tried = -1;
		else ours = true;
	}
	if (ours) {
		g_awaitsQuick = QuickCastService::Busy();
		(void)QuickCastService::LetGo();
		if (g_awaitsQuick && tried >= 0) g_try = tried;
	}
	return QuickCastService::Busy();
}
}

void Register(const D2RL::PluginContext* context) {
	g_context = context;
	QuickCastService::Register(context);
}

void Clear() noexcept {
	g_try = -1;
	g_presses.Clear();
	QuickCastService::Clear();
}

void Drop() {
	g_presses.Drop();
	(void)QuickCastService::LetGo();
}

void Tick(const Lifecycle& state, Play::Requests& requests, Position heading, uint64_t now) {
	Game game(state, now);
	const auto read = Look(state, heading, now);
	int tried = g_try.exchange(-1);
	if (ByQuickCast(state, requests, read, tried)) return;
	g_presses.Tick(game, read, requests, tried);
}

void Rest(const Lifecycle& state, Play::Requests& requests, uint64_t now) {
	while (requests.TakeBegun(Play::SkillHolds)) {}
	Drop();
	if (!state.ready) {
		QuickCastService::Clear();
		return;
	}
	const auto hand = KeyboardService::SkillListOpen() ? NativeSkillHand::Chosen() : NativeSkillHand::Hand::None;
	std::optional<Hand> listed;
	if (hand != NativeSkillHand::Hand::None) listed = hand == NativeSkillHand::Hand::Left ? Hand::Left : Hand::Right;
	Game game(state, now);
	const auto read = Look(state, {}, now);
	if (QuickCastService::Busy()) {
		(void)QuickCastService::Tick(state, requests, read, false);
		return;
	}
	g_presses.Rest(game, read, requests, listed);
}

bool Busy() { return QuickCastService::Down() || g_presses.Busy(CombatService::Strikes()); }
bool Idle() { return !QuickCastService::Down() && g_presses.Idle(); }
bool Owes(Hand hand) { return QuickCastService::Busy() || (NativeSkillHotkeys::CanSelect() && g_presses.Owes(hand)); }
void Chosen(int skill) { g_presses.Chosen(skill); }
void Try(int slot) { g_try = slot; }
}
