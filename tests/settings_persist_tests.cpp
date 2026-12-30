// The saved switches put back at start: what is said unasked, and the levels it had before it was on or off.
#include "async_log.h"
#include "screen_reader.h"
#include "settings_groups.h"
#include "settings_persist.h"
#include "test_support.h"

#include <windows.h>

#include <filesystem>
#include <fstream>
#include <string>
#include <vector>

using namespace D2RAccess;

namespace {
bool quests = true, tutorial = true;
std::vector<std::string> swallowed;
}
namespace D2RAccess::SettingsMenu {
std::vector<SettingsList::Group> SettingGroups() {
	const auto entry = [](const char* key, bool& on) {
		return SettingsList::Entry{.on = [&on] { return on; }, .set = [&on](bool value) { on = value; },
			.say = [key](bool value) { return std::string(key) + (value ? " on" : " off"); }, .key = key};
	};
	return {{"Announcements", {entry("news-quest-updates", quests), entry("news-tutorial", tutorial)}, {}}};
}
}
namespace D2RAccess::ScreenReader { void Swallow(std::string_view text, unsigned long long) { swallowed.emplace_back(text); } }
namespace D2RAccess::AsyncLog { void InfoF(const D2RL::PluginContext*, const char*, ...) noexcept {} }

int main() {
	const auto file = std::filesystem::temp_directory_path() / ("d2r-access-persist-" + std::to_string(GetCurrentProcessId()) + ".txt");
	std::ofstream(file) << "priority-tutorial=0\nnews-quest-updates=0\n";
	SettingsPersist::SetFile(file);
	for (uint64_t now = 1000; now < 10'000; now += 100) SettingsPersist::Tick(nullptr, now);
	std::filesystem::remove(file);
	Check(tutorial, "0 was \"waits its turn\" before 2026-12-30, and that is on");
	Check(!quests, "a kind switched off stays off");
	Check(swallowed == std::vector<std::string>{"news-quest-updates off"}, "and is put back without a word");
	Passed();
	return 0;
}
