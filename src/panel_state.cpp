#include "panel_state.h"

#include <algorithm>
#include <atomic>
#include <chrono>
#include <string>
#include <utility>
#include <vector>

namespace D2RAccess::PanelState {

namespace {

struct Panel {
	std::string name;
	bool told = false;   // open by the messages
	bool open = false;
	bool shown = false;  // in the game's last list
	bool shut = false;   // a message closed it, and the game has not hidden it since
	uint64_t since = 0;  // since when the game's list says other than `open`; 0 while it does not
};
// In the order they opened.
std::vector<Panel>       g_panels;
// The names of the open ones and of the told ones, kept because they are asked for many times an update.
std::vector<std::string> g_open, g_told;
// Runtime titles of open panels, by panel.
std::vector<std::pair<std::string, std::string>> g_titles;
// When the cinematic started, in steady-clock ticks; 0 when none plays. Read from the input
// callbacks as well as the ticks.
std::atomic<int64_t>     g_movieStart{0};
unsigned                 g_changes = 0;
// A cinematic still "playing" this long after it started lost its end message: the longest act
// video is 427 s (d2intro). The keys and cues it holds must not stay held for good.
constexpr auto MovieLimit = std::chrono::minutes(8);

int64_t Now() {
	return std::chrono::steady_clock::now().time_since_epoch().count();
}

// Panels that are open without being a menu, by the names the layouts give them.
constexpr std::string_view NotMenus[] = {
	"TooltipsPanel", "PanelBordersPanel", "BlockingPanel", "MiniMenuPanel", "HelpButtonPanel", "AutoMap", "ChatPanel",
	"FocusManager", "GlobalData", "SaveIndicatorPanel", "NotificationPanel", "LoadScreenPanel", "MainMenuLoadingPanel",
	"LobbyBackgroundPanel", "DismissibleTooltipPanel", "TutorialTooltip", "EmoteWheelPanel", "ClickCatcher",
	"InGameMoviePlayerPanel", "MoviePlayerPanel", "ControllerOverlay", "UISwitcher", "EndGameTimerPanel",
	// MEASURED 2026-09-27, open through a whole game: the mercenary's portrait,
	// the list of an input method's candidates, the names of items on the ground.
	"HireablesPanel", "CandidateListPanel", "ShowItemsPanel",
	// Drawn behind the help screen, opened with it (log of 2026-11-02).
	"HelpPanelBackground",
};
// The message log, by the start of its name: it has one layout for each size of the old screen.
constexpr std::string_view MessageLog = "MessageLogPanel";

constexpr std::string_view LoadScreen = "LoadScreenPanel";

auto Find(std::string_view panel) {
	return std::ranges::find(g_panels, panel, &Panel::name);
}

void List() {
	std::erase_if(g_panels, [](const Panel& panel) { return !panel.told && !panel.open && !panel.shown; });
	g_open.clear();
	g_told.clear();
	for (const auto& panel : g_panels) {
		if (panel.open) g_open.push_back(panel.name);
		if (panel.told) g_told.push_back(panel.name);
	}
}

void ToTop(std::vector<Panel>::iterator panel) {
	std::rotate(panel, panel + 1, g_panels.end());
}

// Whether the panel is as the messages have it, or as the game does. True when the game's word has just won.
bool Overrule(Panel& panel, uint64_t now) {
	panel.shut = panel.shut && panel.shown;
	if (panel.told && panel.shown) {
		panel.open = true;
		panel.since = 0;
	} else if (panel.open == panel.shown || panel.shut || NotMenu(panel.name)) panel.since = 0;
	else if (!panel.since) panel.since = std::max<uint64_t>(now, 1);
	else if (now - panel.since >= SettleMs) {
		panel.open = panel.shown;
		panel.since = 0;
		return true;
	}
	return false;
}

}

void Opened(std::string_view panel) {
	auto it = Find(panel);
	if (it == g_panels.end()) it = g_panels.insert(it, {.name = std::string(panel)});
	if (!it->told || !it->open) ++g_changes;
	it->told = it->open = true;
	it->shut = false;
	it->since = 0;
	ToTop(it);
	List();
}

bool Hud(std::string_view panel) {
	return panel.starts_with("HUD") || panel == "PaladinAuraPanel";
}

bool NotMenu(std::string_view panel) {
	return Hud(panel) || panel.starts_with(MessageLog) || std::ranges::find(NotMenus, panel) != std::end(NotMenus);
}

bool Closed(std::string_view panel) {
	const auto it = Find(panel);
	if (it == g_panels.end()) return false;
	// Of the told ones: the game may have hidden it already, and its closing is still news.
	const bool wasTop = !g_told.empty() && g_told.back() == panel;
	if (it->told || it->open) ++g_changes;
	it->told = it->open = false;
	it->shut = true;
	it->since = 0;
	std::erase_if(g_titles, [&](const auto& titled) { return titled.first == panel; });
	List();
	return wasTop;
}

Overruled Sync(const std::vector<std::string>& shown, uint64_t now) {
	const auto show = [](Panel& panel, bool now) { if (std::exchange(panel.shown, now) != now && !Hud(panel.name)) ++g_changes; };
	for (auto& panel : g_panels) show(panel, std::ranges::find(shown, panel.name) != shown.end());
	for (const auto& name : shown)
		if (Find(name) == g_panels.end()) show(g_panels.emplace_back(Panel{.name = name}), true);
	Overruled result;
	if (MoviePlaying() || std::ranges::find(g_told, LoadScreen) != g_told.end()) {
		for (auto& panel : g_panels) panel.since = 0;
		List();
		return result;
	}
	for (auto& panel : g_panels)
		if (Overrule(panel, now)) (panel.open ? result.opened : result.closed).push_back(panel.name);
	for (const auto& name : result.opened) ToTop(Find(name)); // it opened now, as far as anyone was told
	List();
	return result;
}

std::string_view Active() {
	return g_open.empty() ? std::string_view {} : std::string_view(g_open.back());
}

const std::vector<std::string>& OpenPanels() {
	return g_open;
}

const std::vector<std::string>& Told() {
	return g_told;
}

void Titled(std::string_view panel, std::string_view title) {
	std::erase_if(g_titles, [&](const auto& titled) { return titled.first == panel; });
	if (std::ranges::find(g_open, panel) != g_open.end() && !title.empty()) g_titles.emplace_back(panel, title);
}

std::string TitleOf(std::string_view panel) {
	const auto it = std::ranges::find_if(g_titles, [&](const auto& titled) { return titled.first == panel; });
	return it == g_titles.end() ? std::string {} : it->second;
}

void MovieStarted() {
	g_movieStart = std::max<int64_t>(Now(), 1);
}

void MovieEnded() {
	g_movieStart = 0;
}

bool MoviePlaying() {
	const int64_t start = g_movieStart.load();
	return start != 0 && std::chrono::steady_clock::duration(Now() - start) < MovieLimit;
}

unsigned Changes() { return g_changes; }

void Reset() {
	g_panels.clear();
	List();
	g_titles.clear();
	g_movieStart = 0;
}

bool Unsettled(uint64_t now) {
	return std::ranges::any_of(g_panels, [now](const Panel& panel) { return panel.since && now < panel.since + SettleMs; });
}
}
