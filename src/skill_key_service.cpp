#include "skill_key_service.h"

#include "act_watch.h"
#include "async_log.h"
#include "body_state.h"
#include "cast_service.h"
#include "combat_service.h"
#include "keyboard_service.h"
#include "movement_service.h"
#include "native_skill_bar.h"
#include "native_skill_hand.h"
#include "native_skill_hotkeys.h"
#include "native_weapon_set.h"
#include "news.h"
#include "play_scene.h"
#include "screen_reader.h"
#include "skill_aim.h"
#include "skill_facts.h"
#include "skill_press.h"
#include "speech_strings.h"
#include "steer_service.h"
#include "target_service.h"
#include "tutorial.h"

#include <atomic>
#include <optional>
#include <string>
#include <utility>

namespace D2RAccess::SkillKeyService {
namespace {
using MovementService::Mode;
using NativeActions::Hand;
using Play::Format;
using CollisionWorld::Position;
using SkillCastPlan::NoSkill;
using SkillPress::Mover;
using SkillPress::Went;
using SkillPress::Word;

const D2RL::PluginContext* g_context = nullptr;
std::atomic<int> g_try{-1};
SkillPress::Presses g_presses;
uint64_t g_session = 0;
bool g_secondSet = false;
uint64_t g_told = 0; // the presses TookPress has told of

// The presses' view of the game, for one update.
class Game final : public SkillPress::Game {
public:
	Game(const Lifecycle& state, uint64_t now) : state_(state), now_(now) {}

	int SkillIn(int slot) override { return NativeSkillBar::KeyboardSkill(slot).value_or(NoSkill); }
	bool CanSelect() override { return NativeSkillHotkeys::CanSelect(); }
	bool Select(int slot) override { return NativeSkillHotkeys::SelectSlot(slot); }
	std::optional<Hand> SlotHand(int slot) override { return NativeSkillHotkeys::SlotHand(slot); }
	bool CanHold() override { return NativeSkillHotkeys::CanHold(); }
	bool Hold(Hand hand, int skill) override { return NativeSkillHotkeys::Hold(hand, skill); }

	Went Give(const SkillPress::Cast& cast) override {
		SkillAim::Pointed pointed{.away = cast.away};
		if (cast.arrow.x != 0 || cast.arrow.y != 0) pointed.arrow = cast.arrow;
		else if (cast.away && SkillFacts::GoesAWay(cast.skill)) {
			Play::Scene scene;
			// A world that cannot be read says nothing about enemies.
			if (!Play::Look(state_, scene, false, false, Play::Errand{.retreat = true}) || !scene.read) {
				ScreenReader::Speak(Strings::Current().worldUnread, true);
				return Went::Nowhere;
			}
			pointed.back = SteerService::AwayWay(state_, scene);
		}
		std::optional<EntityModel::Kind> target;
		if (const auto* chosen = TargetService::Held().Get()) target = chosen->entity.kind;
		auto aim = SkillAim::Choose(cast.skill, pointed, target);
		aim.inPlace = cast.inPlace || cast.away || pointed.arrow;
		if (aim.go == SkillAim::Go::Fight) {
			// The player who walks by a held key is not to be walked up to the enemy as well.
			CombatService::BeginFight(state_, cast.hand, {.inPlace = aim.inPlace,
				.atFeet = cast.inPlace && !SkillFacts::RequiresEnemy(cast.skill),
				.follows = ScreenReader::JustSaid(NativeSkillBar::SkillName(cast.skill))}, now_);
			return Has() == Mover::Fight ? Went::Fights : Went::Nowhere;
		}
		if (!CastService::Cast(state_, cast.hand, cast.skill, aim, cast.first, now_)) return Went::Nowhere;
		// A chest or an item is used once; only an enemy is worth more of the same.
		const bool once = aim.go == SkillAim::Go::Here || (aim.go == SkillAim::Go::Unit && target != EntityModel::Kind::Enemy);
		return once ? Went::Once : Went::Again;
	}

	Mover Has() override {
		switch (MovementService::CurrentMode()) {
		case Mode::Idle:  return Mover::Nobody;
		case Mode::Steer: return Mover::Steering;
		case Mode::Fight:
			// On its way to an enemy not in view yet, the act key's blow is a walk like any other.
			if (CombatService::WalkingFar()) return Mover::Other;
			return CombatService::StrikingOwn() ? Mover::ActBlow : Mover::Fight;
		default:          return Mover::Other;
		}
	}
	bool WalksUp() override { return CombatService::WalksUp(); }
	bool Stuck() override { return CombatService::Stuck(); }
	bool SameEnemy() override { return CombatService::AtChosen(); }
	void EndFight(const char* why, bool halt) override { MovementService::End(why, halt); }
	void Release() override { CombatService::Release(now_); }
	uint64_t Strikes() override { return CombatService::Strikes(); }
	uint64_t CastMs() override { return NativeActions::Skills().lengthMs; }
	uint64_t SentAt() override { return NativeActions::Skills().at; }
	void Counted() override { Tutorial::Post(Tutorial::Signal::SkillCast); }
	unsigned Refusals() override { return ActWatch::Refusals(); }
	bool GaveBack() override { return SteerService::GaveBack(); }

	void Say(Word word, int skill) override {
		const auto& strings = Strings::Current();
		switch (word) {
		case Word::Refused: News::Note(News::Kind::Outcome, Format(strings.outcomeRefused, NativeSkillBar::SkillName(skill).c_str())); break;
		case Word::Empty: SayEmpty(); break;
		case Word::NotTaken: ScreenReader::Speak(Format(strings.outcomeRefused, NativeSkillBar::SkillName(skill).c_str()), true); break;
		case Word::Instead: // the enemy's name follows on (CombatService::Manner)
		case Word::Aura: ScreenReader::Speak(NativeSkillBar::SkillName(skill), true); break;
		case Word::Dead: ScreenReader::Speak(strings.playerDead, true); break;
		}
	}
	void SayLost(Hand hand, int skill, int holds) override {
		const auto& strings = Strings::Current();
		// An aura lost in a fight is one the party stands without. Of any other skill what matters is what the hand does now.
		const bool aura = SkillFacts::IsAura(skill);
		News::Note(News::Kind::Hand, Format(aura ? strings.auraOff : hand == Hand::Left ? strings.leftSkillNow : strings.rightSkillNow,
			NativeSkillBar::SkillName(aura ? skill : holds).c_str()));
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
	const auto orders = NativeActions::Skills();
	SkillPress::Now read{.ms = now, .hands = {NativeActions::SelectedSkill(Hand::Left), NativeActions::SelectedSkill(Hand::Right)},
		.secondSet = g_secondSet, .heading = heading, .taken = orders.taken, .counted = orders.counted};
	using BodyState::Body;
	const Body body = BodyState::Now().body;
	read.acting = body == Body::Acting;
	read.busy = BodyState::Busy(body);
	read.still = body == Body::Standing;
	read.dead = body == Body::Down;
	return read;
}
}

void Register(const D2RL::PluginContext* context) { g_context = context; }

// With a pad in use the game has no keyboard slots to read.
void SayEmpty() { ScreenReader::Speak(NativeSkillBar::ControllerSkills() ? Strings::Current().unavailable : Strings::Current().slotEmpty, true); }

void Clear() noexcept {
	g_try = -1;
	g_presses.Clear();
}

void Drop(const char* reason) {
	if (const int slot = g_presses.Pending(); slot >= 0)
		ScreenReader::Withhold(NativeSkillBar::SkillName(NativeSkillBar::KeyboardSkill(slot).value_or(NoSkill)), "skill key", reason);
	g_presses.Drop();
}

void GiveWay() {
	if (!g_presses.HandOverdue()) return Drop("replaced");
	const auto name = NativeSkillBar::SkillName(NativeSkillBar::KeyboardSkill(g_presses.Pending()).value_or(NoSkill));
	AsyncLog::InfoF(g_context, "[skill-key] slot=%d refused: its hand did not come, and an order waits", g_presses.Pending());
	News::Note(News::Kind::Outcome, Format(Strings::Current().outcomeRefused, name.c_str()));
	g_presses.Drop();
}

void Tick(const Lifecycle& state, Play::Requests& requests, Position heading, uint64_t now) {
	Game game(state, now);
	const auto read = Look(state, heading, now);
	g_presses.Tick(game, read, requests, g_try.exchange(-1));
}

void Rest(const Lifecycle& state, Play::Requests& requests, uint64_t now) {
	while (const auto begun = requests.TakeBegun(Play::SkillHolds))
		AsyncLog::InfoF(g_context, "[skill-key] slot=%d pressed as play ended: not cast", Play::SkillSlot(begun->command));
	Drop("player took over");
	if (!state.ready) return;
	const auto hand = KeyboardService::SkillListOpen() ? NativeSkillHand::Chosen() : NativeSkillHand::Hand::None;
	std::optional<Hand> listed;
	if (hand != NativeSkillHand::Hand::None) listed = hand == NativeSkillHand::Hand::Left ? Hand::Left : Hand::Right;
	Game game(state, now);
	g_presses.Rest(game, Look(state, {}, now), requests, listed);
}

bool Busy() { return g_presses.Busy(CombatService::Strikes()); }
bool Casting() { return g_presses.Casting(CombatService::Strikes()); }
bool Idle() { return g_presses.Idle(); }
bool Restoring() { return g_presses.Restoring(); }
Uncast Pending() { return {g_presses.Pending() >= 0, g_presses.WalkingUp(), g_presses.Stuck(), g_presses.PressedAt()}; }
bool TookPress() {
	const uint64_t told = std::exchange(g_told, g_presses.Taken());
	return g_told > told;
}
bool Owes(Hand hand) { return NativeSkillHotkeys::CanSelect() && g_presses.Owes(hand); }
void Chosen(int skill) { g_presses.Chosen(skill); }
void Try(int slot) { g_try = slot; }
}
