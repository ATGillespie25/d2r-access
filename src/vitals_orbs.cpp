#include "vitals_parts.h"
#include "vitals_service.h"
#include "async_log.h"
#include "localization.h"
#include "low_life_audio.h"
#include "native_status.h"
#include "native_widgets.h"
#include "news.h"
#include "screen_reader.h"
#include "speech_strings.h"
#include "vitals_text.h"

#include <algorithm>
#include <atomic>
#include <cstdio>
#include <iterator>
#include <span>
#include <string>
#include <vector>

namespace D2RAccess::VitalsService {
namespace Orbs {
namespace {
// The game's own HUD widgets: HUDPanelHD.json declares HealthBall and ManaBall
// as AttributeBallWidgets, each carrying the ValueDisplay text box the game
// fills while the matching "show orb text" gameplay option is on.
const std::string LifePath[] = {"HealthBall", "ValueDisplay"};
const std::string ManaPath[] = {"ManaBall", "ValueDisplay"};
// Those two options, named by the keys the game's own widget catalogue uses
// for them (src/generated/panel_widgets.h), so the hint speaks their real
// on-screen labels in the player's language.
constexpr const char* LifeOrbTextOption = "OptionsMenuShowLifeOrbText";
constexpr const char* ManaOrbTextOption = "OptionsMenuShowManaOrbText";
Vitals::ManaAlerts g_manaAlerts = Vitals::ManaAlerts::Low;
unsigned g_hintedMask = 0;
Vitals::Alerts g_alerts;
Vitals::OrbAvailability g_orbAvailability;
Vitals::LowLife g_lowLife;
std::atomic<bool> g_lowLifeSound{true};
std::atomic<int> g_lowLifeLevel{Vitals::DefaultLowLifeLevel};
bool g_orbSourcesLogged = false;

std::optional<Vitals::Orb> ReadOrb(std::span<const std::string> path) {
	auto orb = Vitals::ParseOrb(NativeWidgets::TextAt(HudPanel, path));
	if (orb && orb->maximum <= 0) orb.reset();
	return orb;
}
int ReadPercent(std::span<const std::string> path) { return PercentOf(ReadOrb(path)); }

// The player's stats, for an orb whose text the game is not showing (a player, 2026-11-03).
std::optional<NativeStatus::Orbs> OrbStats() {
	return StatusSupported() ? NativeStatus::PlayerOrbs() : std::nullopt;
}

constexpr int StatPoint = 256; // the game keeps life and mana in 1/256ths of a point
}

int PercentOf(const std::optional<Vitals::Orb>& orb) { return orb ? Vitals::Percent(orb->current, orb->maximum) : -1; }

std::optional<Vitals::Orb> Life() {
	if (const auto shown = ReadOrb(LifePath)) return shown;
	const auto orbs = OrbStats();
	return orbs && orbs->maxLife >= StatPoint ? std::optional(Vitals::Orb{orbs->life / StatPoint, orbs->maxLife / StatPoint}) : std::nullopt;
}

std::optional<Vitals::Orb> Mana() {
	if (const auto shown = ReadOrb(ManaPath)) return shown;
	const auto orbs = OrbStats();
	return orbs && orbs->maxMana >= StatPoint ? std::optional(Vitals::Orb{orbs->mana / StatPoint, orbs->maxMana / StatPoint}) : std::nullopt;
}

// Once a game: what each source says, so a log shows a game hiding the text or the two disagreeing.
void LogSources(const D2RL::PluginContext* context) {
	const auto orbs = OrbStats();
	if (g_orbSourcesLogged || !orbs || orbs->maxLife <= 0) return;
	g_orbSourcesLogged = true;
	AsyncLog::InfoF(context, "[vitals] orbs: text life=%d mana=%d, stats life=%d mana=%d", ReadPercent(LifePath), ReadPercent(ManaPath),
		Vitals::Percent(orbs->life, orbs->maxLife), Vitals::Percent(orbs->mana, orbs->maxMana));
}

Vitals::Alert Update(int life, int mana) { return g_alerts.Update(life, mana, g_manaAlerts); }
void Told(int life, int mana) {
	g_alerts.Told(life, mana);
	if (life >= 0) News::Told(News::Kind::Life, News::OwnLife);
	if (mana >= 0) News::Told(News::Kind::Life, News::OwnMana);
}

// Says which orb value is unavailable, in text and stats alike, after persistent absence or
// an explicit report request. The labels come from the game's current locale.
void HintOrbText(const D2RL::PluginContext* context, unsigned missing, bool force) {
	if (!missing || (!force && missing == g_hintedMask)) return;
	const auto life = Localization::Text(LifeOrbTextOption);
	const auto mana = Localization::Text(ManaOrbTextOption);
	if (((missing & 1U) && life.empty()) || ((missing & 2U) && mana.empty())) {
		if (force) AsyncLog::InfoF(context, "[vitals] orb values unreadable mask=%u, and the options' names too", missing);
		return;
	}
	g_hintedMask = missing;
	char phrase[300]{};
	if (missing == 3U)
		std::snprintf(phrase, sizeof(phrase), Strings::Current().vitalsOrbTextMissing, life.c_str(), mana.c_str());
	else
		std::snprintf(phrase, sizeof(phrase), Strings::Current().vitalsOrbTextMissingOne,
			(missing & 1U) ? life.c_str() : mana.c_str());
	AsyncLog::InfoF(context, "[vitals] orb values unreadable mask=%u", missing);
	// Asked for, it answers the key; otherwise it is news.
	if (force) ScreenReader::Speak(phrase, false);
	else News::Note(News::Kind::Mod, phrase);
}

void HintUnavailable(const D2RL::PluginContext* context, int life, int mana) {
	HintOrbText(context, g_orbAvailability.Update(life >= 0, mana >= 0));
}

void SoundLowLife(const D2RL::PluginContext* context, int life, bool cuesHeard) {
	const bool heard = g_lowLifeSound.load() && cuesHeard;
	const int threshold = Vitals::LowLifeThresholds[static_cast<size_t>(g_lowLifeLevel.load())];
	bool started = false;
	LowLifeAudio::Play(g_lowLife.Update(heard ? life : -1, threshold, &started));
	if (started) AsyncLog::InfoF(context, "[vitals] low life %d%% at or under %d%%", life, threshold);
}

void Announce(const D2RL::PluginContext* context, const Vitals::Alert& alert) {
	if (!alert.Any()) return;
	const auto& strings = Strings::Current();
	AsyncLog::InfoF(context, "[vitals] alert life=%d mana=%d danger=%d", alert.life, alert.mana, alert.danger);
	// Only the player's own life running out cuts in.
	if (alert.danger && News::On(News::Topic::LifeAlerts)) {
		ScreenReader::Danger(VitalsText::Percent(strings.vitalsLife, alert.life));
		News::Told(News::Kind::Life, News::OwnLife);
	} else if (alert.life >= 0) {
		News::Note({.kind = News::Kind::Life, .words = [format = strings.vitalsLife, fell = alert.life] {
			return VitalsText::Fallen(format, Vitals::LifeSteps, fell, PercentOf(Life())); }, .about = News::OwnLife, .rank = 1});
	}
	if (alert.mana >= 0)
		News::Note({.kind = News::Kind::Life, .words = [format = strings.vitalsMana, fell = alert.mana] {
			const bool low = g_manaAlerts != Vitals::ManaAlerts::All;
			return VitalsText::Fallen(format, low ? std::span<const int>(Vitals::ManaLowSteps) : std::span<const int>{}, fell, PercentOf(Mana()));
		}, .about = News::OwnMana});
}

void Pause() {
	g_lowLife.Reset();
	LowLifeAudio::Play(false);
}

void Reset() {
	g_alerts.Reset();
	g_orbAvailability.Reset();
	g_hintedMask = 0;
}

void HudGone() {
	Reset();
	Pause();
	g_orbSourcesLogged = false;
}
}

bool LowLifeSound() { return Orbs::g_lowLifeSound; }
void SetLowLifeSound(bool enabled) { Orbs::g_lowLifeSound = enabled; }
int LowLifeLevel() { return Orbs::g_lowLifeLevel; }
void SetLowLifeLevel(int level) { Orbs::g_lowLifeLevel = std::clamp(level, 0, static_cast<int>(std::size(Vitals::LowLifeThresholds)) - 1); }
int ManaAlerts() { return static_cast<int>(Orbs::g_manaAlerts); }
void SetManaAlerts(int level) {
	Orbs::g_manaAlerts = static_cast<Vitals::ManaAlerts>(std::clamp(level, 0, Vitals::ManaAlertLevels - 1));
}
}
