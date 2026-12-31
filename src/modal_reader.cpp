#include "modal_reader.h"

#include "async_log.h"
#include "body_state.h"
#include "character_stats_reader.h"
#include "control_hints.h"
#include "controller_text.h"
#include "delete_countdown.h"
#include "dialog_answer.h"
#include "input_direction.h"
#include "loader_notifications.h"
#include "native_ui.h"
#include "native_widgets.h"
#include "news.h"
#include "panel_readers.h"
#include "panel_state.h"
#include "panel_text.h"
#include "passing_screen.h"
#include "question_reader.h"
#include "screen_reader.h"
#include "title_screen.h"
#include "ui_text.h"

#include <windows.h>

#include <algorithm>
#include <atomic>
#include <cstdint>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace D2RAccess::ModalReader {

namespace {

std::string g_lastPanel;
bool g_keyMenu = false; // the keyboard's cursor has the menu, and reads its controls as it comes to them
PassingScreen::Watch g_passing;

// The game's news and links over the main menu; a tester who owns the expansion asked to silence it (2026-10-20).
constexpr std::string_view MenuLinksPanel = "MainMenuLinks";
std::atomic<bool> g_menuNews{false}; // off: it spoke by itself on coming back from a game

// Screens that fill their boxes after they open while their one button holds the
// focus: read here, not left to the focus reader, and polled like the title prompt
// until the box filled last has its text. Each sentence's boxes are joined by spaces. The button is the focus reader's.
struct SelfReadScreen {
	std::string_view panel;
	std::string_view filledLast;
	std::vector<std::vector<std::string_view>> sentences;
};
const SelfReadScreen SelfReadScreens[] = {
	// YouDiedModalHD.json: "You have died / Press <button> to continue." and "Death takes its toll of N Gold".
	{"YouDiedModal", "MainText", {{"MainText"}, {"SubText"}}},
	// EndScreenPanelHD.json, after the last boss: "Congratulations! Tank Will Henceforth Be Known
	// As Slayer Tank" (a tester, 2026-10-30). The expansion's evens out four boxes, no Vanquished.
	{"EndScreenPanel", "Title", {{"Congratulations"}, {"Vanquished"}, {"Name", "Henceforth", "Title"}}},
	{"EndScreenPanelExpansion", "Title", {{"Congratulations"}, {"Name", "Henceforth", "Title"}}},
};
constexpr uint64_t PollMs = 250; // policy
bool g_selfReadSpoken = false;
uint64_t g_selfReadPolled = 0, g_selfReadOpened = 0;
// The game tells who killed the player by a message of its own, 0.12 s after the death screen opened (SEEN once, 2026-12-30). The
// screen waits for it, so that it comes first. A wait for the game: nothing signals that no message comes. GUESS: four times that.
constexpr uint64_t KillerMs = 500;
std::string g_killer;
// The death screen's last line asks for a key, which the game doesn't take before the character lies dead. What was said by
// then, and that line for afterwards; both empty with nothing to wait for.
std::string g_told, g_prompt;

bool Death(std::string_view panel) { return PanelReaders::Of(panel).body == PanelReaders::Body::Death; }

void EndSentence(std::string& text) {
	if (!text.empty() && text.back() != '.' && text.back() != '!' && text.back() != '?') text += '.';
}
// `words` after what stands in `text`, as a sentence of its own.
void AddSentence(std::string& text, std::string_view words) {
	if (words.empty()) return;
	EndSentence(text);
	if (!text.empty()) text += ' ';
	text += words;
}

// Whether the game would take the key now. Where the character can't be read nothing would ever tell, and the line is not kept back.
bool Lies() {
	const auto& body = BodyState::Now();
	return !body.read || body.mode == GroundItemLayout::Dead;
}

// The rest of the death screen. The cursor waits for it: the button does nothing before that either.
void PollFall(const D2RL::PluginContext* context) {
	if (g_prompt.empty() || !Lies()) return;
	AsyncLog::InfoF(context, "[modal] the character lies dead: \"%s\"", g_prompt.c_str());
	ScreenReader::Speak(g_prompt, false);
	AddSentence(g_told, g_prompt);
	QuestionReader::Told(g_lastPanel, g_told);
	g_told.clear();
	g_prompt.clear();
}

const SelfReadScreen* SelfRead(std::string_view panel) {
	const auto screen = std::ranges::find(SelfReadScreens, panel, &SelfReadScreen::panel);
	return screen == std::end(SelfReadScreens) ? nullptr : &*screen;
}

void PollSelfRead(const D2RL::PluginContext* context, const SelfReadScreen& screen) {
	const uint64_t now = GetTickCount64();
	if (now - g_selfReadPolled < PollMs) return;
	g_selfReadPolled = now;
	const uintptr_t panel = NativeWidgets::FindPanel(screen.panel);
	if (!panel) return;
	const auto raw = [panel](std::string_view box) {
		const uintptr_t child = NativeWidgets::FindChild(panel, box);
		return child ? NativeWidgets::ReadText(child) : std::string{};
	};
	const auto words = [](std::string text) {
		for (size_t at = text.find('\n'); at != std::string::npos; at = text.find('\n', at + 2)) text.replace(at, 1, ". ");
		return ControllerText::Read(text);
	};
	const std::string last = raw(screen.filledLast);
	if (words(last).empty()) return;
	const bool death = Death(screen.panel);
	// With a pad the button is named as soon as it has the focus, and what waits would cut that off.
	if (death && g_killer.empty() && !NativeUi::GameFocus().widget && News::On(News::Topic::GameNotices) && now - g_selfReadOpened < KillerMs) return;
	std::string text = death ? g_killer : std::string{};
	// "You have died\nPress ESC to continue.": the last line is the one that asks for the key.
	const size_t asks = death ? last.rfind('\n') : std::string::npos;
	for (const auto& sentence : screen.sentences) {
		std::string said;
		for (const auto box : sentence) {
			const auto part = words(box == screen.filledLast && asks != std::string::npos ? last.substr(0, asks) : raw(box));
			if (part.empty()) continue;
			if (!said.empty()) said += ' ';
			said += part;
		}
		AddSentence(text, said);
	}
	g_prompt = asks == std::string::npos ? std::string{} : words(last.substr(asks + 1));
	if (!g_prompt.empty() && Lies()) AddSentence(text, std::exchange(g_prompt, {}));
	if (!g_prompt.empty()) EndSentence(text);
	g_selfReadSpoken = true;
	AsyncLog::InfoF(context, "[modal] %s -> \"%s\"", std::string(screen.panel).c_str(), text.c_str());
	// The button that has the focus is named within the next updates, and cut this off after 29 ms (2026-12-27).
	ScreenReader::Urge(text);
	if (!death) return;
	if (g_prompt.empty()) QuestionReader::Told(screen.panel, text);
	else g_told = text;
}

// Rows of options, or of anything else to step through: more than a message to be read out.
bool HasRows(const UiText::Snapshot& snapshot) {
	return std::any_of(snapshot.nodes.begin(), snapshot.nodes.end(), [](const auto& node) {
		return node.kind == UiText::Kind::ValueControl || node.kind == UiText::Kind::Toggle || node.kind == UiText::Kind::ListItem;
	});
}

bool HasInventory(const UiText::Snapshot& snapshot) {
	return std::any_of(snapshot.nodes.begin(), snapshot.nodes.end(), [](const auto& node) {
		return node.kind == UiText::Kind::InventoryGrid || node.kind == UiText::Kind::InventorySlot
			|| node.kind == UiText::Kind::InventoryItem;
	});
}

// The panels open at the last tick, to tell the ones a burst of messages just opened.
std::vector<std::string> g_seenOpen;

// The top panel, or a menu the same burst opened under overlays: the help screen opens
// HelpPanelBackground and MiniMenuPanel over itself (log of 2026-11-02), which left it unread.
// An overlay that opens alone is the one to read, as the wait box is once it has stayed.
std::string ReadablePanel() {
	const auto& open = PanelState::OpenPanels();
	std::string active(PanelState::Active());
	if (!active.empty() && PanelState::NotMenu(active)) {
		const auto menu = std::find_if(open.rbegin(), open.rend(), [](const std::string& panel) { return !PanelState::NotMenu(panel); });
		if (menu != open.rend() && (*menu == LoaderNotifications::Panel || std::ranges::find(g_seenOpen, *menu) == g_seenOpen.end()))
			active = *menu;
	}
	g_seenOpen = open;
	return active;
}

}

void SetKeyMenu(bool engaged) { g_keyMenu = engaged; }
bool KeyMenu() { return g_keyMenu; }

bool TakesNotice(std::string_view text) {
	if (!Death(g_lastPanel) || g_selfReadSpoken || !g_killer.empty()) return false;
	g_killer = text;
	g_selfReadPolled = 0;
	return true;
}

const std::string& Told() { return g_told; }

void Reset() {
	g_lastPanel.clear();
	g_told.clear();
	g_prompt.clear();
	g_selfReadSpoken = false;
}

bool MenuNews() { return g_menuNews.load(); }
void SetMenuNews(bool on) { g_menuNews = on; }

void Tick(const D2RL::PluginContext* context) {
	const std::string active = ReadablePanel();
	switch (g_passing.Note(active, GetTickCount64())) {
	case PassingScreen::Watch::Word::Wait: return;
	case PassingScreen::Watch::Word::Passed: AsyncLog::InfoF(context, "[modal] the game's own wait box came and went, not read"); break;
	case PassingScreen::Watch::Word::Read: break;
	}
	if (active == g_lastPanel) {
		if (active == LoaderNotifications::Panel) LoaderNotifications::Tick();
		if (active == TitleScreen::Panel) TitleScreen::Tick(context);
		if (const auto* screen = SelfRead(active); screen && !g_selfReadSpoken) PollSelfRead(context, *screen);
		else PollFall(context);
		if (active == DeleteCountdown::Panel) DeleteCountdown::Tick(context);
		return;
	}
	DeleteCountdown::Reset();
	if (g_lastPanel == TitleScreen::Panel) TitleScreen::Left(context, active);
	g_lastPanel = active;
	if (active == LoaderNotifications::Panel) {
		LoaderNotifications::Opened();
		return;
	}
	if (!g_killer.empty() && !g_selfReadSpoken) News::Note(News::Kind::Notice, g_killer); // the screen went before its words came
	g_selfReadSpoken = false;
	g_selfReadPolled = 0;
	g_selfReadOpened = GetTickCount64();
	g_killer.clear();
	g_told.clear();
	g_prompt.clear();
	if (active.empty()) return;
	if (active == MenuLinksPanel && !g_menuNews.load()) {
		AsyncLog::InfoF(context, "[modal] %s: main menu news off", active.c_str());
		return;
	}
	if (active == TitleScreen::Panel) TitleScreen::Opened(context);
	if (const auto* screen = SelfRead(active)) {
		PollSelfRead(context, *screen);
		return;
	}

	// The character panel has its own reader, which names the character behind
	// the title and keeps every statistic on the right stick. Read from here it
	// was thirty-odd bare labels and numbers in one breath (MEASURED
	// 2026-09-21), cut off in turn by the tab reader.
	const auto body = PanelReaders::Of(active).body;
	if (body == PanelReaders::Body::Question) return; // QuestionReader's
	if (CharacterStatsReader::Owns(active) || body == PanelReaders::Body::Own) {
		AsyncLog::InfoF(context, "[modal] %s is read by its own reader", active.c_str());
		return;
	}

	// A panel the player can navigate is the focus reader's job; this is only
	// for the ones the game opens without giving anything focus.
	if (NativeUi::GameFocus().widget != 0) return;

	const uintptr_t panel = NativeWidgets::FindPanel(active);
	if (panel == 0) return;

	// Read the LIVE tree, not the catalogue. The catalogue is generated from
	// the layout JSON and can simply lack a control: DeleteCharacterModal is
	// catalogued as Confirm, ConfirmLegend, Dismiss and DismissLegend, with no
	// entry at all for Prompt -- the TextBoxWidget that holds the message. A
	// catalogue-driven read could never reach it, however many widget types it
	// was taught to look for, which is why this panel stayed silent while
	// reporting that it had found both of its legends.
	const UiText::Snapshot snapshot = NativeUi::Snapshot(panel, 0);
	// Inventory panels briefly lose focus when tabs change; their labels are
	// not a modal message. The shared item reader will announce the next focus.
	if (HasInventory(snapshot)) return;
	// In keyboard mode nothing has the game's focus, and the options came out in one breath,
	// a thousand characters, before the cursor could name their first row (2026-11-04).
	if (g_keyMenu && HasRows(snapshot)) {
		AsyncLog::InfoF(context, "[modal] %s is read by the keyboard's cursor", active.c_str());
		return;
	}
	// The cursor names a dialog's answers as it comes to them, and a link beside the main menu's news is not said while
	// the cursor waits for the character list.
	const bool buttons = !(g_keyMenu && DialogAnswer::Is(active)) && !(active == MenuLinksPanel && !InputDirection::PadPlayed());
	auto [phrase, legends, text] = PanelText::Whole(context, active, snapshot, buttons);
	if (body == PanelReaders::Body::Focus) phrase.clear();
	ControlHints::Offer(legends);
	if (phrase.empty() && legends.empty()) {
		AsyncLog::InfoF(context, "[modal] %s: %zu nodes, none with speakable text", active.c_str(), snapshot.nodes.size());
		return;
	}
	// Queued, never interrupting: this is what the panel says AFTER its title.
	// The window announcer speaks that title the moment the panel opens, with
	// interrupt, so nothing stale is left ahead of this -- cutting in here only
	// ever cut the title off. MEASURED 2026-09-21: "Quest Log" was interrupted
	// 42 ms after it began by this reader speaking the act tabs' "I".
	if (!phrase.empty()) ScreenReader::Speak(phrase, false);
	ControlHints::SpeakAfter(context, legends);
}

bool Owes() {
	const uint64_t now = GetTickCount64();
	return (Death(g_lastPanel) && !g_selfReadSpoken && now < g_selfReadOpened + KillerMs) || g_passing.Waits(now);
}
bool OwesFall() { return Death(g_lastPanel) && BodyState::Falls(BodyState::Now()); }
}
