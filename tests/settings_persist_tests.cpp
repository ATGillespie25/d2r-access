// The saved switches put back at start: a level its setting has no more.
#include "async_log.h"
#include "screen_reader.h"
#include "settings_groups.h"
#include "settings_persist.h"
#include "test_support.h"

#include <windows.h>

#include <filesystem>
#include <fstream>
#include <string>

using namespace D2RAccess;

namespace {
int level = 0, times = 0;
std::string swallowed;
}
namespace D2RAccess::SettingsMenu {
std::vector<SettingsList::Group> SettingGroups() {
	SettingsList::Entry entry;
	entry.key = "priority-tutorial";
	entry.levels = 3;
	entry.level = [] { return level; };
	entry.setLevel = [](int value) { ++times; if (value < 3) level = value; };
	entry.sayLevel = [](int value) { return "level " + std::to_string(value); };
	return {{"Speech priority", {entry}, {}}};
}
}
namespace D2RAccess::ScreenReader { void Swallow(std::string_view text, unsigned long long) { swallowed = text; } }
namespace D2RAccess::AsyncLog { void InfoF(const D2RL::PluginContext*, const char*, ...) noexcept {} }

int main() {
	const auto file = std::filesystem::temp_directory_path() / ("d2r-access-persist-" + std::to_string(GetCurrentProcessId()) + ".txt");
	std::ofstream(file) << "priority-tutorial=3\n";
	SettingsPersist::SetFile(file);
	for (uint64_t now = 1000; now < 10'000; now += 100) SettingsPersist::Tick(nullptr, now);
	std::filesystem::remove(file);
	Check(level == 2 && times == 1, "\"cannot be cut off\", which went on 2026-12-30, becomes the nearest level left");
	Check(swallowed == "level 2", "and that is what is put back without a word");
	Passed();
	return 0;
}
