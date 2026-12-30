#include "settings_menu.h"

#include "async_log.h"
#include "entity_cue_audio.h"
#include "input_direction.h"
#include "menu_parts.h"
#include "pad_filter.h"
#include "screen_reader.h"
#include "settings_groups.h"
#include "settings_list.h"
#include "settings_persist.h"
#include "settings_rows.h"
#include "sound_glossary.h"
#include "speech_strings.h"

#include <D2RLPlugin/context.h>

#include <atomic>
#include <filesystem>
#include <string>
#include <vector>

namespace D2RAccess::SettingsMenu {
namespace {
using Play::Command;

constexpr uint64_t SettingsIdleMs = 30000; // a settings list left open and unused closes itself

const D2RL::PluginContext* g_context = nullptr;
// While the settings list is open the reading keys (or the pad's right stick)
// step through it and Space changes a switch; closed, Space is the game's.
std::atomic<bool> g_settingsOpen{false};
SettingsList::Menu g_settings;
Strings::Language g_settingsLanguage{};
bool g_settingsBuilt = false;
std::atomic<bool> g_settingsRestart{false};

// The switches, then the sound glossary: sounds to hear, nothing to save.
SettingsList::Menu BuildSettings() {
	auto groups = SettingGroups();
	groups.push_back({GroupName(SettingsGroup::Glossary), SoundGlossary::Entries(),
		{{GroupName(SettingsGroup::DropGlossary), SoundGlossary::DropEntries(), {}}}});
	SettingsList::Menu menu(std::move(groups), Strings::Current().settingsOpened, Strings::Current().settingsClosed);
	menu.SetGroupFormat(Strings::Current().settingsSubmenu);
	return menu;
}

// Going round sounds no different from any step; a stop knocks.
void Knock() {
	if (g_settings.LastEdge() == SettingsList::Edge::Stopped) EntityCueAudio::Play(EntityCueAudio::Sound::Edge, {});
}

void Say(const std::string& text) {
	if (text.empty()) return;
	AsyncLog::InfoF(g_context, "[keyboard] settings: %s", text.c_str());
	ScreenReader::Speak(text, true);
}
}

// The list's own behaviour, in a group of its own (a tester, 2026-10-14).
SettingsList::Group ListBehaviourGroup() {
	using T = Strings::Table;
	const auto phrase = [](const char* T::* on, const char* T::* off) {
		return [on, off](bool state) { return std::string(Strings::Current().*(state ? on : off)); };
	};
	return {GroupName(SettingsGroup::SettingsMenu), {
		{[] { return g_settingsRestart.load(); }, [](bool on) { g_settingsRestart = on; }, phrase(&T::settingsRestartOn, &T::settingsRestartOff), false, "settings-list-restart"},
	}};
}

// Every switch and setting kept between sessions, by group.
std::vector<SettingsList::Group> SettingGroups() {
	return {SoundsGroup(), VolumesGroup(), LoopSpeedsGroup(), EnemiesGroup(), NavigationGroup(), ItemsGroup(), AlertsGroup(),
		SpeechPriorityGroup(), ControllerGroup(), ListBehaviourGroup(), LootFilterGroup()};
}

bool IsOpen() { return g_settingsOpen.load(); }

// True when the command was the list's and is spent.
bool Handle(Command command, uint64_t now) {
	if (!g_settingsBuilt || g_settingsLanguage != Strings::Selected()) {
		const bool open = g_settings.Open();
		g_settings = BuildSettings();
		g_settingsLanguage = Strings::Selected();
		g_settingsBuilt = true;
		if (open) (void)g_settings.Toggle(now);
	}
	std::string text;
	bool spent = true;
	g_settings.SetRestart(g_settingsRestart.load());
	if (command == Command::Settings) text = g_settings.Toggle(now);
	else if (!g_settings.Open()) spent = false;
	else if (command == Command::SettingsChange) text = g_settings.Enter(now);
	else if (command == Command::SettingsBack) text = g_settings.Back(now);
	else if (command == Command::SettingsLower || command == Command::SettingsRaise)
		text = g_settings.Change(now, command == Command::SettingsLower ? -1 : 1);
	else if (command == Command::ReadPrevious || command == Command::ReadFirst || command == Command::ReadNext
		|| command == Command::ReadLast) {
		const bool back = command == Command::ReadPrevious || command == Command::ReadFirst;
		text = g_settings.Step(back ? -1 : 1, now, MenuParts::Wrap());
		Knock();
	} else spent = false;
	if (!spent) text = g_settings.Expire(now, SettingsIdleMs);
	g_settingsOpen = g_settings.Open();
	PadFilter::SetSettingsOpen(g_settingsOpen);
	SettingsPersist::Tick(g_context, now);
	Say(text);
	return spent;
}

void Arrow(GridJump::Direction direction, bool held, uint64_t now) {
	using GridJump::Direction;
	if (!g_settingsOpen.load()) return;
	const int delta = direction == Direction::Up || direction == Direction::Left ? -1 : 1;
	if (direction == Direction::Left || direction == Direction::Right) return Say(g_settings.Slide(delta, now, held));
	Say(g_settings.Step(delta, now, MenuParts::Wrap(), held));
	Knock();
}

void Jump(bool last, uint64_t now) {
	if (!g_settingsOpen.load()) return;
	Say(g_settings.Jump(last, now));
}

// The pad's Ctrl+S, Page Up/Down, Space, Backspace and Shift+Space: BACK+RB opens
// and shuts the list, in play (where the pad filter keeps that RB from the game)
// or to shut it anywhere, and while it is open the right stick steps through it
// (up, down), opens a group or changes a switch (right) and goes back to the
// groups (left) before the scanner or a menu can take the push; LB and RB, kept
// from the game while it is open, lower and raise a setting. Every press is taken
// every update, so an old one is never acted on.
Command PadCommand(bool inPlay) {
	using InputDirection::StickPush;
	if (InputDirection::TakeBackWithRb() && (inPlay || g_settingsOpen.load())) return Command::Settings;
	const bool lower = InputDirection::TakeShoulder(false), raise = InputDirection::TakeShoulder(true);
	// With the list shut, LB in play is the loot filter's, as sighted players tap it to filter the floor.
	if (!g_settingsOpen.load()) return lower && inPlay ? Command::LootFilter : Command::None;
	if (lower != raise) return lower ? Command::SettingsLower : Command::SettingsRaise;
	if (InputDirection::PeekRightStickPush() == StickPush::None) return Command::None;
	switch (InputDirection::TakeRightStickPush("settings")) {
	case StickPush::Up:   return Command::ReadPrevious;
	case StickPush::Down: return Command::ReadNext;
	case StickPush::Left:  return Command::SettingsBack;
	case StickPush::Right: return Command::SettingsChange;
	default: return Command::None;
	}
}

void Register(const D2RL::PluginContext* context) {
	g_context = context;
	if (context->pluginDirectory) SettingsPersist::SetFile(std::filesystem::path(context->pluginDirectory) / "d2r-access" / "settings.txt");
}

void Reset() {
	g_settingsOpen = false;
	g_settings = {};
	g_settingsBuilt = false;
	g_context = nullptr;
}
}
