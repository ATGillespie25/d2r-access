#pragma once

#include "settings_list.h"

#include <vector>

namespace D2RAccess::SettingsMenu {
// Every switch and setting of the list kept between sessions, by group and in the list's order.
std::vector<SettingsList::Group> SettingGroups();

// The groups it is made of.
SettingsList::Group SoundsGroup();
SettingsList::Group VolumesGroup();
SettingsList::Group LoopSpeedsGroup();
SettingsList::Group EnemiesGroup();
SettingsList::Group NavigationGroup();
SettingsList::Group ItemsGroup();
SettingsList::Group AlertsGroup();
SettingsList::Group SpeechPriorityGroup();
SettingsList::Group ControllerGroup();
SettingsList::Group ListBehaviourGroup(); // settings_menu.cpp, which owns what it switches
SettingsList::Group LootFilterGroup();
}
