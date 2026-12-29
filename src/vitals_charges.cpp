#include "vitals_parts.h"
#include "vitals_service.h"
#include "async_log.h"
#include "charge_chord.h"
#include "charge_tracker.h"
#include "generated/skill_states.h"
#include "native_skill_bar.h"
#include "native_status.h"
#include "screen_reader.h"
#include "speech_strings.h"
#include "vitals_text.h"

#include <algorithm>
#include <array>
#include <cstdio>
#include <span>
#include <string>
#include <vector>

namespace D2RAccess::VitalsService {
namespace Charges {
namespace {
using VitalsText::Append;
bool g_chargeAlerts = true;
ChargeTracker::Tracker g_charges;
bool g_chargeCountLogged = false; // the first charge state of a game is logged with its count

constexpr auto SkillStateIds = [] {
	std::array<int, Generated::SkillStates.size()> states{};
	for (size_t i = 0; i < states.size(); ++i) states[i] = Generated::SkillStates[i].state;
	return states;
}();

// The charge-up skills' rows of the generated table, and the stats holding their charges.
constexpr size_t ChargeSkillCount = [] {
	size_t count = 0;
	for (const auto& entry : Generated::SkillStates) count += entry.charges >= 0;
	return count;
}();
static_assert(ChargeSkillCount <= NativeStatus::MaxStats);
constexpr auto ChargeRows = [] {
	std::array<size_t, ChargeSkillCount> rows{};
	for (size_t i = 0, n = 0; i < Generated::SkillStates.size(); ++i)
		if (Generated::SkillStates[i].charges >= 0) rows[n++] = i;
	return rows;
}();
constexpr auto ChargeStats = [] {
	std::array<int, ChargeSkillCount> stats{};
	for (size_t i = 0; i < stats.size(); ++i) stats[i] = Generated::SkillStates[ChargeRows[i]].charges;
	return stats;
}();

// Newer news of a skill's charges replaces what still waits, so a quick string of blows never piles up.
void AnnounceCharges(const D2RL::PluginContext* context, const std::vector<ChargeTracker::Change>& changes) {
	std::string gained, lost;
	std::vector<uint32_t> gainedBy, lostBy;
	for (const auto& change : changes) {
		const std::string name = NativeSkillBar::SkillName(Generated::SkillStates[ChargeRows[change.index]].skill);
		if (name.empty()) continue;
		char phrase[160]{};
		if (change.count > 0) std::snprintf(phrase, sizeof(phrase), Strings::Current().chargesGained, name.c_str(), change.count);
		else std::snprintf(phrase, sizeof(phrase), Strings::Current().chargesLost, name.c_str());
		Append(change.count > 0 ? gained : lost, phrase);
		(change.count > 0 ? gainedBy : lostBy).push_back(static_cast<uint32_t>(change.index));
	}
	if (gained.empty() && lost.empty()) return;
	AsyncLog::InfoF(context, "[vitals] charges -> \"%s\" \"%s\"", gained.c_str(), lost.c_str());
	if (!gained.empty()) ScreenReader::Tell(gained, {"charges", std::move(gainedBy)});
	if (!lost.empty()) ScreenReader::Tell(lost, {"charges", std::move(lostBy)});
}

// The charge chord (charge_chord.h): struck with the most charges just gained, or held at the most any skill has.
void SoundCharges(const std::vector<ChargeTracker::Change>& changes, std::span<const int> counts, bool heard) {
	const auto mode = ChargeChord::CurrentMode();
	int notes = 0;
	if (mode == ChargeChord::Mode::Held) for (const int count : counts) notes = std::max(notes, count);
	ChargeChord::Hold(heard ? notes : 0);
	if (mode != ChargeChord::Mode::Struck || !heard) return;
	notes = 0;
	for (const auto& change : changes) notes = std::max(notes, change.count);
	if (notes) ChargeChord::Strike(notes);
}

// The first charge-up state of a game, with the stat read beside it: evidence that the stat holds the count.
void LogChargeCount(const D2RL::PluginContext* context, std::span<const int> counts) {
	if (g_chargeCountLogged) return;
	std::array<int, ChargeSkillCount> states{};
	for (size_t i = 0; i < states.size(); ++i) states[i] = Generated::SkillStates[ChargeRows[i]].state;
	const auto active = NativeStatus::PlayerStates(states);
	if (!active || active->empty()) return;
	g_chargeCountLogged = true;
	const size_t i = active->front();
	AsyncLog::InfoF(context, "[vitals] charge state %d on, stat %d reads %d", states[i], ChargeStats[i], counts[i]);
}
}

// "Prayer aura active. Tiger Strike charges: 2": the skills the game keeps running on the player.
std::string RunningSkills() {
	std::string text;
	const auto active = NativeStatus::PlayerStates(SkillStateIds);
	if (!active) return text;
	const auto charges = NativeStatus::PlayerStats(ChargeStats);
	const auto& strings = Strings::Current();
	for (const auto index : *active) {
		const auto& entry = Generated::SkillStates[index];
		const std::string name = NativeSkillBar::SkillName(entry.skill);
		if (name.empty()) continue;
		int held = 0;
		for (size_t i = 0; charges && i < ChargeRows.size(); ++i) if (ChargeRows[i] == index) held = charges->values[i];
		char phrase[160]{};
		if (held > 0) std::snprintf(phrase, sizeof(phrase), strings.chargesHeld, name.c_str(), held);
		else std::snprintf(phrase, sizeof(phrase), entry.aura ? strings.skillAuraActive : strings.skillActive, name.c_str());
		Append(text, phrase);
	}
	return text;
}

void Watch(const D2RL::PluginContext* context, uint64_t now, bool cuesHeard) {
const bool chargeChord = ChargeChord::CurrentMode() != ChargeChord::Mode::Off;
const auto charges = StatusSupported() && (g_chargeAlerts || chargeChord) ? NativeStatus::PlayerStats(ChargeStats) : std::nullopt;
if (charges) {
	LogChargeCount(context, charges->values);
	const auto changes = g_charges.Update(charges->values, charges->swinging, now);
	if (g_chargeAlerts) AnnounceCharges(context, changes);
	SoundCharges(changes, charges->values, cuesHeard);
} else {
	g_charges.Reset();
	ChargeChord::Hold(0);
}
}

void Pause() { ChargeChord::Hold(0); }

void Reset() {
	g_charges.Reset();
	g_chargeCountLogged = false;
}

void HudGone() {
	Reset();
	Pause();
}
}

bool ChargeAlerts() { return Charges::g_chargeAlerts; }
void SetChargeAlerts(bool enabled) { Charges::g_chargeAlerts = enabled; }
}
