#include "window_announcer.h"

#include "async_log.h"
#include "close_cause.h"
#include "dialog_answer.h"
#include "generated/panel_titles.h"
#include "localization.h"
#include "native_widgets.h"
#include "panel_readers.h"
#include "panel_state.h"
#include "panel_text.h"
#include "place_here.h"
#include "question_reader.h"
#include "screen_reader.h"
#include "speech_strings.h"
#include "ui_text.h"
#include "update_count.h"

#include <windows.h>

#include <algorithm>
#include <cstdio>
#include <string>
#include <utility>
#include <vector>

namespace D2RAccess::WindowAnnouncer {
namespace {
// The layout's own title is there first, and nothing tells when the game has set its own: it is read this long after the
// panel opened, and not in the next update, which may be that long itself. Guess.
constexpr uint64_t RuntimeTitleDelayMs = 120, RuntimeTitleUpdates = 2;
const std::string RuntimeTitlePath[] = {"Title"};

constexpr std::string_view MainMenuPanel = "MainMenuPanel";
// Character select's difficulty window has no title widget; the game's own
// "Select Difficulty" names it, not its layout name (a tester, 2026-10-30).
constexpr std::string_view DifficultyPanel = "CharacterDifficultyModal", SelectDifficultyKey = "strselectdiff";
// The credits have no title widget either: the main menu's "Credits" button names them, not
// "Credits Modal" (a tester, 2026-11-02).
constexpr std::string_view CreditsPanel = "CreditsModal", CreditsKey = "strGameCredits";
// The rebinding window's close is said as what it bound (SkillBarService).
constexpr std::string_view RebindPanel = "ButtonBindingModal";
constexpr std::string_view DeletePanel = "DeleteCharacterModal", GoldPanel = "DropGoldModal";

// CharacterCreatePanelHD.json fills its "ClassDescription" text box at
// runtime; the texts are these string-table records (local/lng/strings/ui.json),
// keyed here by the class key the Hover message carries.
struct ClassDescription { std::string_view key, description; };
constexpr ClassDescription ClassDescriptions[] = {
	{"Amazon", "strAmazonDesc"}, {"Assassin", "strAssDesc"}, {"Barbarian", "strBarbDesc"}, {"Druid", "strDruDesc"},
	{"Necromancer", "strNecroDesc"}, {"Paladin", "strPalDesc"}, {"Sorceress", "strSorcDesc"}, {"Warlock", "strWarlockDesc"},
};

enum class How { Title, Cut, Heading, Closing, Selection };
struct Word { How how; std::string text; };
std::vector<Word> g_words;
struct { std::string panel; UpdateCount::Moment opened; } g_runtime;
std::string g_lastSelection;
bool g_deleted = false; // character select's order to delete comes just before its modal closes (a tester, 2026-10-22)
bool g_gold = false;    // a confirmed gold window closes as the gold moves; the move is the news (a tester, 2026-10-23)

std::string Phrase(const char* format, const std::string& subject) {
	char phrase[256]{};
	std::snprintf(phrase, sizeof(phrase), format, subject.c_str());
	return phrase;
}

// Localized title from the generated layout table, or empty when the panel has none.
std::string LayoutTitle(std::string_view panel) {
	for (const auto& entry : Generated::PanelTitles)
		if (panel == entry.panel) return Localization::Text(entry.stringKey);
	// The game's strings have no plain "Main Menu" (only "Return to Main Menu").
	if (panel == MainMenuPanel) return Strings::Current().mainMenu;
	if (panel == DifficultyPanel) return Localization::Text(SelectDifficultyKey);
	if (panel == CreditsPanel) return Localization::Text(CreditsKey);
	return {};
}

// Helper panels (tooltips layer, link bars, loading overlays) open and close constantly; only screens, titled panels
// and dialogs are worth hearing.
bool Heard(std::string_view panel, bool exclusive, const std::string& title) {
	return PanelReaders::Of(panel).title != PanelReaders::Title::None
		&& (exclusive || !title.empty() || panel.ends_with(DialogAnswer::ModalSuffix));
}

std::string Spoken(std::string_view panel, const std::string& title) {
	const std::string given = PanelState::TitleOf(panel); // set as it opened
	return !given.empty() ? given : title.empty() ? PanelText::Words(panel) : title;
}

// Class hover: the name once per change, and what the class is behind it.
void SaySelection(const std::string& item) {
	if (item == g_lastSelection) return;
	g_lastSelection = item;
	std::string label = Localization::Text(item);
	if (label.empty()) label = item;
	// The keyboard's cursor names the class it lands on, and the game's message for it comes right behind. A figure
	// has its class's key for a name; the message can be of one the cursor has left.
	auto here = PlaceSpeech::Here();
	if (here && NativeWidgets::ReadName(here.widget) != item) here = {};
	if (const auto line = PlaceSpeech::Shared().Name(PlaceSpeech::By::Message, here, label, true); !line.text.empty())
		ScreenReader::Speak(line.text, line.interrupt);
	if (const auto entry = std::ranges::find(ClassDescriptions, item, &ClassDescription::key); entry != std::end(ClassDescriptions))
		if (const std::string text = Localization::Text(entry->description); !text.empty()) ScreenReader::Speak(text, false);
}

void SayTitle(const D2RL::PluginContext* context, const std::string& title) {
	const std::string phrase = Phrase(Strings::Current().panelOpened, title);
	AsyncLog::InfoF(context, "[window] \"%s\" (interrupts)", phrase.c_str());
	// Held: the first focus the game gives the panel a moment later cut it off (a tester, 2026-10-15: "Main Menu" cut
	// off by the character it lands on).
	ScreenReader::Urge(phrase);
	// Cleaned as the tab reader cleans a tab's text, so the switcher's report of this same panel compares equal.
	PlaceSpeech::Shared().Window(UiText::Clean(title));
}

void Say(const D2RL::PluginContext* context, const Word& word) {
	switch (word.how) {
	case How::Title: SayTitle(context, word.text); return;
	case How::Selection: SaySelection(word.text); return;
	case How::Closing:
		// Asked here and not as the message comes, which can be before the key's own update.
		if (CloseCause::ByKey()) { ScreenReader::Withhold(word.text, "window", "told by a key"); return; }
		break;
	default: break;
	}
	// The window path's own line: the log then shows which path said a name.
	AsyncLog::InfoF(context, "[window] \"%s\"%s", word.text.c_str(), word.how == How::Cut ? " (interrupts)" : "");
	if (word.how == How::Heading) ScreenReader::Urge(word.text);
	else ScreenReader::Speak(word.text, word.how == How::Cut);
}

void TickRuntimeTitle(const D2RL::PluginContext* context) {
	if (g_runtime.panel.empty() || !UpdateCount::Passed(g_runtime.opened, GetTickCount64(), RuntimeTitleDelayMs, RuntimeTitleUpdates)) return;
	const std::string panel = std::exchange(g_runtime.panel, {});
	const auto& open = PanelState::OpenPanels();
	if (std::ranges::find(open, panel) == open.end()) return;
	std::string title = UiText::Clean(NativeWidgets::TextAt(panel, RuntimeTitlePath));
	AsyncLog::InfoF(context, "[modal] %s title: \"%s\"", panel.c_str(), title.c_str());
	if (title.empty()) title = LayoutTitle(panel);
	else PanelState::Titled(panel, title);
	SayTitle(context, title);
}
}

void Opened(const D2RL::PluginContext* context, std::string_view panel, bool exclusive) {
	const std::string title = LayoutTitle(panel), spoken = Spoken(panel, title);
	PanelState::Opened(panel);
	if (PanelReaders::Question(panel)) {
		AsyncLog::InfoF(context, "[window] %.*s opens with its question", static_cast<int>(panel.size()), panel.data());
		QuestionReader::Opened(panel);
		return;
	}
	if (!Heard(panel, exclusive, title)) return;
	if (PanelReaders::Of(panel).title == PanelReaders::Title::Runtime) {
		g_runtime = {std::string(panel), UpdateCount::At(GetTickCount64())};
	} else g_words.push_back({How::Title, spoken});
}

void Closed(const D2RL::PluginContext* context, std::string_view panel) {
	const std::string title = LayoutTitle(panel), spoken = Spoken(panel, title); // read before the close clears it
	const bool top = PanelState::Closed(panel);
	if (panel == DeletePanel && std::exchange(g_deleted, false)) {
		g_words.push_back({How::Heading, Strings::Current().characterDeleted});
		return;
	}
	if (panel == GoldPanel && std::exchange(g_gold, false)) return;
	if (!top || panel == RebindPanel) return;
	// What was asked is answered, and the menu under it names itself.
	if (PanelReaders::Question(panel)) AsyncLog::InfoF(context, "[window] %.*s closed", static_cast<int>(panel.size()), panel.data());
	else if (Heard(panel, false, title)) g_words.push_back({How::Closing, Phrase(Strings::Current().panelClosed, spoken)});
}

void Toggled(std::string_view panel) { g_words.push_back({How::Cut, Phrase(Strings::Current().panelToggled, Spoken(panel, LayoutTitle(panel)))}); }
void Selected(std::string_view key) { if (!key.empty()) g_words.push_back({How::Selection, std::string(key)}); }
void CharacterDeleted() { g_deleted = true; }
void GoldMoved() { g_gold = true; }
void Binding() { g_words.push_back({How::Cut, Strings::Current().keyBindPrompt}); }

void Loading(const D2RL::PluginContext* context) {
	g_words.clear();
	Say(context, {How::Cut, Strings::Current().loading});
}

void Tick(const D2RL::PluginContext* context) {
	for (const auto& word : std::exchange(g_words, {})) Say(context, word);
	TickRuntimeTitle(context);
}

void Reset() {
	g_words.clear();
	g_runtime = {};
	g_lastSelection.clear();
	g_deleted = g_gold = false;
}
}
