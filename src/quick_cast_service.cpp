#include "quick_cast_service.h"

#include "act_watch.h"
#include "async_log.h"
#include "combat_service.h"
#include "movement_service.h"
#include "native_actions.h"
#include "native_hover.h"
#include "native_skill_bar.h"
#include "native_skill_hotkeys.h"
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
QuickCastKeys::Now g_shown; // what the log last said of the hands and the character

QuickCastKeys::Now Seen(const SkillPress::Now& now) {
	return {.ms = now.ms, .hands = now.hands, .acting = now.acting, .still = now.still,
		.ours = MovementService::CurrentMode() == MovementService::Mode::Idle && !ActWatch::Owes(), .casts = NativeActions::GameCasts()};
}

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
bool Down() { return g_keys.Down(); }

bool Take(const Play::HeldPress& key, const SkillPress::Now& now) {
	const int slot = Play::SkillSlot(key.command);
	const int skill = NativeSkillBar::KeyboardSkill(slot).value_or(NoSkill);
	const auto route = QuickCastKeys::Choose(skill, key);
	if (!route.quick) return Ours(slot, skill, route.why);
	if (!NativeSkillHotkeys::CanQuickCast()) return Ours(slot, skill, "the game's function cannot be called");
	// Whatever walks now is over; a stop is only for one that did, since it could cost a cast under way.
	MovementService::End("a quick cast", MovementService::CurrentMode() != MovementService::Mode::Idle);
	// The game refuses a key while another is down, and one rolled over to the next is often still that.
	for (int other = 0; other < Play::SkillSlots; ++other) {
		if (!g_keys.Down(other)) continue;
		TellReleased(other);
		g_keys.Up(other, Seen(now));
	}
	if (route.enemy) {
		LetGoOfEnemy();
		switch (CombatService::AimAtEnemy()) {
		case QuickAim::Leave:    return Ours(slot, skill, "the enemy could not be held for the pointer");
		case QuickAim::Withhold: AsyncLog::InfoF(g_context, "[native-click] slot=%d skill=%d: nobody to aim at", slot, skill); return true;
		case QuickAim::Aimed:    break;
		}
		if (const auto* held = TargetService::Held().Get()) g_enemy = held->entity;
		g_holding = true;
		g_nextFollow = now.ms + FollowMs;
	}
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

void Tick(const Play::Lifecycle& state, const Play::Requests& requests, const SkillPress::Now& now, bool walks) {
	if (!g_keys.Busy() && !g_keys.Watching()) return;
	if (now.dead) { Clear(); return; }
	if (walks && LetGo()) AsyncLog::Info(g_context, "[native-click] a key that walks takes the character");
	if (g_enemy && g_keys.Down() && now.ms >= g_nextFollow) {
		g_nextFollow = now.ms + FollowMs;
		if (!CombatService::EnemyStands(state, *g_enemy, now.ms)) {
			if (LetGo()) AsyncLog::InfoF(g_context, "[native-click] enemy=%u is gone", g_enemy->id);
		}
	}
	const auto seen = Seen(now);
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
		case Event::Back: AsyncLog::InfoF(g_context, "[native-click] the hands are back, %llu ms after the last key", ms); break;
		case Event::Kept: AsyncLog::InfoF(g_context, "[native-click] the hands are NOT back, %llu ms after the last key: left=%d right=%d", ms, now.hands.left, now.hands.right); break;
		case Event::Unchanged: AsyncLog::InfoF(g_context, "[native-click] the hands never changed, %llu ms after the last key", ms); break;
		}
	}
}

bool LetGo() noexcept { return g_keys.LetGo(); }

void Clear() noexcept {
	for (int slot = 0; slot < Play::SkillSlots; ++slot) if (g_keys.Down(slot)) TellReleased(slot);
	LetGoOfEnemy();
	g_keys.Clear();
}
}
