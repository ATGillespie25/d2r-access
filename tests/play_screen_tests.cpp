#include "play_screen.h"
#include "native_ui.h"
#include "native_widgets.h"
#include "panel_state.h"
#include "test_support.h"

#include <algorithm>
#include <string>
#include <vector>

using namespace D2RAccess;
namespace {
struct Panel { std::string name; UiText::Surface surface; bool visible = true; };
std::vector<Panel> panels;
bool supported = true;
}
namespace D2RAccess::NativeUi {
std::vector<uintptr_t> Panels() {
	std::vector<uintptr_t> result;
	for (size_t i = 0; i < panels.size(); ++i) result.push_back(i + 1);
	return result;
}
bool Visible(uintptr_t panel) { return panels.at(panel - 1).visible; }
Type Classify(uintptr_t panel) { return {.surface = panels.at(panel - 1).surface}; }
}
namespace D2RAccess::NativeWidgets {
bool SupportsTree() { return supported; }
std::string ReadName(uintptr_t panel) { return panels.at(panel - 1).name; }
uintptr_t FindPanel(std::string_view name) {
	for (size_t i = 0; i < panels.size(); ++i) if (panels[i].name == name) return i + 1;
	return 0;
}
}
void Loading() {
	panels = {{"LoadScreenPanel", UiText::Surface::Other}};
	Check(!PlayScreen::Loading(), "a loading screen that was never opened is none");
	PanelState::Opened("LoadScreenPanel");
	Check(PlayScreen::Loading(), "it is up while the area loads");
	panels[0].visible = false;
	Check(!PlayScreen::Loading(), "one no longer shown is over, though its closing was missed");
	panels.clear();
	Check(!PlayScreen::Loading(), "and so is one that is gone");
	PanelState::Closed("LoadScreenPanel");
}
int main() {
	using State = PlayScreen::State;
	Loading();
	using Surface = UiText::Surface;
	Check(PlayScreen::Inspect(false) == State::Inactive, "inactive window has its own suspension reason");
	supported = false;
	Check(PlayScreen::Inspect(true) == State::Unavailable, "missing UI reader is distinct from a pause");
	supported = true;
	panels = {{"PauseLayoutGarden", Surface::Other}, {"SettingsPanel", Surface::Other},
		{"NpcDialogPanel", Surface::Menu}, {"ScrollSpeechPanel", Surface::Narrative},
		{"PlayerInventoryExpansionLayout", Surface::Other}, {"AutoMap", Surface::Other}};
	Check(PlayScreen::Inspect(true) == State::Playing, "preloaded visible pause and dialogue roots do not suspend gameplay");
	PanelState::Opened("PauseLayoutGarden");
	Check(PlayScreen::Inspect(true) == State::Paused, "opening the pause menu suspends cues");
	PanelState::Closed("PauseLayoutGarden");
	Check(PlayScreen::Inspect(true) == State::Playing, "closing pause resumes despite a retained native widget");
	PanelState::Opened("SettingsPanel");
	Check(PlayScreen::Inspect(true) == State::Paused, "open settings suspend cues");
	panels[1].visible = false;
	Check(PlayScreen::Inspect(true) == State::Playing, "a hidden closing panel does not prolong suspension");
	PanelState::Reset();
	PanelState::Opened("AutoMap");
	Check(PlayScreen::Inspect(true) == State::Playing, "the automap keeps unpaused sensing active");
	// PanelState settles where the messages and the game's list differ; play pauses and goes on as before it did.
	const auto settle = [](const std::vector<std::string>& shown) {
		(void)PanelState::Sync(shown, 1000);
		(void)PanelState::Sync(shown, 1000 + PanelState::SettleMs);
	};
	settle({"AutoMap", "NpcDialogPanel", "PauseLayoutGarden"});
	Check(PanelState::Active() == "PauseLayoutGarden" && PlayScreen::Inspect(true) == State::Playing, "a panel no message opened does not pause play");
	PanelState::Opened("NpcDialogPanel");
	settle({"AutoMap"});
	Check(std::ranges::find(PanelState::OpenPanels(), "NpcDialogPanel") == PanelState::OpenPanels().end()
		&& PlayScreen::Inspect(true) == State::Dialogue, "nor does the settled list let it go on while the game shows one a message opened");
	PanelState::Closed("NpcDialogPanel");
	Check(PlayScreen::Inspect(true) == State::Playing, "it goes on with the closing message");
	PanelState::Reset();
	// In keyboard mode the game opens no menu switcher with a menu.
	PanelState::Opened("PlayerInventoryExpansionLayout");
	Check(PlayScreen::Inspect(true) == State::Dialogue, "an open inventory is a menu with no menu switcher beside it");
	PanelState::Closed("PlayerInventoryExpansionLayout");
	Check(PlayScreen::Inspect(true) == State::Playing, "closing it resumes gameplay");
	Check(PlayScreen::MenuPanel("DropGoldModal") && PlayScreen::MenuPanel("SkillsTreePanel"), "a modal and the skill tree are menus");
	Check(!PlayScreen::MenuPanel("MiniMenuPanel") && !PlayScreen::MenuPanel("HUDPanel"), "the mini menu and the HUD are not");
	Check(!PlayScreen::MenuPanel("HireablesPanel") && PlayScreen::MenuPanel("HireMenuPanel"),
		"the mercenary's portrait is open for the whole game and is not a menu; the list of mercenaries to hire is");
	PanelState::Opened("NpcDialogPanel");
	Check(PlayScreen::Inspect(true) == State::Dialogue, "active NPC dialogue has a separate suspension reason");
	PanelState::Closed("NpcDialogPanel");
	Check(PlayScreen::Inspect(true) == State::Playing, "closing an NPC menu resumes gameplay");
	PanelState::Opened("ScrollSpeechPanel");
	Check(PlayScreen::Inspect(true) == State::Dialogue, "open narrative speech suspends cues");
	PanelState::Closed("ScrollSpeechPanel");
	Check(PlayScreen::Inspect(true) == State::Playing, "ending narrative speech resumes gameplay");
	// MEASURED 2026-09-27, 12:19 to 12:21: every panel the game opened while the
	// character stood in the camp with no menu up, the line of chat and the
	// automap among them. With one of them taken for a menu the arrows do not walk.
	PanelState::Reset();
	panels.clear();
	for (const char* name : {"LoadScreenPanel", "PanelBordersPanel", "TooltipsPanel", "HUDWarnings", "HUDPanel", "HUDMonsterHealth",
		"HUDLevelNames", "InGameMoviePlayerPanel", "HireablesPanel", "HUDMessagePanel", "MiniMenuPanel", "HelpButtonPanel",
		"ShowItemsPanel", "ChatPanel", "MessageLogPanel_800x600", "CandidateListPanel", "AutoMap"}) {
		const std::string_view panel = name;
		panels.push_back({name, panel == "HUDMessagePanel" ? Surface::NotificationFeed : panel == "HUDMonsterHealth" ? Surface::Target
			: panel == "HUDLevelNames" ? Surface::Area : Surface::Other});
		PanelState::Opened(name);
		Check(!PlayScreen::MenuPanel(name), name);
	}
	Check(PlayScreen::Inspect(true) == State::Playing, "with every panel of play open and no menu up the game is in play");
	PanelState::Reset();
	PanelState::MovieStarted();
	Check(PlayScreen::Inspect(true) == PlayScreen::State::Paused, "movie lifecycle pauses cues even without its transient panel");
	PanelState::MovieEnded();
	Check(PlayScreen::Inspect(true) == PlayScreen::State::Playing, "cinematic completion restores play");
	PanelState::MovieStarted();
	PanelState::Reset();
	Check(!PanelState::MoviePlaying(), "a new session clears movie state");
	// The Imbue panel is also the Orifice: the title the game gave it lasts while it is open.
	PanelState::Titled("ImbueItemsPanel", "Orifice");
	Check(PanelState::TitleOf("ImbueItemsPanel").empty(), "a panel not open keeps no title");
	PanelState::Opened("ImbueItemsPanel");
	PanelState::Titled("ImbueItemsPanel", "Orifice");
	Check(PanelState::TitleOf("ImbueItemsPanel") == "Orifice", "an open panel keeps the title it was given");
	PanelState::Closed("ImbueItemsPanel");
	Check(PanelState::TitleOf("ImbueItemsPanel").empty(), "its close forgets it: Charsi's opening is Imbue again");
	Passed();
}
