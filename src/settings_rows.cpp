#include "settings_rows.h"

#include "charge_chord.h"
#include "drops.h"
#include "entity_cue_audio.h"
#include "entity_cue_service.h"
#include "entity_cues.h"
#include "ground_item_service.h"
#include "ground_items.h"
#include "item_audio.h"
#include "percent_steps.h"
#include "radar_config.h"
#include "speech_strings.h"
#include "spoken_direction.h"
#include "step_counter.h"
#include "vitals.h"
#include "vitals_service.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <functional>
#include <iterator>

namespace D2RAccess::SettingsMenu {
namespace {
// Pan and pitch strength steps: a quarter of the compiled 100 from none to
// RadarConfig::MaxStrengthPercent (the tester's request, 2026-10-13).
constexpr int StrengthStepPercent = PercentSteps::Step;
constexpr int StrengthLevels = static_cast<int>(RadarConfig::MaxStrengthPercent) / StrengthStepPercent + 1;
constexpr int StrengthPercent(int level) { return std::clamp(level, 0, StrengthLevels - 1) * StrengthStepPercent; }
static_assert(RadarConfig::MaxStrengthPercent % StrengthStepPercent == 0);

// A strength of a sound family as a setting of several values: `get` and `set`
// trade the scale the audio module uses (1 = as compiled).
SettingsList::Entry Strength(const char* key, const char* Strings::Table::* format,
	std::function<double()> get, std::function<void(double)> set) {
	SettingsList::Entry entry;
	entry.key = key;
	entry.levels = StrengthLevels;
	entry.level = [get] {
		const double percent = get() * RadarConfig::NeutralStrengthPercent;
		return std::clamp(static_cast<int>(std::lround(percent / StrengthStepPercent)), 0, StrengthLevels - 1);
	};
	entry.setLevel = [set](int level) { set(static_cast<double>(StrengthPercent(level)) / RadarConfig::NeutralStrengthPercent); };
	entry.sayLevel = [format](int level) {
		char phrase[160]{};
		std::snprintf(phrase, sizeof(phrase), Strings::Current().*format, StrengthPercent(level));
		return std::string(phrase);
	};
	return entry;
}
}

// Saved as a step: the keys change with the steps (-25 = quarters), so a step of
// an older grid is not read as one of these.
std::vector<SettingsList::Entry> Strengths() {
	return {
		Strength("enemy-pan-25", &Strings::Table::enemyPanStrength, EntityCueAudio::PanScale,
			[](double scale) { EntityCueAudio::SetStrength(scale, EntityCueAudio::PitchScale()); }),
		Strength("enemy-pitch-25", &Strings::Table::enemyPitchStrength, EntityCueAudio::PitchScale,
			[](double scale) { EntityCueAudio::SetStrength(EntityCueAudio::PanScale(), scale); }),
		// "-half": 100 became half the old spread, so an old step is not read as one of these.
		Strength("item-pan-half-25", &Strings::Table::itemPanStrength, ItemAudio::PanScale, ItemAudio::SetPanScale),
	};
}

SettingsList::Entry BuffEndAlert() {
	static_assert(Strings::BuffEndAlertWords == VitalsService::BuffEndAlertLevels);
	SettingsList::Entry entry;
	entry.key = "buff-end-alert";
	entry.levels = VitalsService::BuffEndAlertLevels;
	entry.level = VitalsService::BuffEndAlert;
	entry.setLevel = VitalsService::SetBuffEndAlert;
	entry.sayLevel = [](int level) { return std::string(Strings::Current().buffEndAlerts[static_cast<size_t>(level)]); };
	return entry;
}

SettingsList::Entry ManaAlerts() {
	static_assert(Strings::ManaAlertWords == Vitals::ManaAlertLevels, "a phrase for every mana alert level");
	SettingsList::Entry entry;
	entry.key = "mana-alerts";
	entry.levels = Vitals::ManaAlertLevels;
	entry.level = VitalsService::ManaAlerts;
	entry.setLevel = VitalsService::SetManaAlerts;
	entry.sayLevel = [](int level) { return std::string(Strings::Current().manaAlerts[static_cast<size_t>(level)]); };
	return entry;
}

SettingsList::Entry DirectionStyle() {
	SettingsList::Entry entry;
	entry.key = "direction-style";
	entry.levels = static_cast<int>(SpokenDirection::Style::Count);
	entry.level = [] { return static_cast<int>(SpokenDirection::CurrentStyle()); };
	entry.setLevel = [](int level) { SpokenDirection::SetStyle(static_cast<SpokenDirection::Style>(level)); };
	entry.sayLevel = [](int level) { return std::string(Strings::Current().directionStyles[static_cast<size_t>(level)]); };
	return entry;
}

SettingsList::Entry StepClickInterval() {
	SettingsList::Entry entry;
	entry.key = "step-click-interval";
	entry.levels = static_cast<int>(std::size(StepCounter::Intervals));
	entry.level = GroundItemService::StepInterval;
	entry.setLevel = GroundItemService::SetStepInterval;
	entry.sayLevel = [](int level) {
		char phrase[160]{};
		std::snprintf(phrase, sizeof(phrase), Strings::Current().stepClickInterval, StepCounter::Intervals[static_cast<size_t>(level)]);
		return std::string(phrase);
	};
	return entry;
}

SettingsList::Entry ChargeChordMode() {
	static_assert(Strings::ChargeChordModeCount == static_cast<size_t>(ChargeChord::Mode::Count), "a phrase for every charge chord mode");
	SettingsList::Entry entry;
	entry.key = "charge-chord";
	entry.levels = static_cast<int>(ChargeChord::Mode::Count);
	entry.level = ChargeChord::ModeLevel;
	entry.setLevel = ChargeChord::SetModeLevel;
	entry.sayLevel = [](int level) { return std::string(Strings::Current().chargeChordModes[static_cast<size_t>(level)]); };
	return entry;
}

SettingsList::Entry ItemSoundSet() {
	static_assert(Strings::ItemSoundSetCount == static_cast<size_t>(GroundItems::SoundSet::Count), "a phrase for every item sound set");
	SettingsList::Entry entry;
	entry.key = "item-sound-set";
	entry.levels = static_cast<int>(GroundItems::SoundSet::Count);
	entry.level = GroundItems::ItemSoundSet;
	entry.setLevel = GroundItems::SetItemSoundSet;
	entry.sayLevel = [](int level) { return std::string(Strings::Current().itemSoundSets[static_cast<size_t>(level)]); };
	return entry;
}

SettingsList::Entry Volume(const char* key, const char* Strings::Table::* format, SoundVolume::Family family) {
	SettingsList::Entry entry;
	entry.key = key;
	entry.levels = static_cast<int>(SoundVolume::Percents.size());
	entry.level = [family] { return SoundVolume::Of(family).Get(); };
	entry.setLevel = [family](int level) { SoundVolume::Of(family).Set(level); };
	entry.sayLevel = [format](int level) {
		char phrase[160]{};
		std::snprintf(phrase, sizeof(phrase), Strings::Current().*format, SoundVolume::Percents[static_cast<size_t>(level)]);
		return std::string(phrase);
	};
	return entry;
}

SettingsList::Entry LoopSpeed(const char* key, LoopPace::Group group) {
	SettingsList::Entry entry;
	entry.key = key;
	entry.levels = static_cast<int>(LoopPace::Percents.size());
	entry.level = [group] { return LoopPace::Setting(group).load(); };
	entry.setLevel = [group](int level) { LoopPace::Setting(group) = std::clamp(level, 0, static_cast<int>(LoopPace::Percents.size()) - 1); };
	entry.sayLevel = [group](int level) {
		char phrase[200]{};
		std::snprintf(phrase, sizeof(phrase), Strings::Current().loopSpeed, Strings::Current().loopPaceNames[static_cast<size_t>(group)],
			LoopPace::Percents[static_cast<size_t>(level)]);
		return std::string(phrase);
	};
	return entry;
}

SettingsList::Entry LowLifeThreshold() {
	SettingsList::Entry entry;
	entry.key = "low-life-below";
	entry.levels = static_cast<int>(std::size(Vitals::LowLifeThresholds));
	entry.level = VitalsService::LowLifeLevel;
	entry.setLevel = VitalsService::SetLowLifeLevel;
	entry.sayLevel = [](int level) {
		char phrase[160]{};
		std::snprintf(phrase, sizeof(phrase), Strings::Current().lowLifeBelow, Vitals::LowLifeThresholds[static_cast<size_t>(level)]);
		return std::string(phrase);
	};
	return entry;
}

SettingsList::Entry DropSoundSpeed() {
	SettingsList::Entry entry;
	entry.key = "drop-sound-speed";
	entry.levels = static_cast<int>(ItemAudio::DropSpeedPercents.size());
	entry.level = ItemAudio::DropSpeedLevel;
	entry.setLevel = ItemAudio::SetDropSpeedLevel;
	entry.sayLevel = [](int level) {
		char phrase[160]{};
		std::snprintf(phrase, sizeof(phrase), Strings::Current().dropSoundSpeed, ItemAudio::DropSpeedPercents[static_cast<size_t>(level)]);
		return std::string(phrase);
	};
	return entry;
}

SettingsList::Entry CorpseRepeat() {
	SettingsList::Entry entry;
	entry.key = "corpse-interval"; // milliseconds; "corpse-repeat" saved seconds
	entry.levels = static_cast<int>(EntityCues::CorpseRepeatMs.size());
	entry.level = EntityCueService::CorpseRepeatLevel;
	entry.setLevel = EntityCueService::SetCorpseRepeatLevel;
	entry.sayLevel = [](int level) {
		const int ms = EntityCues::CorpseRepeatMs[static_cast<size_t>(level)];
		if (!ms) return std::string(Strings::Current().corpseRepeatOnce);
		char phrase[160]{};
		std::snprintf(phrase, sizeof(phrase), Strings::Current().corpseRepeatEvery, ms);
		return std::string(phrase);
	};
	return entry;
}

SettingsList::Entry LootEquipment() {
	static_assert(Strings::LootEquipmentCount == static_cast<size_t>(GroundItems::EquipmentLoops::Count), "a phrase for every equipment level");
	SettingsList::Entry entry;
	entry.key = "loot-equipment";
	entry.levels = static_cast<int>(GroundItems::EquipmentLoops::Count);
	entry.level = [] { return static_cast<int>(GroundItems::LootFilter::Equipment()); };
	entry.setLevel = [](int level) { GroundItems::LootFilter::SetEquipment(static_cast<GroundItems::EquipmentLoops>(level)); };
	entry.sayLevel = [](int level) { return std::string(Strings::Current().lootEquipment[static_cast<size_t>(level)]); };
	return entry;
}

SettingsList::Entry DropSpeech() {
	static_assert(Strings::DropSpeechCount == static_cast<size_t>(Drops::Level::Count), "a phrase for every drop speech level");
	SettingsList::Entry entry;
	entry.key = "drop-speech";
	entry.levels = static_cast<int>(Drops::Level::Count);
	entry.level = GroundItemService::DropSpeech;
	entry.setLevel = GroundItemService::SetDropSpeech;
	entry.sayLevel = [](int level) { return std::string(Strings::Current().dropSpeech[static_cast<size_t>(level)]); };
	return entry;
}

SettingsList::Entry Priority(const char* key, SpeechPriority::Kind kind) {
	SettingsList::Entry entry;
	entry.key = key;
	entry.levels = SpeechPriority::LevelCount;
	entry.level = [kind] { return static_cast<int>(SpeechPriority::Get(kind)); };
	entry.setLevel = [kind](int level) { SpeechPriority::Set(kind, static_cast<SpeechPriority::Level>(level)); };
	entry.sayLevel = [kind](int level) {
		const auto& strings = Strings::Current();
		char text[300]{};
		std::snprintf(text, sizeof(text), strings.speechPriority, strings.speechPriorityKinds[static_cast<size_t>(kind)],
			strings.speechPriorityLevels[static_cast<size_t>(level)]);
		return std::string(text);
	};
	return entry;
}

std::string GroupName(SettingsGroup group) { return Strings::Current().settingsGroups[static_cast<size_t>(group)]; }
}
