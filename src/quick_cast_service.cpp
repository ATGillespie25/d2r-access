#include "quick_cast_service.h"

#include "act_watch.h"
#include "async_log.h"
#include "cast_gate.h"
#include "cast_sign.h"
#include "combat_service.h"
#include "kill_notice.h"
#include "movement_service.h"
#include "native_actions.h"
#include "native_hover.h"
#include "native_skill_bar.h"
#include "native_skill_hotkeys.h"
#include "native_status.h"
#include "play_scene.h"
#include "quick_cast_keys.h"
#include "screen_reader.h"
#include "speech_strings.h"
#include "target_service.h"
#include "tutorial.h"

#include <array>
#include <atomic>
#include <optional>
#include <utility>

namespace D2RAccess::QuickCastService {
namespace {
using NativeSkillHotkeys::QuickAim;
using QuickCastKeys::Event;
using SkillCastPlan::NoSkill;

constexpr uint64_t FollowMs = 250; // Policy: how often a held key looks whether its enemy still stands

const D2RL::PluginContext* g_context = nullptr;
std::atomic<bool> g_enabled{false};
QuickCastKeys::Keys g_keys;
std::optional<EntityRadar::Entity> g_enemy; // the one held for the pointer
bool g_holding = false;                     // the game takes it for that, until LetGoOfEnemy
uint64_t g_nextFollow = 0;
std::optional<EntityRadar::Entity> g_meant; // the one the press being watched was for, held or not
bool g_gone = false;                        // and it is dead or away
QuickCastKeys::Line g_line;
CastGate::Gate g_gate;          // shut while a cast is under way, the game's or ours
std::optional<uint64_t> g_taken; // the skill orders the gate has heard of
CastSign::Mana g_mana;
QuickCastKeys::Now g_shown; // what the log last said of the hands and the character

QuickCastKeys::Now Seen(const SkillPress::Now& now) {
	return {.ms = now.ms, .hands = now.hands, .acting = now.acting, .still = now.still,
		.ours = MovementService::CurrentMode() == MovementService::Mode::Idle && !ActWatch::Owes(), .casts = now.taken,
		.gone = g_gone};
}

std::optional<int> Mana() {
	const auto orbs = NativeStatus::PlayerOrbs();
	return orbs ? std::optional(orbs->mana) : std::nullopt;
}

// An order given in this same update has not reached the gate yet.
bool Free(const SkillPress::Now& now) { return !now.busy && !g_gate.Shut() && g_taken.value_or(0) == NativeActions::Skills().taken; }

void LetGoOfEnemy() noexcept {
	if (!g_holding) return;
	g_holding = false;
	g_enemy.reset();
	NativeHover::Release();
}

void TellReleased(int slot) noexcept {
	const auto accepted = NativeSkillHotkeys::PressSlot(slot, false);
	AsyncLog::InfoF(g_context, "[native-click] slot=%d up: called=%d accepted=%d", slot, accepted ? 1 : 0, accepted.value_or(false) ? 1 : 0);
}

bool Ours(int slot, int skill, const char* why) {
	AsyncLog::InfoF(g_context, "[native-click] slot=%d skill=%d goes the mod's way: %s", slot, skill, why);
	return false;
}

// What the hands hold and whether a cast is under way, each time either changes.
void Trace(const QuickCastKeys::Now& now, bool force) {
	if (!force && now.hands == g_shown.hands && now.acting == g_shown.acting && now.still == g_shown.still) return;
	g_shown = now;
	AsyncLog::InfoF(g_context, "[native-click] hands left=%d right=%d, %s", now.hands.left, now.hands.right,
		now.acting ? "casting" : now.still ? "standing" : "moving or hit");
}
}

void Register(const D2RL::PluginContext* context) { g_context = context; }

bool SetEnabled(bool on) {
	if (on && !NativeSkillHotkeys::CanQuickCast()) {
		AsyncLog::Info(g_context, "[native-click] quick cast stays off: the game's function cannot be called.");
		return false;
	}
	g_enabled = on;
	NativeSkillHotkeys::WatchQuickCalls(on);
	NativeActions::SetTracing(NativeActions::Tracer::QuickCast, on);
	AsyncLog::InfoF(g_context, "[native-click] quick cast %s", on ? "on" : "off");
	return true;
}

bool Enabled() { return g_enabled.load(); }
bool Busy() { return g_keys.Busy(); }
bool Down() { return g_keys.Down() || g_line.Waiting(); }

namespace {
bool Begin(int slot, int skill, const QuickCastKeys::Route& route, const SkillPress::Now& now) {
	// Whatever walks now is over; a stop is only for one that did, since it could cost a cast under way.
	MovementService::End("a quick cast", MovementService::CurrentMode() != MovementService::Mode::Idle);
	// The game refuses a key while another is down, and one rolled over to the next is often still that.
	for (int other = 0; other < Play::SkillSlots; ++other) {
		if (!g_keys.Down(other)) continue;
		TellReleased(other);
		g_keys.Up(other, Seen(now));
	}
	g_meant.reset();
	if (route.enemy) {
		LetGoOfEnemy();
		switch (CombatService::AimAtEnemy()) {
		case QuickAim::Leave:    return Ours(slot, skill, "the enemy could not be held for the pointer");
		case QuickAim::Withhold: AsyncLog::InfoF(g_context, "[native-click] slot=%d skill=%d: nobody to aim at", slot, skill); return true;
		case QuickAim::Aimed:    break;
		}
		if (const auto* held = TargetService::Held().Get()) g_enemy = held->entity;
		g_meant = g_enemy;
		g_holding = true;
		g_nextFollow = now.ms + FollowMs;
	}
	g_gone = false;
	g_mana.Start(Mana());
	const auto seen = Seen(now);
	Trace(seen, true);
	const auto accepted = NativeSkillHotkeys::PressSlot(slot, true);
	AsyncLog::InfoF(g_context, "[native-click] slot=%d skill=%d down: held for the pointer=%u aimed=%d called=%d accepted=%d", slot, skill,
		g_enemy ? g_enemy->id : 0, route.enemy ? 1 : 0, accepted ? 1 : 0, accepted.value_or(false) ? 1 : 0);
	if (!accepted) {
		LetGoOfEnemy();
		return Ours(slot, skill, "the call failed");
	}
	// The release follows also when the game did not take the press, as it does for its own keys.
	g_keys.Press(slot, skill, seen);
	return true;
}

// Gives a press that waited its turn now that it has come. The slot when it has to go the mod's own way after all.
std::optional<int> NextInLine(const SkillPress::Now& now) {
	const auto key = g_line.Next(Free(now), now.ms);
	if (!key) return std::nullopt;
	const int slot = Play::SkillSlot(key->command);
	const int skill = NativeSkillBar::KeyboardSkill(slot).value_or(NoSkill);
	const auto route = QuickCastKeys::Choose(skill, *key);
	if (!route.quick || !Begin(slot, skill, route, now)) return slot;
	return std::nullopt;
}

bool EnemyGone(const Play::Lifecycle& state, uint64_t now) {
	if (!g_meant || g_gone) return g_gone;
	if (KillNotice::Told(g_meant->id)) return true;
	if (now < g_nextFollow) return false;
	g_nextFollow = now + FollowMs;
	return !CombatService::EnemyStands(state, *g_meant, now);
}
}

void Look(const SkillPress::Now& now) {
	if (std::exchange(g_taken, now.taken).value_or(now.taken) != now.taken) g_gate.Sent(now.ms, NativeActions::Skills().lengthMs);
	g_gate.Tick(now.acting, now.ms);
}

bool Take(const Play::HeldPress& key, const SkillPress::Now& now) {
	const int slot = Play::SkillSlot(key.command);
	const int skill = NativeSkillBar::KeyboardSkill(slot).value_or(NoSkill);
	const auto route = QuickCastKeys::Choose(skill, key);
	if (!route.quick) return Ours(slot, skill, route.why);
	if (!NativeSkillHotkeys::CanQuickCast()) return Ours(slot, skill, "the game's function cannot be called");
	if (Free(now) && !g_line.Waiting()) return Begin(slot, skill, route, now);
	AsyncLog::InfoF(g_context, "[native-click] slot=%d skill=%d waits: %s", slot, skill, now.busy ? "the character is hit or in a blow" : "a cast is under way");
	g_line.Wait(key, now.ms);
	return true;
}

std::optional<int> Tick(const Play::Lifecycle& state, const Play::Requests& requests, const SkillPress::Now& now, bool walks) {
	if (now.dead) { Clear(); return std::nullopt; }
	std::optional<int> back;
	if (!walks) back = NextInLine(now);
	if (!g_keys.Busy() && !g_keys.Watching() && !g_line.Waiting()) return back;
	if (walks && LetGo()) AsyncLog::Info(g_context, "[native-click] a key that walks takes the character");
	if ((g_keys.Down() || g_keys.Watching()) && !g_gone && (g_gone = EnemyGone(state, now.ms))) {
		if (g_keys.LetGo()) AsyncLog::InfoF(g_context, "[native-click] enemy=%u is gone", g_meant->id);
	}
	auto seen = Seen(now);
	seen.paid = g_keys.Watching() && g_mana.Fell(Mana());
	Trace(seen, false);
	std::array<bool, Play::SkillSlots> held{};
	for (int slot = 0; slot < Play::SkillSlots; ++slot) held[static_cast<size_t>(slot)] = requests.Held(Play::SkillOf(slot));
	for (const auto& told : g_keys.Tick(seen, held)) {
		const auto ms = static_cast<unsigned long long>(told.ms);
		switch (told.event) {
		case Event::Release:
			TellReleased(told.slot);
			if (!g_keys.Down()) LetGoOfEnemy(); // a key that aimed at nobody may be down after the one that did
			break;
		case Event::Began:
			Tutorial::Post(Tutorial::Signal::SkillCast);
			AsyncLog::InfoF(g_context, "[native-click] slot=%d skill=%d: the character casts, %llu ms after the press", told.slot, told.skill, ms);
			break;
		case Event::Refused:
			AsyncLog::InfoF(g_context, "[native-click] slot=%d skill=%d: no cast shows, %llu ms after the press", told.slot, told.skill, ms);
			ScreenReader::Speak(Play::Format(Strings::Current().outcomeRefused, NativeSkillBar::SkillName(told.skill).c_str()), true);
			break;
		case Event::Missed:
			AsyncLog::InfoF(g_context, "[native-click] slot=%d skill=%d: no cast shows, and its enemy is gone, %llu ms after the press", told.slot, told.skill, ms);
			break;
		case Event::Back: AsyncLog::InfoF(g_context, "[native-click] the hands are back, %llu ms after the last key", ms); break;
		case Event::Kept: AsyncLog::InfoF(g_context, "[native-click] the hands are NOT back, %llu ms after the last key: left=%d right=%d", ms, now.hands.left, now.hands.right); break;
		case Event::Unchanged: AsyncLog::InfoF(g_context, "[native-click] the hands never changed, %llu ms after the last key", ms); break;
		}
	}
	return back;
}

bool LetGo() noexcept {
	const bool waited = g_line.Waiting();
	g_line.Clear();
	return g_keys.LetGo() || waited;
}

void Clear() noexcept {
	for (int slot = 0; slot < Play::SkillSlots; ++slot) if (g_keys.Down(slot)) TellReleased(slot);
	LetGoOfEnemy();
	g_keys.Clear();
	g_line.Clear();
	g_gate.Clear();
	g_taken.reset();
	g_meant.reset();
	g_gone = false;
}
}
