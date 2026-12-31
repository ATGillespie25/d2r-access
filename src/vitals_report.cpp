#include "vitals_parts.h"
#include "vitals_service.h"
#include "async_log.h"
#include "entity_cue_service.h"
#include "entity_cues.h"
#include "localization.h"
#include "native_entities.h"
#include "native_memory.h"
#include "native_status.h"
#include "native_widgets.h"
#include "news.h"
#include "screen_reader.h"
#include "speech_strings.h"
#include "tutorial.h"
#include "vitals_text.h"

#include <windows.h>
#include <cstdio>
#include <string>
#include <vector>

namespace D2RAccess::VitalsService {
namespace {
using VitalsText::Append;
bool g_experienceReport = true, g_lifeExperience = false, g_minionReport = false;
// The mercenary in BACK+X, off since BACK+RT says it (a tester, 2026-10-14).
bool g_mercenaryReport = false;
// The player's running skills (auras, armours, shapes) in BACK+X, an option (a tester, 2026-10-17).
bool g_skillReport = true;

// The summons, when switched into the report (a long list for a summoner: BACK+RT
// steps through them instead), then a Necromancer's usable corpses nearby.
std::string Minions(const D2RL::PluginContext* context) {
	const auto& strings = Strings::Current();
	std::string text;
	uint32_t id = 0;
	if (!Party::LocalPlayer(id)) return {};
	if (g_minionReport) {
		std::vector<uint32_t> ids;
		for (const auto& entry : Party::Summons(id, ids)) Append(text, entry.text);
		AsyncLog::InfoF(context, "[vitals] minions: %zu pets -> \"%s\"", ids.size(), text.c_str());
	}
	if (const auto usable = NativeEntities::LastUsableCorpses(); usable.skillReady && usable.playerId == id
		&& usable.readMs + EntityCues::CorpsesFreshMs >= GetTickCount64()) {
		const auto count = EntityCues::CorpsesWithin(usable.player, usable.corpses, EntityCueService::Range());
		Append(text, VitalsText::Percent(strings.usableCorpses, static_cast<int>(count)));
	}
	return text;
}

// "Experience N percent to level M", empty at the highest level or when it cannot be read.
std::string ExperienceSentence(const D2RL::PluginContext* context) {
	const auto experience = StatusSupported() ? NativeStatus::PlayerExperience() : std::nullopt;
	if (!experience) return {};
	AsyncLog::InfoF(context, "[vitals] experience level=%d total=%llu start=%llu next=%llu percent=%d maximum=%d",
		experience->level, static_cast<unsigned long long>(experience->total), static_cast<unsigned long long>(experience->levelStart),
		static_cast<unsigned long long>(experience->nextLevel), experience->percent, experience->maximum);
	if (experience->maximum || experience->percent < 0) return {};
	char phrase[100]{};
	std::snprintf(phrase, sizeof(phrase), Strings::Current().experienceToLevel, experience->percent, experience->level + 1);
	return phrase;
}
}

void Report(const D2RL::PluginContext* context, Asked what) {
	Tutorial::Post(Tutorial::Signal::Vitals);
	const auto& strings = Strings::Current();
	const NativeMemory::ReadScope scope;
	if (!NativeWidgets::IsAvailable() || !NativeWidgets::FindPanel(HudPanel)) {
		// Outside a game the orbs do not exist at all.
		AsyncLog::Info(context, "[vitals] report: no HUD");
		ScreenReader::Speak(strings.unavailable, true);
		return;
	}
	const auto life = Orbs::Life(), mana = Orbs::Mana();
	AsyncLog::InfoF(context, "[vitals] report life=%d mana=%d", Orbs::PercentOf(life), Orbs::PercentOf(mana));
	if (what == Asked::Life || what == Asked::Mana) {
		const bool wantsLife = what == Asked::Life;
		const auto& orb = wantsLife ? life : mana;
		// Z with Ctrl+S life-experience on: the experience too, which only the controller's report said (a tester, 2026-12-08).
		const std::string experience = wantsLife && g_lifeExperience ? ExperienceSentence(context) : std::string();
		if (orb) {
			std::string text = VitalsText::Asked(wantsLife ? strings.vitalsLife : strings.vitalsMana, *orb, strings);
			// The keyboard has no other key that says what is on the player.
			if (wantsLife) Append(text, Status::ActiveEffects());
			Append(text, experience);
			ScreenReader::Speak(text, true);
			Orbs::Told(wantsLife ? Orbs::PercentOf(life) : -1, wantsLife ? -1 : Orbs::PercentOf(mana));
			if (wantsLife) News::Told(News::Kind::Effect);
		} else {
			ScreenReader::Speak(wantsLife ? strings.lifeUnknown : strings.manaUnknown, true);
			Orbs::HintOrbText(context, wantsLife ? 1U : 2U, true);
			if (!experience.empty()) ScreenReader::Speak(experience, false);
		}
		return;
	}
	const unsigned missing = (life ? 0U : 1U) | (mana ? 0U : 2U);
	std::string text;
	if (life) Append(text, VitalsText::Asked(strings.vitalsLife, *life, strings));
	if (mana) Append(text, VitalsText::Asked(strings.vitalsMana, *mana, strings));
	// Read now, not from the tracker: the report answers with the announcements off too.
	Append(text, Status::ActiveEffects());
	Append(text, Equipment::DurabilityReport(context));
	Append(text, Equipment::AmmoReport(context));
	if (const auto movement = StatusSupported() ? NativeStatus::PlayerMovement() : std::nullopt) {
		const int stamina = Movement::StaminaPercent(*movement);
		if (stamina >= 0 && stamina < 100) Append(text, VitalsText::Percent(strings.staminaPercent, stamina));
	}
	if (StatusSupported() && g_mercenaryReport) {
		const auto mercenary = NativeStatus::MercenaryLife();
		if (mercenary) {
			if (mercenary->lifePercent >= 0) Append(text, VitalsText::Percent(strings.mercenaryLife, mercenary->lifePercent));
			if (mercenary->level > 0) Append(text, Party::MercenaryLevel(mercenary->level));
		}
	}
	Append(text, Minions(context));
	if (StatusSupported() && g_skillReport) Append(text, Charges::RunningSkills());
	// The bar between the orbs a sighted player always sees (a tester, 2026-10-13).
	if (g_experienceReport) Append(text, ExperienceSentence(context));
	// Asked for, so it interrupts: the player is waiting for this answer.
	// With nothing at all to report, what could not be read is the answer.
	if (text.empty() && missing) Append(text, missing & 1U ? strings.lifeUnknown : strings.manaUnknown);
	if (!text.empty()) ScreenReader::Speak(text, true);
	Orbs::Told(Orbs::PercentOf(life), Orbs::PercentOf(mana));
	using News::Kind;
	for (const auto told : {Kind::Effect, Kind::Ammunition, Kind::Broken, Kind::Worn}) News::Told(told);
	Orbs::HintOrbText(context, missing, true);
}

bool ExperienceReport() { return g_experienceReport; }
void SetExperienceReport(bool enabled) { g_experienceReport = enabled; }
bool LifeExperience() { return g_lifeExperience; }
void SetLifeExperience(bool enabled) { g_lifeExperience = enabled; }
bool MinionsReported() { return g_minionReport; }
void SetMinionsReported(bool enabled) { g_minionReport = enabled; }
bool SkillsReported() { return g_skillReport; }
void SetSkillsReported(bool enabled) { g_skillReport = enabled; }
bool MercenaryReported() { return g_mercenaryReport; }
void SetMercenaryReported(bool enabled) { g_mercenaryReport = enabled; }
}
