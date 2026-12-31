#include "vitals_parts.h"
#include "vitals_service.h"
#include "async_log.h"
#include "generated/skill_states.h"
#include "low_life_audio.h"
#include "native_skill_bar.h"
#include "native_status.h"
#include "play_screen.h"
#include "news.h"
#include "phrase.h"
#include "screen_reader.h"
#include "speech_strings.h"
#include "status_effects.h"
#include "vitals_text.h"

#include <algorithm>
#include <array>
#include <cstdio>
#include <optional>
#include <string>

namespace D2RAccess::VitalsService {
namespace Status {
namespace {
using VitalsText::Append;
bool g_statusAlerts = true;
// Effects ending, off: what is on the player now is part of the answer to the life key.
bool g_statusEnds = false;
StatusEffects::Tracker g_effects;
StatusEffects::BuffTracker g_buffs;
constexpr int BuffChime = 1, BuffSpeech = 2;
int g_buffEndAlert = BuffChime;
std::optional<bool> g_blessed; // a shrine state on the player at the last read, unknown after a reset
std::optional<bool> g_staminaFrozen; // the stamina potion's state, the same way
std::optional<std::array<bool, StatusEffects::FortifyStates.size()>> g_fortifiedBy; // antidote, thawing
uint64_t g_fortifiedAt = 0; // when "fortified" is due, 0 for none

// What the game's state checker is asked, in StatusEffects::Effects order.
constexpr auto EffectStates = [] {
	std::array<int, StatusEffects::Effects.size()> states{};
	for (size_t i = 0; i < states.size(); ++i) states[i] = StatusEffects::Effects[i].state;
	return states;
}();

// An effect's words as it begins or ends: a condition in the mod's own, a curse by its name alone.
std::string EffectWords(size_t index, bool started) {
	const auto& effect = StatusEffects::Effects[index];
	const auto& strings = Strings::Current();
	if (!effect.Curse()) {
		const auto condition = static_cast<size_t>(effect.condition);
		return started ? strings.conditionsStarted[condition] : strings.conditionsEnded[condition];
	}
	std::string name = effect.skill >= 0 ? NativeSkillBar::SkillName(effect.skill)
		: strings.curseNames[static_cast<size_t>(effect.curseName)];
	if (name.empty()) name = strings.curseUnnamed;
	if (started) return name;
	char text[200]{};
	std::snprintf(text, sizeof(text), strings.curseEnded, name.c_str());
	return text;
}

// What Kind::Effect and Kind::EffectEnded are about: an effect by its index, a buff by its own, or the shrine's.
enum : uint32_t { BuffAbout = 100, ShrineAbout = 200 };

// Whether the enemies' effect is on the player now, as far as can be told.
std::optional<bool> Holds(size_t index) {
	const auto active = NativeStatus::PlayerStates(EffectStates);
	return active ? std::optional(std::ranges::find(*active, index) != active->end()) : std::nullopt;
}

void AnnounceEffects(const StatusEffects::Change& change) {
	const auto note = [](News::Kind kind, size_t index, bool started) {
		News::Note({.kind = kind, .words = [index, started] { return Holds(index) == started ? EffectWords(index, started) : std::string{}; },
			.about = static_cast<uint32_t>(index)});
	};
	for (const auto index : change.started) note(News::Kind::Effect, index, true);
	for (const auto index : change.ended) {
		if (g_statusEnds) note(News::Kind::EffectEnded, index, false);
		else ScreenReader::Withhold(EffectWords(index, false), "status ends", "switched off");
	}
}
}

// What the enemies have put on the player, as the reports say it: "Poisoned. Amplify Damage".
std::string ActiveEffects() {
	std::string text;
	if (const auto active = StatusSupported() ? NativeStatus::PlayerStates(EffectStates) : std::nullopt)
		for (const auto index : *active) Append(text, EffectWords(index, true));
	return text;
}

void CheckBuffs(uint64_t now) {
	if (!StatusSupported() || !g_buffEndAlert) return;
	static constexpr auto states = [] {
		std::array<int, Generated::Buffs.size()> ids{};
		for (size_t i = 0; i < ids.size(); ++i) ids[i] = Generated::Buffs[i].entry.state;
		return ids;
	}();
	const auto active = NativeStatus::PlayerStates(states);
	if (!active) {
		g_buffs.Reset(); // no living player or failed read
		return;
	}
	const auto change = g_buffs.Update(*active, now);
	if (change.ended.empty() || !PlayScreen::InPlay()) return;
	if (g_buffEndAlert & BuffChime) LowLifeAudio::PlayBuffEnd();
	if (!(g_buffEndAlert & BuffSpeech)) return;
	for (const auto index : change.ended) {
		News::Note({.kind = News::Kind::EffectEnded, .words = [index]() -> std::string {
			const auto& buff = Generated::Buffs[index].entry;
			if (const auto active = NativeStatus::PlayerStates(std::array{static_cast<int>(buff.state)}); active && !active->empty()) return {}; // renewed
			const auto name = NativeSkillBar::SkillName(buff.skill);
			return Phrase::Formatted(Strings::Current().buffEnded, name.empty() ? Strings::Current().buffUnnamed : name);
		}, .about = BuffAbout + static_cast<uint32_t>(index)});
	}
}

void Watch(const D2RL::PluginContext* context, uint64_t now) {
	if (!StatusSupported()) return;
	if (const auto active = NativeStatus::PlayerStates(EffectStates)) {
		const auto change = g_effects.Update(*active, now);
		if (g_statusAlerts) AnnounceEffects(change);
	}
	if (const auto shrines = NativeStatus::PlayerStates(StatusEffects::ShrineStates)) {
		const bool blessed = !shrines->empty();
		if (g_blessed && *g_blessed && !blessed && g_statusAlerts) {
			AsyncLog::Info(context, "[vitals] shrine effect ended");
			// It can wait out a fight, and another shrine be touched meanwhile.
			News::Note({.kind = News::Kind::EffectEnded, .words = [] { return std::string(g_blessed.value_or(false) ? "" : Strings::Current().shrineEnded); },
				.about = ShrineAbout});
		}
		g_blessed = blessed;
	}
	// A stamina potion holds the bar full for a while; more potions add to that time.
	if (const auto potion = NativeStatus::PlayerStates(std::array{StatusEffects::StaminaPotionState})) {
		const bool frozen = !potion->empty();
		if (g_staminaFrozen && *g_staminaFrozen != frozen && g_statusAlerts) {
			AsyncLog::InfoF(context, "[vitals] stamina potion %s", frozen ? "began" : "ended");
			News::Note(News::Kind::StaminaPotion, frozen ? Strings::Current().staminaFrozen : Strings::Current().staminaNormal);
		}
		g_staminaFrozen = frozen;
	}
	// An antidote or thawing potion: said after the poison or cold it cured, once while its time runs.
	if (const auto potions = NativeStatus::PlayerStates(StatusEffects::FortifyStates)) {
		std::array<bool, StatusEffects::FortifyStates.size()> held{};
		for (const size_t i : *potions) held[i] = true;
		for (size_t i = 0; g_fortifiedBy && i < held.size(); ++i)
			if (held[i] && !(*g_fortifiedBy)[i]) g_fortifiedAt = now + StatusEffects::EndHoldMs;
		g_fortifiedBy = held;
	}
}

void SayFortified(const D2RL::PluginContext* context, uint64_t now) {
	if (g_fortifiedAt && now >= g_fortifiedAt && !g_effects.EndPending()) {
		g_fortifiedAt = 0;
		if (g_statusAlerts) {
			AsyncLog::Info(context, "[vitals] fortifying potion began");
			News::Note(News::Kind::Potion, Strings::Current().fortified);
		}
	}
}

void Pause() { g_buffs.Reset(); }

void Reset() {
	g_effects.Reset();
	g_buffs.Reset();
	g_blessed.reset();
	g_staminaFrozen.reset();
	g_fortifiedBy.reset();
	g_fortifiedAt = 0;
}
}

int BuffEndAlert() { return Status::g_buffEndAlert; }
void SetBuffEndAlert(int mode) {
	Status::g_buffEndAlert = std::clamp(mode, 0, BuffEndAlertLevels - 1);
	Status::g_buffs.Reset();
}
bool StatusAlerts() { return Status::g_statusAlerts; }
void SetStatusAlerts(bool enabled) { Status::g_statusAlerts = enabled; }
bool StatusEnds() { return Status::g_statusEnds; }
void SetStatusEnds(bool enabled) { Status::g_statusEnds = enabled; }
}
