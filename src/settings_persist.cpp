#include "settings_persist.h"

#include "async_log.h"
#include "ground_items.h"
#include "item_audio.h"
#include "percent_steps.h"
#include "screen_reader.h"
#include "settings_groups.h"
#include "settings_store.h"
#include "sound_volume.h"

#include <D2RLPlugin/context.h>

#include <array>
#include <map>
#include <string>
#include <utility>
#include <vector>

namespace D2RAccess::SettingsPersist {
namespace {
// The same switches as one list, for keeping them between sessions.
std::vector<SettingsList::Entry> SettingEntries() {
	std::vector<SettingsList::Entry> entries;
	for (auto& group : SettingsMenu::SettingGroups()) for (auto& entry : group.entries) entries.push_back(std::move(entry));
	return entries;
}


// The saved switches are put back at start one at a time, each once the one
// before has taken: some share one command. What each says as
// it is put back is not spoken. After that a change of any switch, from the
// list or from its own key, is written within a second; a switch never
// changed keeps what the file has, even one that did not take this session.
constexpr uint64_t SettingTakeMs = 2000;   // how long a switch put back may take before the next
constexpr uint64_t SettingQuietMs = 5000;  // how long its own announcement is listened for
constexpr uint64_t SettingCheckMs = 1000;  // how often the switches are looked at for a change
std::filesystem::path g_settingsFile;
std::vector<SettingsList::Entry> g_switches;
std::map<std::string, int> g_saved;
std::vector<std::pair<size_t, int>> g_restore;
size_t g_restoreAt = 0;
uint64_t g_restoreSince = 0, g_settingsCheck = 0;
std::vector<int> g_seen;
bool g_settingsLoaded = false;

// The percent settings saved before they all moved in quarters (2026-10-14), by
// their levels then, so a file saved before keeps each value it had.
constexpr std::array OldVolumePercents{0, 25, 50, 75, 100, 125, 150, 200};
constexpr std::array OldDropSpeedPercents{50, 75, 100, 150, 200, 300};
constexpr const char* QuarterStepsKey = "quarter-steps";

template<size_t Old, size_t New>
void ToQuarters(const char* key, const std::array<int, Old>& old, const std::array<int, New>& now) {
	const auto found = g_saved.find(key);
	if (found == g_saved.end() || found->second < 0 || static_cast<size_t>(found->second) >= Old) return;
	const int level = PercentSteps::LevelOf(now, old[static_cast<size_t>(found->second)]);
	if (level >= 0) found->second = level;
}

void SavedToQuarters() {
	if (g_saved.contains(QuarterStepsKey)) return;
	for (const char* key : {"enemy-volume", "item-volume"})
		ToQuarters(key, OldVolumePercents, SoundVolume::Percents);
	ToQuarters("drop-sound-speed", OldDropSpeedPercents, ItemAudio::DropSpeedPercents);
	g_saved[QuarterStepsKey] = 1;
}
}

void SetFile(std::filesystem::path file) { g_settingsFile = std::move(file); }

void Tick(const D2RL::PluginContext* context, uint64_t now) {
	if (g_settingsFile.empty()) return;
	if (!g_settingsLoaded) {
		g_settingsLoaded = true;
		g_switches = SettingEntries();
		if (const auto text = SettingsStore::Load(g_settingsFile)) g_saved = SettingsStore::Decode(*text);
		// The two item sound switches became one set (2026-10-13): a file saved before keeps its choice.
		if (!g_saved.contains("item-sound-set")) {
			if (g_saved["last-epoch-sounds"] == 1) g_saved["item-sound-set"] = static_cast<int>(GroundItems::SoundSet::LastEpoch);
			g_saved.erase("last-epoch-sounds");
		}
		SavedToQuarters();
		// The settings list's own end setting became the one for all menus (2026-12-30).
		if (const auto stops = g_saved.find("settings-list-stops"); stops != g_saved.end()) {
			g_saved.try_emplace("menu-wrap", stops->second ? 0 : 1);
			g_saved.erase(stops);
		}
		// How news could cut in: every kind is on or off since 2026-12-30, and none of these was off.
		std::erase_if(g_saved, [](const auto& saved) { return saved.first.starts_with("priority-"); });
		for (size_t i = 0; i < g_switches.size(); ++i)
			if (const auto found = g_switches[i].key ? g_saved.find(g_switches[i].key) : g_saved.end();
				found != g_saved.end()) {
				if (g_switches[i].Value() != found->second) g_restore.push_back({i, found->second});
			}
		AsyncLog::InfoF(context, "[settings] %zu saved, %zu to put back, file %s", g_saved.size(), g_restore.size(),
			g_settingsFile.string().c_str());
	}
	if (g_restoreAt < g_restore.size()) {
		const auto [index, value] = g_restore[g_restoreAt];
		const auto& entry = g_switches[index];
		if (!g_restoreSince) {
			ScreenReader::Swallow(entry.Say(value), now + SettingQuietMs);
			entry.Put(value);
			g_restoreSince = now;
			AsyncLog::InfoF(context, "[settings] put back %s=%d", entry.key, value);
			return;
		}
		if (entry.Value() != value && now - g_restoreSince < SettingTakeMs) return;
		if (entry.Value() != value) AsyncLog::InfoF(context, "[settings] %s did not take", entry.key);
		++g_restoreAt;
		g_restoreSince = 0;
		return;
	}
	if (now < g_settingsCheck) return;
	g_settingsCheck = now + SettingCheckMs;
	bool changed = false;
	if (g_seen.empty()) {
		for (const auto& entry : g_switches) g_seen.push_back(entry.Value());
		return;
	}
	for (size_t i = 0; i < g_switches.size(); ++i) {
		const int value = g_switches[i].Value();
		if (value == g_seen[i]) continue;
		g_seen[i] = value;
		if (g_switches[i].key) { g_saved[g_switches[i].key] = value; changed = true; }
	}
	if (!changed) return;
	const bool saved = SettingsStore::Save(g_settingsFile, SettingsStore::Encode(g_saved));
	AsyncLog::InfoF(context, "[settings] %s %zu switches", saved ? "saved" : "could not save", g_saved.size());
}
bool Owes() { return g_restoreAt < g_restore.size(); }
}
