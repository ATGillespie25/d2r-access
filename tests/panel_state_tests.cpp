#include "panel_state.h"
#include "test_support.h"

#include <algorithm>
#include <string>
#include <vector>

// The messages and the game's list as they came in the live log of 2026-12-29, 18:08 to 18:10, and the ways they
// could come apart that it does not show.
namespace {
using namespace D2RAccess;
using Names = std::vector<std::string>;
uint64_t now = 1000;
std::vector<std::string> tops; // each panel that came to be the top one, as a reader sees it

Names Without(Names names, const std::string& name) { std::erase(names, name); return names; }
Names With(Names names, const std::string& name) { names.push_back(name); return names; }
bool Open(std::string_view name) { return std::ranges::find(PanelState::OpenPanels(), name) != PanelState::OpenPanels().end(); }
void OpenAll(const Names& names) { for (const auto& name : names) PanelState::Opened(name); }
// An update of the game's 60 a second, with what the game shows in it.
PanelState::Overruled Update(const Names& shown, uint64_t after = 16) {
	now += after;
	const auto result = PanelState::Sync(shown, now);
	if (const std::string top(PanelState::Active()); tops.empty() || tops.back() != top) tops.push_back(top);
	return result;
}
void Updates(const Names& shown, uint64_t ms) { for (const uint64_t end = now + ms; now < end;) Update(shown); }
void Begin() {
	PanelState::Reset();
	tops.clear();
}

const Names Play{"HUDWarnings", "HUDMonsterHealth", "HUDLevelNames", "HUDMessagePanel", "PanelBordersPanel", "MiniMenuPanel", "HUDPanel",
	"FocusManager", "TooltipsPanel", "InGameMoviePlayerPanel"};

void EnterGame() {
	Begin();
	// 18:08:32: the main menu.
	OpenAll({"TooltipsPanel", "MainMenuPanel", "MainMenuButtonRibbon", "CharacterSelectPanel", "MainMenuLinks"});
	Updates({"TooltipsPanel", "MainMenuPanel", "MainMenuButtonRibbon", "CharacterSelectPanel", "MainMenuLinks", "FocusManager"}, 1000);
	// 18:08:34.749: a game is entered. The one message is UnloadAll, which names no panel; an update sees them gone.
	Update({"FocusManager"});
	OpenAll({"LoadScreenPanel", "PanelBordersPanel", "TooltipsPanel", "HUDWarnings", "HUDPanel", "HUDMonsterHealth", "HUDLevelNames",
		"InGameMoviePlayerPanel", "HireablesPanel", "HUDMessagePanel", "HUDPanel", "MiniMenuPanel", "HelpButtonPanel"});
	PanelState::Closed("HelpButtonPanel");
	// 18:08:35.978: the first update, 1.2 s on, and the 2.4 s of the load screen.
	Update(With(Play, "LoadScreenPanel"), 1219);
	Updates(With(Play, "LoadScreenPanel"), 2400);
	PanelState::Closed("LoadScreenPanel"); // UnloadPanel
	Updates(Play, 600);
}

void MainMenuLeavesTheGame() {
	EnterGame();
	Check(!Open("MainMenuPanel") && !Open("MainMenuButtonRibbon") && !Open("CharacterSelectPanel") && !Open("MainMenuLinks"),
		"in a game the main menu's panels are gone, though no message closed them");
	Check(std::ranges::find(PanelState::Told(), "MainMenuPanel") != PanelState::Told().end(), "the messages alone still have them");
	Check(PanelState::Active() == "MiniMenuPanel" && tops.back() == "MiniMenuPanel", "the top panel is the one of play");
	Check(Open("HireablesPanel") && !Open("FocusManager"), "what is no menu goes by the messages: a mercenary's portrait hidden, and a manager no message names");
}

void InGame() {
	EnterGame();
	// 18:08:39.564 to 18:09:53.737, each window and its closing with nothing over it.
	for (const char* name : {"QuestLogPanelExpansion", "WaypointsPanelExpansion", "CharacterStatsPanel", "PlayerInventoryExpansionLayout",
		"SkillsTreePanel", "SkillSelect", "NpcDialogPanel"}) {
		tops.clear();
		PanelState::Opened(name);
		Check(PanelState::Active() == name, "a panel is open with its message, before the game has done it");
		const auto overruled = Update(With(Play, name));
		Updates(With(Play, name), 1500);
		Check(overruled.opened.empty() && tops == Names{name}, "and comes to the top once");
		Check(PanelState::Closed(name), "its closing is the top panel's");
		Check(!Open(name), "and closes it at once");
		Updates(Play, 1500);
		Check(tops == Names{name, "MiniMenuPanel"}, "once");
	}
	// 18:09:28: the shop, with messages closing what was never open.
	tops.clear();
	OpenAll({"NpcDialogPanel", "VendorPanelLayout", "PlayerInventoryExpansionLayout"});
	Updates(With(With(With(Play, "NpcDialogPanel"), "VendorPanelLayout"), "PlayerInventoryExpansionLayout"), 2000);
	Check(PanelState::Closed("PlayerInventoryExpansionLayout") && !PanelState::Closed("DropGoldModal") && !PanelState::Closed("BankExpansionLayout")
		&& PanelState::Closed("VendorPanelLayout") && !PanelState::Closed("VendorPanelLayout") && PanelState::Closed("NpcDialogPanel"),
		"each that was open closes once");
	Updates(Play, 1000);
	Check(tops == Names{"PlayerInventoryExpansionLayout", "MiniMenuPanel"}, "and stays closed");
	// 18:09:41: the pause menu and the options' tabs.
	tops.clear();
	const Names paused = With(Without(Play, "MiniMenuPanel"), "PauseLayoutGarden");
	PanelState::Closed("MiniMenuPanel");
	PanelState::Opened("PauseLayoutGarden");
	Updates(paused, 4000);
	OpenAll({"SettingsPanel", "VideoOptionsPanel"});
	Updates(With(With(paused, "SettingsPanel"), "VideoOptionsPanel"), 1000);
	Check(!PanelState::Closed("SkillsTreePanel") && PanelState::Closed("VideoOptionsPanel"), "a tab closes");
	PanelState::Opened("SoundOptionsPanel");
	Updates(With(With(paused, "SettingsPanel"), "SoundOptionsPanel"), 1000);
	Check(!PanelState::Closed("SettingsPanel") && PanelState::Closed("SoundOptionsPanel"), "a window closed under its tab is no news");
	Updates(paused, 1000);
	Check(tops == Names{"PauseLayoutGarden", "VideoOptionsPanel", "SoundOptionsPanel", "PauseLayoutGarden"}, "each at the top once");
	// 18:09:53.868: everything unloaded but the mini menu, an update, then the main menu 15 ms on.
	PanelState::Closed("PauseLayoutGarden");
	for (const auto& name : Play) PanelState::Closed(name);
	Update({"FocusManager"});
	PanelState::Reset();
	OpenAll({"TooltipsPanel", "MainMenuPanel", "MainMenuLoadingPanel", "MainMenuLinks"});
	Update({"MainMenuPanel", "MainMenuLinks", "FocusManager", "TooltipsPanel", "MainMenuLoadingPanel"});
	Check(PanelState::OpenPanels() == Names{"TooltipsPanel", "MainMenuPanel", "MainMenuLoadingPanel", "MainMenuLinks"}, "the main menu, in the order it opened");
}

// The game's list an update behind the messages, or longer.
void Behind() {
	EnterGame();
	tops.clear();
	PanelState::Opened("QuestLogPanelExpansion");
	Update(Play);
	Check(tops == Names{"QuestLogPanelExpansion"}, "a panel the game does not show yet is open all the same");
	Updates(Play, PanelState::SettleMs - 100);
	Updates(With(Play, "QuestLogPanelExpansion"), 1000);
	Check(tops == Names{"QuestLogPanelExpansion"}, "and is not dropped and taken back as the game catches up");
	Updates(Play, 100);
	Updates(With(Play, "QuestLogPanelExpansion"), 1000);
	Check(tops == Names{"QuestLogPanelExpansion"}, "nor when the game hides it for a moment");
	PanelState::Closed("QuestLogPanelExpansion");
	Updates(With(Play, "QuestLogPanelExpansion"), 3000);
	Check(tops == Names{"QuestLogPanelExpansion", "MiniMenuPanel"}, "a closed one that is still drawn for a while is not opened again");
	PanelState::Opened("QuestLogPanelExpansion");
	PanelState::Closed("QuestLogPanelExpansion");
	Update(With(Play, "QuestLogPanelExpansion"));
	Updates(Play, 1000);
	Check(tops == Names{"QuestLogPanelExpansion", "MiniMenuPanel"}, "nor one opened and closed between two updates");
	Update(Play, 5000);
	PanelState::Opened("SkillsTreePanel");
	Update(Play, 5000);
	Check(Open("SkillsTreePanel"), "one long gap between updates is not the game's word against it");
	PanelState::Closed("SkillsTreePanel");
}

// The messages lost.
void Lost() {
	EnterGame();
	tops.clear();
	PanelState::Opened("ImbueItemsPanel");
	Updates(With(Play, "ImbueItemsPanel"), 1000);
	Update(Play);
	Check(Open("ImbueItemsPanel"), "a menu the game no longer shows stays for a moment");
	Check(PanelState::Unsettled(now), "the game's word is owed");
	now += PanelState::SettleMs;
	const auto overruled = Update(Play);
	Check(overruled.closed == Names{"ImbueItemsPanel"} && !Open("ImbueItemsPanel"), "and is then closed without a message");
	Check(!PanelState::Unsettled(now), "and owed nothing once it won");
	PanelState::Opened("BankExpansionLayout");
	Update(With(With(Play, "ImbueItemsPanel"), "BankExpansionLayout"));
	Check(Open("ImbueItemsPanel") && PanelState::Active() == "BankExpansionLayout", "shown again before any message, it is back at once and in its place");
	PanelState::Closed("BankExpansionLayout");
	Updates(Play, 1000);
	Check(!Open("ImbueItemsPanel") && PanelState::Closed("ImbueItemsPanel"), "a message that comes late is still its closing");

	const Names cube = With(Play, "HoradricCubeLayout");
	Update(cube);
	Check(!Open("HoradricCubeLayout"), "a menu no message opened waits: loaded panels may be shown for a moment");
	now += PanelState::SettleMs;
	Check(Update(cube).opened == Names{"HoradricCubeLayout"} && PanelState::Active() == "HoradricCubeLayout", "then it is open, on top");
	Check(std::ranges::find(PanelState::Told(), "HoradricCubeLayout") == PanelState::Told().end(), "but not by the messages");
	PanelState::Opened("BankExpansionLayout");
	Check(PanelState::Active() == "BankExpansionLayout", "what opens later is over it");
	Check(PanelState::Closed("BankExpansionLayout") && !PanelState::Closed("HoradricCubeLayout") && !Open("HoradricCubeLayout"), "and a message closes it");
	Updates(cube, 1000);
	Check(!Open("HoradricCubeLayout"), "until the game has hidden it once");
}

// A cinematic and the load screen hide what is open without closing it.
void Hidden() {
	EnterGame();
	PanelState::Opened("CinematicsModal");
	Updates(With(Play, "CinematicsModal"), 1000);
	tops.clear();
	PanelState::MovieStarted();
	Updates({"FocusManager"}, 60000);
	Check(Open("CinematicsModal"), "a menu is still open behind a cinematic");
	PanelState::MovieEnded();
	Update({"FocusManager"});
	Updates(With(Play, "CinematicsModal"), 1000);
	Check(tops == Names{"CinematicsModal"}, "and is not opened again after it");
	PanelState::Opened("LoadScreenPanel");
	Updates({"FocusManager", "LoadScreenPanel"}, 3000);
	PanelState::Closed("LoadScreenPanel");
	Update({"FocusManager"});
	Updates(With(Play, "CinematicsModal"), 1000);
	Check(tops == Names{"CinematicsModal", "LoadScreenPanel", "CinematicsModal"}, "the same with a load screen");
}

// Without the game's list nothing is ever overruled.
void MessagesAlone() {
	Begin();
	OpenAll({"MainMenuPanel", "MainMenuLinks", "HUDPanel", "QuestLogPanelExpansion", "CharacterStatsPanel"});
	Check(!PanelState::Closed("QuestLogPanelExpansion") && PanelState::Active() == "CharacterStatsPanel", "a close under another panel");
	PanelState::Opened("MainMenuPanel");
	Check(PanelState::OpenPanels() == Names{"MainMenuLinks", "HUDPanel", "CharacterStatsPanel", "MainMenuPanel"} && PanelState::Told() == PanelState::OpenPanels(),
		"the messages are the panels, one opened again on top");
	Check(PanelState::Closed("MainMenuPanel") && PanelState::Active() == "CharacterStatsPanel", "the top one closed uncovers the one before");
}
}

int main() {
	MainMenuLeavesTheGame();
	InGame();
	Behind();
	Lost();
	Hidden();
	MessagesAlone();
	Passed();
}
