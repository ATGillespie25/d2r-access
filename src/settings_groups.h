#pragma once

#include "settings_list.h"

#include <vector>

namespace D2RAccess::SettingsMenu {
// Every switch and setting of the list kept between sessions, by group and in the list's order.
std::vector<SettingsList::Group> SettingGroups();
}
