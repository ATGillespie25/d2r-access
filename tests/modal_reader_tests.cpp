#include <windows.h>

#include "body_state.h"
#include "character_stats_reader.h"
#include "control_hints.h"
#include "delete_countdown.h"
#include "loader_notifications.h"
#include "modal_reader.h"
#include "native_ui.h"
#include "native_widgets.h"
#include "news_stand_in.h"
#include "panel_readers.h"
#include "panel_state.h"
#include "question_reader.h"
#include "screen_reader.h"
#include "test_support.h"
#include "title_screen.h"

#include <span>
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
bool treeKnown = true;

void Node(int parent, UiText::Kind kind, std::string name, std::string text = {}) {
	tree.nodes.push_back({static_cast<uintptr_t>(tree.nodes.size() + 1), parent, kind, std::move(name), {}, std::move(text)});
}
}

bool urged = false; // the last phrase holds others back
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
BodyState::Reading body{.read = true, .body = BodyState::Body::Down, .mode = GroundItemLayout::Dead};
namespace D2RAccess::BodyState { const Reading& Now() { return body; } }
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
bool SupportsTree() { return treeKnown; }
std::string TextAt(std::string_view, std::span<const std::string>) { return promptText; }
}
namespace D2RAccess::Localization { std::string Text(std::string_view key) { return key == "KeyboardTitleScreenPrompt" ? "Press Any Key to Begin" : ""; } }
namespace D2RAccess::CharacterStatsReader { bool Owns(std::string_view panel) { return panel == "CharacterStatsPanel"; } }

namespace D2RAccess::News { void Heard(Kind, const std::string& text) { speech.push_back({text, false}); } }
namespace D2RAccess::ScreenReader { void Speak(std::string_view text, bool interrupt) { speech.push_back({std::string(text), interrupt}); urged = false; }
void Urge(std::string_view text) { Speak(text, true); urged = true; } }
namespace D2RAccess::AsyncLog { void InfoF(const D2RL::PluginContext*, const char*, ...) noexcept {} void WarnF(const D2RL::PluginContext*, const char*, ...) noexcept {} }
bool autoDetail = false;
namespace D2RAccess::AutoDetail { bool Enabled() { return autoDetail; } bool ControlTooltips() { return true; } }

namespace {
std::string lastActive;
// An update: the message that opened a question comes before it.
void Tick() {
	if (active != lastActive && PanelReaders::Question(active)) QuestionReader::Opened(active);
	lastActive = active;
	ModalReader::Tick(nullptr);
	QuestionReader::Tick(nullptr, ModalReader::KeyMenu());
}
void Reset() { ModalReader::Reset(); lastActive.clear(); }

void Questions() {
	using UiText::Kind;
	const auto ask = [](std::string panel) {
		speech.clear();
		active = panel;
		tree = {};
		Node(-1, Kind::Other, std::move(panel));
		QuestionReader::Opened(active);
		QuestionReader::Tick(nullptr, true);
	};
	ModalReader::SetKeyMenu(true);
	ask("ConfirmationModal");
	Node(0, Kind::Button, "Confirm", "YES");
	QuestionReader::Tick(nullptr, true);
	Check(speech.empty() && !QuestionReader::Said(active), "a question whose text has not come is waited for, and its answers do not stand for it");
	Node(0, Kind::Text, "Prompt", "Leave the game?");
	QuestionReader::Tick(nullptr, true);
	Check(speech.size() == 1 && speech[0].text == "Leave the game?" && speech[0].interrupt && QuestionReader::Said(active), "it is said in the update that finds it");
	QuestionReader::Tick(nullptr, true);
	Check(speech.size() == 1, "once");
	ask("ConfirmationModal");
	Node(0, Kind::Text, "Prompt", "Leave the game?");
	QuestionReader::Tick(nullptr, true);
	Check(speech.size() == 1, "and again when the same dialog opens again at once");

	ask("ConfirmationModal");
	ask("DismissableModal");
	Node(0, Kind::Text, "Prompt", "Not enough gold.");
	QuestionReader::Tick(nullptr, true);
	Check(speech.size() == 1 && speech[0].text == "Not enough gold." && !QuestionReader::Said("ConfirmationModal"), "a dialog replaced before its text came is dropped for the one that replaced it");

	ask("ConfirmationModal");
	active = "MainMenuPanel";
	Node(0, Kind::Text, "Prompt", "Leave the game?");
	QuestionReader::Tick(nullptr, true);
	active = "ConfirmationModal";
	QuestionReader::Tick(nullptr, true);
	Check(speech.empty(), "one that closed before its text came says nothing");

	ask("ConfirmationModal");
	Sleep(static_cast<DWORD>(QuestionReader::LimitMs) + 50);
	QuestionReader::Tick(nullptr, true);
	Check(speech.size() == 1 && speech[0].text == "Confirmation Modal" && QuestionReader::Said(active), "one that never gets a text is named, so that no window opens in silence");
	treeKnown = false;
	ask("ConfirmationModal");
	Sleep(150);
	QuestionReader::Tick(nullptr, true);
	Check(speech.size() == 1, "and soon, when no text can be read at all");
	treeKnown = true;

	// The pad on a button: the button is named first, the question and the hint are queued behind it.
	ModalReader::SetKeyMenu(false);
	gameFocus = {Panel, 2};
	promptText = "Leave the game?";
	ask("ConfirmationModal");
	QuestionReader::Tick(nullptr, false);
	Check(speech.empty(), "with the pad on a button the button has its turn first");
	Sleep(150);
	QuestionReader::Tick(nullptr, false);
	Check(speech.size() == 1 && speech[0].text == "Leave the game?" && !speech[0].interrupt && !ControlHints::Current().empty(), "then the question, queued, and what the buttons do held apart");
	gameFocus = {};
	promptText.clear();
	speech.clear();
	active.clear();
	QuestionReader::Reset();
}
}

int main() {
	Questions();
	using UiText::Kind;
	// The delete-character modal: a prompt the player answers with a button.
	active = "DeleteCharacterModal";
	Node(-1, Kind::Other, "DeleteCharacterModal");
	Node(0, Kind::Text, "Prompt", "Delete this character?");
	Tick();
	Check(speech.size() == 1 && speech[0].text == "Delete this character?", "a focusless panel reads what it shows");
	Check(speech[0].interrupt, "a question cuts in, having no title before it");
	Tick();
	Check(speech.size() == 1, "the same panel is read once, not on every tick");

	active = "LoaderWelcome";
	tree = {};
	Node(-1, Kind::Other, "LoaderWelcome");
	Node(0, Kind::Text, "Title", "D2RLoader");
	Node(0, Kind::Button, "Loader", "D2RLoader");
	Node(0, Kind::Text, "Hint", "Use the button");
	Node(0, Kind::Text, "Lowest", "10");
	Node(0, Kind::Text, "Highest", "10");
	Tick();
	Check(speech.size() == 2 && speech.back().text == "D2RLoader, Use the button, 10, 10", "the same words twice running are said once, two equal numbers twice");
	Check(!speech.back().interrupt, "a window with a title is queued behind it");
	speech.pop_back();
	active = "BlockingPanel";
	Tick();
	Check(speech.size() == 1, "the game's own wait box is not read as it opens");
	active = "SkillSelect";
	Tick();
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
	Tick();
	Check(speech.size() == 1, "tab captions are left to the tab reader instead of being read as a list");
	// Heard live behind the title: "Quest Log, Den of Evil, Kill all ..., Close, Play Quest Dialogue" (2026-12-29).
	for (const char* log : {"QuestLogPanelExpansion", "QuestLogPanelOriginal"}) {
		active.clear(); Tick();
		active = log;
		tree = {};
		Node(-1, Kind::Other, log);
		Node(0, Kind::Text, "Title", "Quest Log");
		Node(0, Kind::Text, "ShortDescription", "Den of Evil");
		Node(0, Kind::Button, "Cancel", "Close");
		Node(0, Kind::Button, "Speech", "Play Quest Dialogue");
		Node(0, Kind::Legend, "BackLegend", "B: Close");
		Tick();
		Check(speech.size() == 1, "the quest log is not read whole: neither its title again nor its buttons");
		Check(ControlHints::Current() == "B: Close", "the pad's buttons are still there to be asked for");
	}
	active = "DeleteCharacterModal";
	tree = {};
	Node(-1, Kind::Other, "DeleteCharacterModal");
	Node(0, Kind::Tabs, "Tabs", "I");
	Node(1, Kind::Other, "Tab0");
	Node(2, Kind::Text, "Text0", "I");
	Node(0, Kind::Text, "Prompt", "Delete this character?");
	Tick();
	Check(speech.size() == 2 && speech.back().text == "Delete this character?",
		"only what sits under a tab bar is skipped, however deep, and the rest of the panel still reads");
	active = "CharacterStatsPanel";
	Tick();
	Check(speech.size() == 2, "the character panel is left to its own reader");
	active = "SkillsTreePanel";
	Tick();
	Check(speech.size() == 2, "so is the skill tree, whose levels and hotkeys were read as bare letters");
	for (const char* waypoint : {"WaypointsPanelExpansion", "WaypointsPanelOriginal"}) {
		active = waypoint;
		tree = {};
		Node(-1, Kind::Other, waypoint);
		Node(0, Kind::Text, "Title", "Waypoint");
		Node(0, Kind::Button, "Waypoint0", "Rogue Encampment");
		Node(0, Kind::Button, "Waypoint1", "Cold Plains");
		Tick();
		Check(speech.size() == 2, "a waypoint's places are named one at a time, as the focus comes to them");
	}

	// Button legends are control hints: held for right stick down, and spoken
	// unasked only last, with autodetail and control tooltips on.
	active = "ConfirmationModal";
	tree = {};
	Node(-1, Kind::Other, "ConfirmationModal");
	Node(0, Kind::Text, "Prompt", "Leave the game?");
	Node(0, Kind::Legend, "ConfirmLegend", "A: Confirm");
	Tick();
	Check(speech.size() == 3 && speech.back().text == "Leave the game?", "with autodetail off the prompt is read without its buttons");
	Check(ControlHints::Current() == "A: Confirm", "and the buttons wait for right stick down");
	autoDetail = true;
	active = "DeleteCharacterModal";
	Tick();
	Check(speech.size() == 5 && speech[3].text == "Leave the game?" && speech[4].text == "A: Confirm" && !speech[4].interrupt,
		"with autodetail and control tooltips on the buttons follow the prompt, last and queued");
	for (const auto kind : {Kind::InventoryGrid, Kind::InventorySlot, Kind::InventoryItem}) {
		Reset(); active = "UncataloguedInventoryPanel"; tree = {};
		Node(-1, Kind::Other, active);
		Node(0, kind, "Items");
		Node(0, Kind::Text, "text_i_left", "I");
		Node(0, Kind::Text, "gold_amount", "5470");
		Node(0, Kind::Button, "gold_button", "Drop Gold");
		Node(0, Kind::Text, "HotkeyLabel0", "\xEE\x80\x83");
		Tick();
		Check(speech.size() == 5, "a transient focusless inventory never narrates its unrelated labels or actions");
	}
	active = "DeleteCharacterModal"; tree = {};
	Node(-1, Kind::Other, active);
	Node(0, Kind::Text, "Prompt", "Delete this character?");
	Node(0, Kind::Legend, "GlyphOnly", "\xEE\x80\x83");
	Node(0, Kind::Legend, "Confirm", "\xEE\x80\x81 Confirm");
	Tick();
	Check(speech.size() == 7 && speech[5].text == "Delete this character?" && speech[6].text == "Confirm"
		&& ControlHints::Current() == "Confirm", "modal prompts retain their words while controller font glyphs are stripped");
	// The title screen's prompt appears after the panel does and is read once, with the mod's lines behind it.
	active = "TitleScreenPanel"; tree = {};
	Node(-1, Kind::Other, active);
	Node(0, Kind::Text, "Copyright", "Copyright");
	speech.clear();
	TitleScreen::SetAnnouncement("loaded. test", "Mod: off, scanner");
	Tick();
	Check(speech.empty(), "before the prompt nothing is said here, and the panel's other words never are");
	promptShown = true; promptText = "Press \xEE\x80\x93 to Begin";
	Sleep(300);
	Tick();
	Check(speech.size() == 3 && speech[0].text == "Press Any Key to Begin" && !speech[0].interrupt,
		"a controller prompt whose button is a glyph reads the whole keyboard string, queued");
	Check(speech.size() == 3 && speech[1].text == "loaded. test" && speech[2].text == "Mod: off, scanner" && !speech[2].interrupt,
		"the version, then what a failed check switched off");
	Sleep(300);
	Tick();
	Check(speech.size() == 3, "and only once");
	Reset(); speech.clear();
	Tick();
	promptText = "Press Any Key to Begin";
	Sleep(300);
	Tick();
	Check(speech.size() == 1 && speech[0].text == "Press Any Key to Begin", "a plain prompt is spoken as shown, the mod's lines once in a session");
	// Left before the prompt came, the mod's lines are still said.
	promptShown = false; speech.clear();
	Reset();
	TitleScreen::SetAnnouncement("loaded. test");
	Tick();
	active.clear();
	Tick();
	Check(speech.size() == 1 && speech[0].text == "loaded. test", "a title left early still says the version");
	promptShown = true;

	// Dying: "Continue" takes the focus and is named 29 ms later, over the message (2026-12-27).
	speech.clear();
	active = "YouDiedModal"; tree = {};
	Node(-1, Kind::Other, active);
	promptText = "You have died.";
	Tick();
	Sleep(300);
	Tick();
	Check(speech.empty() && !QuestionReader::Said(active), "the death screen waits for the game to say who it was, and the cursor for the screen");
	// 2026-12-30: "You have died. Press ESC to continue.", "Continue", and only then "claudetest was slain by Carver".
	Check(ModalReader::TakesNotice("claudetest was slain by Carver"), "the message is the screen's to say");
	Tick();
	Check(speech.size() == 1 && speech[0].text == "claudetest was slain by Carver. You have died." && urged, "it comes first, and holds back what would cut it off");
	Check(QuestionReader::Text(active) == speech[0].text && QuestionReader::Said(active), "backslash has the whole of it, and the cursor lands on Continue");
	Check(!ModalReader::TakesNotice("Raine joined"), "what comes later is news as ever");
	speech.clear();
	active.clear();
	Tick();
	active = "YouDiedModal";
	Tick();
	Sleep(600);
	Tick();
	Check(speech.size() == 1 && speech[0].text == "You have died.", "with no message the screen is said without it");
	speech.clear();
	active.clear();
	Tick();
	active = "YouDiedModal";
	gameFocus = {.widget = 5};
	Tick();
	Check(speech.size() == 1 && speech[0].text == "You have died.", "with a pad on its button it is said before that is named");
	gameFocus = {};

	// 2026-12-31: Escape pressed 0.02 s before the character lay dead was lost, and so was a click on Continue.
	const auto die = [&](std::string_view killer) {
		active.clear();
		Tick();
		speech.clear();
		body = {.read = true, .body = BodyState::Body::Down, .mode = GroundItemLayout::Death};
		promptText = "You have died\nPress ESC to continue.";
		active = "YouDiedModal";
		Tick();
		if (!killer.empty()) (void)ModalReader::TakesNotice(killer);
		Tick();
	};
	die("claudetest was slain by Carver");
	Check(speech.size() == 1 && speech[0].text == "claudetest was slain by Carver. You have died." && urged, "the death is told at once, and no key asked for");
	Check(!QuestionReader::Said(active) && ModalReader::Told() == speech[0].text, "the cursor does not come to a button that does nothing yet, and backslash has the words so far");
	Check(ModalReader::OwesFall(), "a settle waits for the end of the fall");
	Sleep(300);
	Tick();
	Check(speech.size() == 1, "however long the fall takes");
	body.mode = GroundItemLayout::Dead;
	Tick();
	Check(speech.size() == 2 && speech[1].text == "Press ESC to continue." && !speech[1].interrupt, "as the character lies dead the key is asked for, behind what is being said");
	Check(QuestionReader::Said(active) && QuestionReader::Text(active) == "claudetest was slain by Carver. You have died. Press ESC to continue."
		&& ModalReader::Told().empty() && !ModalReader::OwesFall(), "then the cursor lands on Continue, and backslash has all of it");
	Tick();
	Check(speech.size() == 2, "it is asked for once");

	body.mode = GroundItemLayout::Dead;
	active.clear(); Tick(); speech.clear();
	active = "YouDiedModal"; Tick();
	(void)ModalReader::TakesNotice("claudetest was slain by Carver"); Tick();
	Check(speech.size() == 1 && speech[0].text == "claudetest was slain by Carver. You have died. Press ESC to continue.", "with the fall over before the words came it is one line");

	die("claudetest was slain by Carver");
	body = {.read = true, .body = BodyState::Body::Standing, .mode = GroundItemLayout::TownNeutral};
	active.clear(); Tick();
	Check(speech.size() == 1 && ModalReader::Told().empty() && !ModalReader::OwesFall(), "a screen that goes during the fall asks for nothing any more");
	die({});
	body = {};
	Sleep(600);
	Tick();
	Check(speech.size() == 1 && speech[0].text == "You have died. Press ESC to continue." && !ModalReader::OwesFall(), "where the character can't be read nothing is kept back, and nothing waited for");
	body = {.read = true, .body = BodyState::Body::Down, .mode = GroundItemLayout::Dead};
	promptText.clear();

	// The main menu's link bar (a tester, 2026-10-20: it is read on every visit to the menu).
	speech.clear();
	active = "MainMenuLinks";
	tree = {};
	Node(-1, Kind::Other, "MainMenuLinks");
	Node(0, Kind::Text, "RotwBodyText", "Reign of the Warlock available now!");
	Node(0, Kind::Button, "RotwButton", "Learn More");
	Tick();
	Check(speech.empty(), "the menu's news is not read by itself");
	ModalReader::SetMenuNews(true);
	active.clear();
	Tick();
	active = "MainMenuLinks";
	Tick();
	Check(speech.size() == 1 && speech[0].text == "Reign of the Warlock available now!", "with its switch on it is, and not the link under it");
	ModalReader::SetMenuNews(false);
	active.clear(); // the menu closes and opens again
	Tick();
	active = "MainMenuLinks";
	Tick();
	Check(speech.size() == 1, "and not with its switch off");
	ModalReader::SetMenuNews(true);
	InputDirection::padPlayed = true;
	active.clear();
	Tick();
	active = "MainMenuLinks";
	Tick();
	Check(speech.back().text == "Reign of the Warlock available now!, Learn More", "with a pad the link is read with it, as before");
	InputDirection::padPlayed = false;

	// Deleting a character: A held, the modal counts down from five (a tester, 2026-10-22).
	Check(DeleteCountdown::HoldCountdown(0) == 5 && DeleteCountdown::HoldCountdown(999) == 5 && DeleteCountdown::HoldCountdown(1000) == 4
		&& DeleteCountdown::HoldCountdown(4999) == 1 && DeleteCountdown::HoldCountdown(5000) == 0, "the count runs from five to one over the hold");
	speech.clear();
	active = "DeleteCharacterModal"; tree = {};
	Node(-1, Kind::Other, active);
	Tick();
	aHeld = true;
	Tick();
	Check(speech.size() == 1 && speech[0].text == "5" && speech[0].interrupt, "holding A says five at once");
	Tick();
	Check(speech.size() == 1, "and nothing more within that second");
	aHeld = false;
	Tick();
	aHeld = true;
	Tick();
	Check(speech.size() == 2 && speech[1].text == "5", "letting go and holding again starts the count over");
	aHeld = false;

	// Exiting the game (session of 2026-12-27): the question, then its two answers.
	speech.clear();
	active = "ConfirmationModal"; tree = {};
	Node(-1, Kind::Other, active);
	Node(0, Kind::Text, "Prompt", "Are you sure you want to exit?");
	Node(0, Kind::Button, "Confirm", "YES");
	Node(0, Kind::Button, "Dismiss", "NO");
	Tick();
	Check(speech.size() == 1 && speech[0].text == "Are you sure you want to exit?, YES, NO", "with the pad the answers are read with the question");
	speech.clear();
	Reset();
	ModalReader::SetKeyMenu(true);
	Tick();
	Check(speech.size() == 1 && speech[0].text == "Are you sure you want to exit?", "the keyboard's cursor names the answers itself");
	ModalReader::SetKeyMenu(false);
	speech.clear();

	// The help screen opens HelpPanelBackground and MiniMenuPanel over itself in the same burst
	// (log of 2026-11-02): its lines are read, not the empty mini menu on top.
	speech.clear();
	tree = {};
	below = {"PauseLayoutGarden"};
	active = "PauseLayoutGarden";
	Tick();
	speech.clear();
	below = {"HelpPanel", "HelpPanelBackground"};
	active = "MiniMenuPanel";
	tree = {};
	Node(-1, Kind::Other, "HelpPanel");
	Node(0, Kind::Text, "Title", "Diablo II Help");
	Node(0, Kind::Text, "HelpRun", "Ã¿c4[Shift]Ã¿c0 Hold to run");
	Tick();
	Check(!speech.empty() && speech.back().text.find("Hold to run") != std::string::npos, "a menu opened under overlays in the same burst is read");
	// An overlay coming up alone over a menu read earlier is the active panel, as before: the menu
	// under it is not read again.
	below = {};
	active = "PauseLayoutGarden";
	Tick();
	speech.clear();
	tree = {};
	Node(-1, Kind::Other, "MiniMenuPanel");
	Node(0, Kind::Text, "Caption", "Mini menu");
	below = {"PauseLayoutGarden"};
	active = "MiniMenuPanel";
	Tick();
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
	Check(!LoaderNotifications::Sync(nullptr), "a hidden notification center does not take focus");
	promptShown = true;
	panelEnabled = false;
	Check(!LoaderNotifications::Sync(nullptr), "a disabled notification center does not take focus");
	panelEnabled = true;
	Check(LoaderNotifications::Sync(nullptr) && active == LoaderNotifications::Panel,
		"a direct loader toggle adds its panel over the menu without an OpenPanel event");
	Check(!LoaderNotifications::Sync(nullptr) && below.size() == 1, "the open panel is recorded only once");
	Tick();
	Sleep(300);
	Tick();
	Check(speech.size() == 1 && speech.back().text == "No notifications, You're all caught up." && !speech.back().interrupt,
		"disabled visible detail text follows the focused button, excluding other rows");
	Sleep(300);
	Tick();
	Check(speech.size() == 1, "unchanged notification details stay quiet");
	tree.nodes[3].text = "Update";
	tree.nodes[4].text = "New data available";
	Node(0, Kind::Text, "NotificationDetailSeverity", "Info");
	Sleep(300);
	Tick();
	Check(speech.size() == 2 && speech.back().text == "Info, Update, New data available", "new selection reads severity, title and details");
	promptShown = false;
	Check(LoaderNotifications::Sync(nullptr) && active == "MainMenuPanel" && below.empty(),
		"closing the loader's dialog restores the menu");
	Passed();
}
