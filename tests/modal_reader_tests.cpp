#include <windows.h>

#include "character_stats_reader.h"
#include "control_hints.h"
#include "loader_notifications.h"
#include "modal_reader.h"
#include "native_ui.h"
#include "native_widgets.h"
#include "panel_state.h"
#include "screen_reader.h"
#include "test_support.h"

#include <string>
#include <vector>

namespace {
using namespace D2RAccess;
struct Spoken { std::string text; bool interrupt; };
std::vector<Spoken> speech;
std::string active;
UiText::Snapshot tree;
constexpr uintptr_t Panel = 1;
bool promptShown = false;
bool panelEnabled = true;
NativeUi::Focus gameFocus;
std::string promptText;

void Node(int parent, UiText::Kind kind, std::string name, std::string text = {}) {
	tree.nodes.push_back({static_cast<uintptr_t>(tree.nodes.size() + 1), parent, kind, std::move(name), {}, std::move(text)});
}
}

unsigned long long urgedUntil = 0; // when the last urgent phrase stops holding others back
std::vector<std::string> below; // the panels open under the active one, oldest first
namespace D2RAccess::PanelState {
void Opened(std::string_view name) { below.push_back(active); active = name; }
bool Closed(std::string_view name) {
	if (active != name || below.empty()) return false;
	active = below.back();
	below.pop_back();
	return true;
}
std::string_view Active() { return active; }
const std::vector<std::string>& OpenPanels() {
	static std::vector<std::string> open;
	open = below;
	open.push_back(active);
	return open;
}
bool NotMenu(std::string_view panel) { return panel == "MiniMenuPanel" || panel == "HelpPanelBackground"; }
}
bool aHeld = false;
namespace D2RAccess::InputDirection { bool FaceButtonHeld(FaceButton button) { return button == FaceButton::A && aHeld; } bool padPlayed = false; bool PadPlayed() { return padPlayed; } }
namespace D2RAccess::NativeUi {
Focus GameFocus() { return gameFocus; }
std::optional<bool> Enabled(uintptr_t) { return panelEnabled; }
bool Visible(uintptr_t) { return promptShown; }
std::string ButtonCaption(uintptr_t) { return {}; }
UiText::Snapshot Snapshot(uintptr_t, uintptr_t, uintptr_t) { return tree; }
}
namespace D2RAccess::NativeWidgets {
uintptr_t FindPanel(std::string_view) { return Panel; }
uintptr_t FindChild(uintptr_t, std::string_view name) { return name == "InputPrompt" || name == "MainText" ? 7 : 0; }
std::string ReadText(uintptr_t) { return promptText; }
}
namespace D2RAccess::Localization { std::string Text(std::string_view key) { return key == "KeyboardTitleScreenPrompt" ? "Press Any Key to Begin" : ""; } }
namespace D2RAccess::CharacterStatsReader { bool Owns(std::string_view panel) { return panel == "CharacterStatsPanel"; } }
namespace D2RAccess::ScreenReader { void Speak(std::string_view text, bool interrupt) { speech.push_back({std::string(text), interrupt}); } void Tell(std::string_view text, const News& news) { Speak(text, news.interrupt); }
void Urge(std::string_view text, unsigned long long until) { Speak(text, true); urgedUntil = until; } }
namespace D2RAccess::AsyncLog { void InfoF(const D2RL::PluginContext*, const char*, ...) noexcept {} }
bool autoDetail = false;
namespace D2RAccess::AutoDetail { bool Enabled() { return autoDetail; } bool ControlTooltips() { return true; } }

int main() {
	using UiText::Kind;
	// The delete-character modal: a prompt the player answers with a button.
	active = "DeleteCharacterModal";
	Node(-1, Kind::Other, "DeleteCharacterModal");
	Node(0, Kind::Text, "Prompt", "Delete this character?");
	ModalReader::Tick(nullptr);
	Check(speech.size() == 1 && speech[0].text == "Delete this character?", "a focusless panel reads what it shows");
	Check(speech[0].interrupt && ModalReader::Question() == "Delete this character?", "a question cuts in, having no title before it");
	ModalReader::Tick(nullptr);
	Check(speech.size() == 1, "the same panel is read once, not on every tick");

	active = "LoaderWelcome";
	tree = {};
	Node(-1, Kind::Other, "LoaderWelcome");
	Node(0, Kind::Text, "Title", "D2RLoader");
	Node(0, Kind::Button, "Loader", "D2RLoader");
	Node(0, Kind::Text, "Hint", "Use the button");
	Node(0, Kind::Text, "Lowest", "10");
	Node(0, Kind::Text, "Highest", "10");
	ModalReader::Tick(nullptr);
	Check(speech.size() == 2 && speech.back().text == "D2RLoader, Use the button, 10, 10", "the same words twice running are said once, two equal numbers twice");
	Check(!speech.back().interrupt && ModalReader::Question().empty(), "a window with a title is queued behind it");
	speech.pop_back();
	active = "BlockingPanel";
	ModalReader::Tick(nullptr);
	Check(speech.size() == 1, "the game's own wait box is not read as it opens");
	active = "SkillSelect";
	ModalReader::Tick(nullptr);
	Check(speech.size() == 1, "the list of skills is the hand's and the cursor's to say");

	// The quest log opens with nothing focused too, and the only text on it is
	// the act tab bar's captions (QuestLogPanelExpansionHD.json: textStrings
	// "I" to "V"), built as the bar's Text<N> children.
	active = "QuestLogPanelExpansion";
	tree = {};
	Node(-1, Kind::Other, "QuestLogPanelExpansion");
	Node(0, Kind::Tabs, "Tabs", "I");
	Node(1, Kind::Text, "Text0", "I");
	Node(1, Kind::Text, "Text1", "II");
	ModalReader::Tick(nullptr);
	Check(speech.size() == 1, "tab captions are left to the tab reader instead of being read as a list");
	active = "DeleteCharacterModal";
	tree = {};
	Node(-1, Kind::Other, "DeleteCharacterModal");
	Node(0, Kind::Tabs, "Tabs", "I");
	Node(1, Kind::Other, "Tab0");
	Node(2, Kind::Text, "Text0", "I");
	Node(0, Kind::Text, "Prompt", "Delete this character?");
	ModalReader::Tick(nullptr);
	Check(speech.size() == 2 && speech.back().text == "Delete this character?",
		"only what sits under a tab bar is skipped, however deep, and the rest of the panel still reads");
	active = "CharacterStatsPanel";
	ModalReader::Tick(nullptr);
	Check(speech.size() == 2, "the character panel is left to its own reader");
	active = "SkillsTreePanel";
	ModalReader::Tick(nullptr);
	Check(speech.size() == 2, "so is the skill tree, whose levels and hotkeys were read as bare letters");
	for (const char* waypoint : {"WaypointsPanelExpansion", "WaypointsPanelOriginal"}) {
		active = waypoint;
		tree = {};
		Node(-1, Kind::Other, waypoint);
		Node(0, Kind::Text, "Title", "Waypoint");
		Node(0, Kind::Button, "Waypoint0", "Rogue Encampment");
		Node(0, Kind::Button, "Waypoint1", "Cold Plains");
		ModalReader::Tick(nullptr);
		Check(speech.size() == 2, "a waypoint's places are named one at a time, as the focus comes to them");
	}

	// Button legends are control hints: held for right stick down, and spoken
	// unasked only last, with autodetail and control tooltips on.
	active = "ConfirmationModal";
	tree = {};
	Node(-1, Kind::Other, "ConfirmationModal");
	Node(0, Kind::Text, "Prompt", "Leave the game?");
	Node(0, Kind::Legend, "ConfirmLegend", "A: Confirm");
	ModalReader::Tick(nullptr);
	Check(speech.size() == 3 && speech.back().text == "Leave the game?", "with autodetail off the prompt is read without its buttons");
	Check(ControlHints::Current() == "A: Confirm", "and the buttons wait for right stick down");
	autoDetail = true;
	active = "DeleteCharacterModal";
	ModalReader::Tick(nullptr);
	Check(speech.size() == 5 && speech[3].text == "Leave the game?" && speech[4].text == "A: Confirm" && !speech[4].interrupt,
		"with autodetail and control tooltips on the buttons follow the prompt, last and queued");
	for (const auto kind : {Kind::InventoryGrid, Kind::InventorySlot, Kind::InventoryItem}) {
		ModalReader::Reset(); active = "UncataloguedInventoryPanel"; tree = {};
		Node(-1, Kind::Other, active);
		Node(0, kind, "Items");
		Node(0, Kind::Text, "text_i_left", "I");
		Node(0, Kind::Text, "gold_amount", "5470");
		Node(0, Kind::Button, "gold_button", "Drop Gold");
		Node(0, Kind::Text, "HotkeyLabel0", "\xEE\x80\x83");
		ModalReader::Tick(nullptr);
		Check(speech.size() == 5, "a transient focusless inventory never narrates its unrelated labels or actions");
	}
	active = "DeleteCharacterModal"; tree = {};
	Node(-1, Kind::Other, active);
	Node(0, Kind::Text, "Prompt", "Delete this character?");
	Node(0, Kind::Legend, "GlyphOnly", "\xEE\x80\x83");
	Node(0, Kind::Legend, "Confirm", "\xEE\x80\x81 Confirm");
	ModalReader::Tick(nullptr);
	Check(speech.size() == 7 && speech[5].text == "Delete this character?" && speech[6].text == "Confirm"
		&& ControlHints::Current() == "Confirm", "modal prompts retain their words while controller font glyphs are stripped");
	// The title screen's prompt appears after the panel does and is read once.
	active = "TitleScreenPanel"; tree = {};
	Node(-1, Kind::Other, active);
	speech.clear();
	ModalReader::SetTitleAnnouncement("loaded. test");
	ModalReader::Tick(nullptr);
	Check(speech.size() == 1 && speech[0].text == "loaded. test" && !speech[0].interrupt, "the plugin version is queued behind the title announcement, once");
	ModalReader::Reset(); speech.clear();
	ModalReader::SetTitleAnnouncement("loaded. test", "Mod: off, scanner");
	ModalReader::Tick(nullptr);
	Check(speech.size() == 2 && speech[0].text == "loaded. test" && speech[1].text == "Mod: off, scanner" && !speech[1].interrupt,
		"what a failed check switched off is queued behind the version");
	ModalReader::Reset(); speech.clear();
	ModalReader::Tick(nullptr);
	Check(speech.empty(), "once in a session");
	speech.clear();
	promptShown = true; promptText = "Press \xEE\x80\x93 to Begin";
	Sleep(300);
	ModalReader::Tick(nullptr);
	Check(speech.size() == 1 && speech[0].text == "Press Any Key to Begin" && !speech[0].interrupt,
		"a controller prompt whose button is a glyph reads the whole keyboard string, queued");
	Sleep(300);
	ModalReader::Tick(nullptr);
	Check(speech.size() == 1, "and only once");
	ModalReader::Reset();
	ModalReader::Tick(nullptr);
	promptText = "Press Any Key to Begin";
	Sleep(300);
	ModalReader::Tick(nullptr);
	Check(speech.size() == 2 && speech[1].text == "Press Any Key to Begin", "a plain prompt is spoken as shown");

	// Dying: "Continue" takes the focus and is named 29 ms later, over the message (2026-12-27).
	speech.clear();
	active = "YouDiedModal"; tree = {};
	Node(-1, Kind::Other, active);
	promptText = "You have died.";
	const auto died = GetTickCount64();
	ModalReader::Tick(nullptr);
	Sleep(300);
	ModalReader::Tick(nullptr);
	Check(speech.size() == 1 && speech[0].text == "You have died." && urgedUntil >= died + 500, "the death message holds back what would cut it off");
	promptText.clear();

	// The main menu's link bar (a tester, 2026-10-20: it is read on every visit to the menu).
	speech.clear();
	active = "MainMenuLinks";
	tree = {};
	Node(-1, Kind::Other, "MainMenuLinks");
	Node(0, Kind::Text, "RotwBodyText", "Reign of the Warlock available now!");
	Node(0, Kind::Button, "RotwButton", "Learn More");
	ModalReader::Tick(nullptr);
	Check(speech.size() == 1 && speech[0].text == "Reign of the Warlock available now!", "the menu's news is read by default, and not the link under it");
	ModalReader::SetMenuNews(false);
	active.clear(); // the menu closes and opens again
	ModalReader::Tick(nullptr);
	active = "MainMenuLinks";
	ModalReader::Tick(nullptr);
	Check(speech.size() == 1, "and not with its switch off");
	ModalReader::SetMenuNews(true);
	InputDirection::padPlayed = true;
	active.clear();
	ModalReader::Tick(nullptr);
	active = "MainMenuLinks";
	ModalReader::Tick(nullptr);
	Check(speech.back().text == "Reign of the Warlock available now!, Learn More", "with a pad the link is read with it, as before");
	InputDirection::padPlayed = false;

	// Deleting a character: A held, the modal counts down from five (a tester, 2026-10-22).
	Check(ModalReader::HoldCountdown(0) == 5 && ModalReader::HoldCountdown(999) == 5 && ModalReader::HoldCountdown(1000) == 4
		&& ModalReader::HoldCountdown(4999) == 1 && ModalReader::HoldCountdown(5000) == 0, "the count runs from five to one over the hold");
	speech.clear();
	active = "DeleteCharacterModal"; tree = {};
	Node(-1, Kind::Other, active);
	ModalReader::Tick(nullptr);
	aHeld = true;
	ModalReader::Tick(nullptr);
	Check(speech.size() == 1 && speech[0].text == "5" && speech[0].interrupt, "holding A says five at once");
	ModalReader::Tick(nullptr);
	Check(speech.size() == 1, "and nothing more within that second");
	aHeld = false;
	ModalReader::Tick(nullptr);
	aHeld = true;
	ModalReader::Tick(nullptr);
	Check(speech.size() == 2 && speech[1].text == "5", "letting go and holding again starts the count over");
	aHeld = false;

	// Exiting the game (session of 2026-12-27): the question, then its two answers.
	speech.clear();
	active = "ConfirmationModal"; tree = {};
	Node(-1, Kind::Other, active);
	Node(0, Kind::Text, "Prompt", "Are you sure you want to exit?");
	Node(0, Kind::Button, "Confirm", "YES");
	Node(0, Kind::Button, "Dismiss", "NO");
	ModalReader::Tick(nullptr);
	Check(speech.size() == 1 && speech[0].text == "Are you sure you want to exit?, YES, NO", "with the pad the answers are read with the question");
	speech.clear();
	ModalReader::Reset();
	ModalReader::SetKeyMenu(true);
	ModalReader::Tick(nullptr);
	Check(speech.size() == 1 && speech[0].text == "Are you sure you want to exit?", "the keyboard's cursor names the answers itself");
	ModalReader::SetKeyMenu(false);
	speech.clear();

	// The help screen opens HelpPanelBackground and MiniMenuPanel over itself in the same burst
	// (log of 2026-11-02): its lines are read, not the empty mini menu on top.
	speech.clear();
	tree = {};
	below = {"PauseLayoutGarden"};
	active = "PauseLayoutGarden";
	ModalReader::Tick(nullptr);
	speech.clear();
	below = {"HelpPanel", "HelpPanelBackground"};
	active = "MiniMenuPanel";
	tree = {};
	Node(-1, Kind::Other, "HelpPanel");
	Node(0, Kind::Text, "Title", "Diablo II Help");
	Node(0, Kind::Text, "HelpRun", "Ã¿c4[Shift]Ã¿c0 Hold to run");
	ModalReader::Tick(nullptr);
	Check(!speech.empty() && speech.back().text.find("Hold to run") != std::string::npos, "a menu opened under overlays in the same burst is read");
	// An overlay coming up alone over a menu read earlier is the active panel, as before: the menu
	// under it is not read again.
	below = {};
	active = "PauseLayoutGarden";
	ModalReader::Tick(nullptr);
	speech.clear();
	tree = {};
	Node(-1, Kind::Other, "MiniMenuPanel");
	Node(0, Kind::Text, "Caption", "Mini menu");
	below = {"PauseLayoutGarden"};
	active = "MiniMenuPanel";
	ModalReader::Tick(nullptr);
	Check(speech.size() == 1 && speech[0].text == "Mini menu", "an overlay over a menu opened earlier does not reread that menu");
	below.clear();
	active = "MainMenuPanel";
	speech.clear();
	tree = {};
	gameFocus = {Panel, 2};
	Node(-1, Kind::Other, "D2RLoaderNotificationCenterPanel");
	Node(0, Kind::Button, "NotificationCloseButton", "Close");
	Node(0, Kind::Text, "D2RLoaderNotificationRow0Summary", "Another row");
	Node(0, Kind::Text, "NotificationDetailTitle", "No notifications");
	Node(0, Kind::Text, "NotificationDetailText", "You're all caught up.");
	tree.nodes.back().enabled = false;
	promptShown = false;
	Check(!ModalReader::SyncLoaderNotifications(nullptr), "a hidden notification center does not take focus");
	promptShown = true;
	panelEnabled = false;
	Check(!ModalReader::SyncLoaderNotifications(nullptr), "a disabled notification center does not take focus");
	panelEnabled = true;
	Check(ModalReader::SyncLoaderNotifications(nullptr) && active == LoaderNotifications::Panel,
		"a direct loader toggle adds its panel over the menu without an OpenPanel event");
	Check(!ModalReader::SyncLoaderNotifications(nullptr) && below.size() == 1, "the open panel is recorded only once");
	ModalReader::Tick(nullptr);
	Sleep(300);
	ModalReader::Tick(nullptr);
	Check(speech.size() == 1 && speech.back().text == "No notifications, You're all caught up." && !speech.back().interrupt,
		"disabled visible detail text follows the focused button, excluding other rows");
	Sleep(300);
	ModalReader::Tick(nullptr);
	Check(speech.size() == 1, "unchanged notification details stay quiet");
	tree.nodes[3].text = "Update";
	tree.nodes[4].text = "New data available";
	Node(0, Kind::Text, "NotificationDetailSeverity", "Info");
	Sleep(300);
	ModalReader::Tick(nullptr);
	Check(speech.size() == 2 && speech.back().text == "Info, Update, New data available", "new selection reads severity, title and details");
	promptShown = false;
	Check(ModalReader::SyncLoaderNotifications(nullptr) && active == "MainMenuPanel" && below.empty(),
		"closing the loader's dialog restores the menu");
	Passed();
}
