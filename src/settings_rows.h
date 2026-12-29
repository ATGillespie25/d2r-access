#pragma once

#include "loop_pace.h"
#include "settings_list.h"
#include "sound_volume.h"
#include "speech_priority.h"
#include "speech_strings.h"

#include <string>
#include <vector>

// The rows of the Ctrl+S list that are more than a switch, and the names of its groups.
namespace D2RAccess::SettingsMenu {
// The groups of the settings list (a tester, 2026-10-13), in the order of
// Strings::Table::settingsGroups; the glossary is the last, the drop sounds a group inside it.
enum class SettingsGroup { Sounds, Enemies, Navigation, Items, Alerts, Controller, Glossary, Volumes, DropGlossary, SettingsMenu, LootFilter, LoopSpeeds, SpeechPriority, Count };
static_assert(static_cast<size_t>(SettingsGroup::Count) == Strings::SettingsGroupCount, "a name for every settings group");
static_assert(SpeechPriority::KindCount == Strings::SpeechPriorityKindCount && SpeechPriority::LevelCount == Strings::SpeechPriorityLevelCount,
	"a name for every kind of news and every priority");
static_assert(LoopPace::GroupCount == Strings::LoopPaceGroupCount, "a name for every loop pace group");

std::string GroupName(SettingsGroup group);

// Saved as a step: the keys change with the steps (-25 = quarters), so a step of
// an older grid is not read as one of these.
std::vector<SettingsList::Entry> Strengths();
SettingsList::Entry BuffEndAlert();
SettingsList::Entry ManaAlerts();
// Arrow keys, compass points or clock hours for every spoken direction (spoken_direction.h).
SettingsList::Entry DirectionStyle();
// How many units each click of the walk counts (a tester, 2026-10-20).
SettingsList::Entry StepClickInterval();
SettingsList::Entry ChargeChordMode();
SettingsList::Entry ItemSoundSet();
// A family's volume (sound_volume.h), from silent to double its configured level.
SettingsList::Entry Volume(const char* key, const char* Strings::Table::* format, SoundVolume::Family family);
// How fast one kind of pulsing loop repeats (the user, 2026-10-16).
SettingsList::Entry LoopSpeed(const char* key, LoopPace::Group group);
// The share of life under which the heartbeat sounds (a tester, 2026-10-15).
SettingsList::Entry LowLifeThreshold();
SettingsList::Entry DropSoundSpeed();
// How often the usable-corpse rattle repeats while corpses stay near (a tester, 2026-10-14).
SettingsList::Entry CorpseRepeat();
// The least equipment quality whose drop loop the loot filter keeps.
SettingsList::Entry LootEquipment();
// The least equipment quality said as it lands.
SettingsList::Entry DropSpeech();
// How far one kind of news may push past other speech: "Status effects ending: cuts in" (speech_priority.h).
SettingsList::Entry Priority(const char* key, SpeechPriority::Kind kind);
}
