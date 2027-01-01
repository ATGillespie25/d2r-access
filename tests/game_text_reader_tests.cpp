#include "text_field.h"
#include "game_text_reader.h"
#include "game_session.h"
#include "interaction_reader.h"
#include "menu_actions.h"
#include "menu_cursor_service.h"
#include "menu_mouse.h"
#include "news_stand_in.h"
#include "place_here.h"
#include "quest_pane.h"
#include "tab_reader.h"
#include "native_ui.h"
#include "native_widgets.h"
#include "npc_speech.h"
#include "screen_reader.h"
#include "speech_strings.h"
#include "test_support.h"
#include "trade_service.h"

#include <windows.h>
#include <algorithm>

namespace {
using namespace D2RAccess;
std::vector<UiText::Snapshot> panels;
NativeUi::Focus focus;
std::vector<UiText::Announcement> speech;
std::string tabChange; // what TabReader reports this tick
std::vector<D2RL::Lifecycle::GameplayEventListener> listeners;
std::vector<std::string> openPanels;
int stops = 0, removed = 0;
bool inventoryOwns = false;
std::string interactionWords;    // what the interaction reader says again
uintptr_t interactionWidget = 0; // the control they are about
int interactionTicks = 0;
int inventorySnapshots = 0;
DialogueVoice::Option npcSpeech = DialogueVoice::Option::Unknown;
std::vector<std::string> withheld;
std::string questHelp;
int questHelpReads = 0;
bool automaticHints = false;
int namedAgain = 0, cursorNamedAgain = 0;
int openTab = 0;        // of the bar of tabs in a snapshot
bool clicking = false;  // the keyboard's click on a place is on its way

auto RegisterListener(const D2RL::PluginContext*, const D2RL::Lifecycle::GameplayEventListener* listener, D2RL::Lifecycle::ListenerHandle* handle) noexcept -> D2RL::Lifecycle::Result {
	listeners.push_back(*listener);
	*handle = listeners.size();
	return D2RL::Lifecycle::Result::Success;
}
auto UnregisterListener(const D2RL::PluginContext*, D2RL::Lifecycle::ListenerHandle) noexcept -> D2RL::Lifecycle::Result {
	++removed;
	return D2RL::Lifecycle::Result::Success;
}
const D2RL::LifecycleService lifecycle{
	.serviceSize = D2RL::LifecycleServiceSize, .serviceVersion = D2RL::LifecycleService::AbiVersion,
	.registerGameplayEventListener = RegisterListener, .unregisterGameplayEventListener = UnregisterListener,
};
auto Query(const D2RL::PluginContext*, D2RL::ServiceId id, uint32_t, const void** service) noexcept -> D2RL::ServiceQueryResult {
	if (id != D2RL::ServiceId::Lifecycle) return D2RL::ServiceQueryResult::Unavailable;
	*service = &lifecycle;
	return D2RL::ServiceQueryResult::Success;
}
const D2RL::PluginApi api{ .apiSize = D2RL::PluginApiSize, .queryService = Query };
const D2RL::PluginContext context{ .contextSize = sizeof(D2RL::PluginContext), .api = &api };

void Event(D2RL::Lifecycle::GameplayEventKind kind, int level = 0) {
	const D2RL::Lifecycle::GameplayEvent event{ .structSize = D2RL::Lifecycle::GameplayEventSize, .kind = kind, .sessionGeneration = 1, .currentValue = level };
	for (const auto& listener : listeners) if (listener.kind == kind) listener.callback(&context, &event, nullptr);
}
bool Settle() {
	bool owns = false;
	for (int i = 0; i < 4; ++i) {
		Sleep(60);
		owns = GameTextReader::Tick(&context);
	}
	return owns;
}

UiText::Snapshot Menu() {
	return { 1, 2, "NpcDialogPanel", UiText::Surface::Menu, {
		{1, -1, UiText::Kind::Other, "Root", "NpcDialogPanel", ""},
		{3, 0, UiText::Kind::Text, "Title", "TextBoxWidget", "Akara"},
		{2, 0, UiText::Kind::Button, "Talk", "ButtonWidget", "Hablar"},
	} };
}
}

namespace D2RAccess::HireNews { bool Keep(std::string_view, bool) { return false; } }
namespace D2RAccess::ClickWords { bool Keyboard() { return false; } }
std::string levelName; // as the level table has it; empty when unreadable
namespace D2RAccess::NativeEntities { std::string LevelName(uint32_t) { return levelName; } }
namespace D2RAccess::NativeUi {
uint64_t FocusSelection(uintptr_t) { return 0; }
int SelectedTab(uintptr_t) { return openTab; }
std::string FocusedTabText(uintptr_t) { return {}; }
Type Classify(uintptr_t widget) {
	for (const auto& panel : panels) {
		if (panel.panel == widget) return { panel.name, UiText::Kind::Other, panel.surface };
		for (const auto& node : panel.nodes) if (node.id == widget) return { node.type, node.kind, UiText::Surface::Other };
	}
	return {};
}
bool Visible(uintptr_t widget) { return widget != 0; }
Focus CurrentFocus() { return focus; }
std::vector<uintptr_t> Panels() {
	std::vector<uintptr_t> result;
	for (const auto& panel : panels) result.push_back(panel.panel);
	return result;
}
UiText::Snapshot Snapshot(uintptr_t widget, uintptr_t focused, uintptr_t) {
	if (widget == 80 || widget == 81 || widget == 82) ++inventorySnapshots;
	for (const auto& panel : panels) {
		if (panel.panel == widget) { auto result = panel; result.focus = focused; return result; }
		for (const auto& node : panel.nodes) if (node.id == widget) {
			auto result = UiText::Snapshot{widget, focused, panel.name, UiText::Surface::Other, {node}};
			result.nodes[0].parent = -1;
			return result;
		}
	}
	return {};
}
void Reset() {}
}
namespace D2RAccess::NativeWidgets {
bool SupportsTree() { return true; }
std::string ReadName(uintptr_t widget) {
	for (const auto& panel : panels) if (panel.panel == widget) return panel.name;
	return {};
}
}
namespace D2RAccess::FocusTracker { void Reset() {} }
namespace D2RAccess::TextField { Chat ReadChat() { return {}; } }
namespace D2RAccess::InteractionReader {
bool HandlesFocus(NativeUi::Focus current) { return current.widget == 81 || current.widget == 82; }
bool Tick(const D2RL::PluginContext*, uint64_t, NativeUi::Focus, bool conversation, std::string_view) { ++interactionTicks; return inventoryOwns && !conversation; }
void TickFrontEnd(const D2RL::PluginContext*) {}
void Reset() {}
void NameAgain() { ++namedAgain; }
std::string Repeat() { return interactionWords; }
bool RepeatIsFor(const PlaceSpeech::Place& place) { return place.widget == interactionWidget; }
}
namespace D2RAccess::MenuMouse { bool Busy() { return clicking; } }
namespace D2RAccess::MenuActions { uint64_t LastClick() { return 0; } }
namespace D2RAccess::MenuCursorService { void NameAgain() { ++cursorNamedAgain; } }
namespace D2RAccess::TabReader {
std::string Update(std::span<const uintptr_t>, NativeUi::Focus, bool) { return tabChange; }
std::string Caption(uintptr_t panel, int index, std::string caption) {
	return NativeWidgets::ReadName(panel).starts_with("QuestLogPanel") && !caption.empty() ? "Act " + std::to_string(index + 1) : caption;
}
void Reset() {}
std::string Detail() { return {}; }
}
namespace D2RAccess::NativeControllerHelp {
std::string ForFocus(NativeUi::Focus current) {
	++questHelpReads;
	return current.panel == 90 && current.widget == 91 ? questHelp : std::string{};
}
}
namespace D2RAccess::ControlHints {
void SpeakAfter(const D2RL::PluginContext*, std::string_view text) {
	if (automaticHints && !text.empty()) speech.push_back({std::string(text), false});
}
}
namespace D2RAccess::PanelState { const std::vector<std::string>& OpenPanels() { return openPanels; } }
namespace D2RAccess::NpcSpeech { DialogueVoice::Option Current() { return npcSpeech; } }
namespace D2RAccess::Localization {
std::string Text(std::string_view key) { return key == "merclevelup" ? "I feel much stronger now" : std::string{}; }
}
namespace D2RAccess::TradeService {
void NamePrompt(UiText::Readout&) {}
std::string FixNotice(std::string notice) { return notice; }
}
namespace D2RAccess::ModalReader { bool TakesNotice(std::string_view) { return false; } const std::string& Told() { static const std::string none; return none; } }
namespace D2RAccess::News { void Heard(Kind, const std::string& text) { speech.push_back({text, false}); } }
namespace D2RAccess::ScreenReader {
void Stop() { ++stops; }
bool Quiet() { return false; }
void Speak(std::string_view text, bool interrupt) { speech.push_back({std::string(text), interrupt}); }
void Lead(std::string_view text) { Speak(text, false); }
void Withhold(std::string_view text, std::string_view kind, std::string_view reason) {
	withheld.push_back(std::string(reason) + ", " + std::string(kind) + ": " + std::string(text));
}
}

// The live run of 2026-12-29, 17:53:52 to 17:53:58, a new character with one quest: "Quest Log", then "Quest Log, Den of
// Evil, ..., Close, Play Quest Dialogue" and "Tabs"; and on Close "Quest Log. I. Den of Evil. Kill all ... Close".
namespace {
std::vector<std::string> Heard() {
	std::vector<std::string> words;
	for (const auto& line : speech) words.push_back(line.text);
	speech.clear();
	return words;
}
using Words = std::vector<std::string>;

void QuestLog() {
	auto& book = PlaceSpeech::Shared();
	enum : uintptr_t { Panel = 200, Tabs, First, Second, Close };
	const auto land = [&](uintptr_t widget) { focus = {Panel, widget}; book.Landed(PlaceSpeech::PlaceOf(focus), false); };
	panels = {{Panel, 0, "QuestLogPanelExpansion", UiText::Surface::Menu, {
		{Panel, -1, UiText::Kind::Other, "Root", "QuestLogPanel", ""},
		{Tabs, 0, UiText::Kind::Tabs, "Tabs", "TabBarWidget", "I"},
		{206, 1, UiText::Kind::Text, "Text0", "TextBoxWidget", "I"},
		{207, 0, UiText::Kind::Text, "Title", "TextBoxWidget", "Quest Log"},
		{First, 0, UiText::Kind::QuestButton, "Quest0", "QuestLogButtonWidget", "Den of Evil"},
		{Second, 0, UiText::Kind::QuestButton, "Quest1", "QuestLogButtonWidget", "Sisters' Burial Grounds"},
		{208, 0, UiText::Kind::Text, "ShortDescription", "TextBoxWidget", ""},
		{209, 0, UiText::Kind::Text, "LongDescription", "TextBoxWidget", ""},
		{Close, 0, UiText::Kind::Button, "Cancel", "ButtonWidget", "Close"},
		{210, 0, UiText::Kind::Button, "Speech", "ButtonWidget", "Play Quest Dialogue"},
	}}};
	auto& nodes = panels[0].nodes;
	questHelp.clear(); speech.clear();
	book.Window("Quest Log"); // which the window announcer has just said
	land(First); clicking = true;
	Settle();
	Check(Heard().empty(), "with the click on a quest under way its place is not called empty");
	// The click is over, and the game has yet to change the pane: "Empty", and Backslash said it again (2026-12-30).
	QuestPane::Shared().Clicked(); clicking = false;
	Settle();
	Check(Heard().empty(), "nor before the game has selected it");
	QuestPane::Shared().Selected();
	clicking = false; nodes[6].text = "Den of Evil"; nodes[7].text = "Kill all the monsters in the Den.";
	Settle();
	Check(Heard() == Words{"Act 1. Den of Evil. Kill all the monsters in the Den."}, "the log opens with the act and the quest in one line: one cut the other off");
	land(Second); Settle();
	Check(Heard() == Words{Strings::Current().slotEmpty}, "a quest not given is empty, and the act is not said again");
	land(Tabs); Settle();
	Check(Heard() == Words{"Act 1"} && book.Named(PlaceSpeech::Here()), "the bar is called by its act, once: the cursor finds it named");
	land(Close); Settle();
	Check(Heard() == Words{"Close"} && book.Named(PlaceSpeech::Here()), "a button there is said alone, without the page");
	book.Again(PlaceSpeech::Here()); GameTextReader::RequestRepeat(); Settle();
	Check(Heard() == Words{"Close"} && book.Named(PlaceSpeech::Here()), "asked for again it is said once");
	land(Second); Settle(); (void)Heard();
	openTab = 1; nodes[1].text = nodes[2].text = "II"; nodes[5].id = 220;
	land(220); Settle();
	Check(Heard() == Words{std::string("Act 2. ") + Strings::Current().slotEmpty}, "another act the pad turned to is named, though its quest's place reads the same");
	openTab = 2; nodes[1].text = nodes[2].text = "III";
	book.Tab("Act 3"); Settle();
	Check(Heard() == Words{Strings::Current().slotEmpty}, "one a key turned to and named is not named again");
	openTab = 0; panels.clear(); focus = {}; Settle(); speech.clear();
}

// "Say again" on a place the interaction reader reads: the cursor finds it answered and adds nothing.
void SayAgainOfAnItem() {
	auto& book = PlaceSpeech::Shared();
	focus = {300, 81};
	const auto here = PlaceSpeech::PlaceOf(focus);
	interactionWords = "Belt slot 1. Minor Healing Potion"; interactionWidget = 81; inventoryOwns = true;
	book.Again(here); speech.clear();
	GameTextReader::RequestRepeat(); Settle();
	Check(Heard() == Words{interactionWords} && book.Named(here), "say again is said once, and the place counts as named");
	interactionWidget = 82;
	book.Again(here);
	GameTextReader::RequestRepeat(); Settle();
	Check(Heard() == Words{interactionWords} && !book.Named(here), "words left from another control leave this one to be named");
	interactionWords.clear(); inventoryOwns = false; focus = {}; Settle(); speech.clear();
}
}

int main() {
	using namespace D2RAccess;
	using D2RL::Lifecycle::GameplayEventKind;
	Strings::Select(Strings::Language::esES);
	Check(GameSession::Register(&context) && GameTextReader::Register(&context), "subscribes to the game session");
	panels = {Menu()}; focus = {1, 2};
	Check(!Settle() && speech.empty(), "preloaded in-game UI is silent in front end");
	Event(GameplayEventKind::GameJoined);
	Check(!Settle() && speech.empty(), "loading waits for the local player");
	Event(GameplayEventKind::LocalPlayerReady);
	Check(Settle() && speech.size() == 1 && speech.back().text == "Akara. Hablar", "ready player enables conversation and owns focus");
	speech.clear(); Settle();
	Check(speech.empty(), "unchanged menu remains silent across polls");
	panels.push_back({10, 11, "ScrollSpeechPanel", UiText::Surface::Narrative, {
		{10, -1, UiText::Kind::Other, "Root", "ScrollSpeechPanel", ""},
		{11, 0, UiText::Kind::Text, "ScrollingText", "TextBoxWidget", std::string(5000, 'a')},
	}});
	focus = {10, 11};
	Check(Settle() && speech.size() == 1 && speech.back().text.size() == 5000, "complete speech replaces NPC menu");
	speech.clear();
	GameTextReader::RequestRepeat(); Settle();
	Check(speech.size() == 1 && speech.back().text.size() == 5000, "manual repeat retains full speech");
	speech.clear(); panels.back().nodes.back().text = "Otra cosa que decir";
	Settle();
	Check(speech.size() == 1 && speech.back().text == "Otra cosa que decir" && withheld.empty(),
		"with the NPC Speech option unknown the dialogue is read");
	for (const auto option : {DialogueVoice::Option::AudioOnly, DialogueVoice::Option::AudioAndText}) {
		const std::string line = option == DialogueVoice::Option::AudioOnly ? "Una frase con voz" : "Otra frase con voz";
		npcSpeech = option; speech.clear(); withheld.clear(); panels.back().nodes.back().text = line;
		const int beforeVoice = stops;
		Check(Settle() && speech.empty(), "voiced dialogue is not read, and nothing behind it is read instead");
		Check(stops == beforeVoice + 1, "what was being read stops for the voice");
		Check(withheld.size() == 1 && withheld.back() == "game voice, dialogue: " + line, "the line held back is logged with its reason");
		Settle();
		GameTextReader::RequestRepeat(); Settle();
		Check(speech.size() == 1 && speech.back().text == line, "asked for, the text held back is read");
		Check(withheld.size() == 1, "and the line is logged once");
	}
	// A prompt over the dialogue closes: the same line, still open, is not news.
	panels.push_back({20, 21, "ConfirmationModal", UiText::Surface::Other, {{21, -1, UiText::Kind::Button, "Confirm", "ButtonWidget", "Aplicar"}}});
	focus = {20, 21}; Settle(); panels.pop_back(); focus = {10, 11}; speech.clear();
	Check(Settle() && speech.empty() && withheld.size() == 1, "a prompt closing over it neither reads nor logs the line again");
	const auto dialogue = panels.back();
	panels.pop_back(); focus = {1, 2}; speech.clear();
	Check(Settle() && speech.size() == 1 && speech.back().text == "Akara. Hablar", "the choices are read though dialogue is voiced");
	panels.push_back(dialogue); focus = {10, 11}; speech.clear();
	Check(Settle() && speech.empty() && withheld.size() == 2, "the same line in a new dialogue is held and logged again");
	Check(!GameTextReader::VoicedDialogue(), "voiced dialogue is not read unless the player asks for it");
	GameTextReader::SetVoicedDialogue(true); withheld.clear();
	panels.back().nodes.back().text = "Leída sobre la voz"; Settle();
	Check(speech.size() == 1 && speech.back().text == "Leída sobre la voz" && withheld.empty(), "with the setting on it is read over the voice");
	GameTextReader::SetVoicedDialogue(false);
	npcSpeech = DialogueVoice::Option::TextOnly; speech.clear(); panels.back().nodes.back().text = "Solo texto"; Settle();
	Check(speech.size() == 1 && speech.back().text == "Solo texto" && withheld.empty(), "on text only it is read");
	panels.back().nodes.back().text = std::string(5000, 'a'); Settle();
	npcSpeech = DialogueVoice::Option::AudioAndText;
	speech.clear(); panels.pop_back(); focus = {1, 2};
	Check(Settle() && speech.size() == 1 && speech.back().text == "Akara. Hablar", "closing dialogue restores the NPC menu");
	speech.clear();
	panels.push_back({20, 21, "ConfirmationModal", UiText::Surface::Other, {{21, -1, UiText::Kind::Button, "Confirm", "ButtonWidget", "Aplicar"}}});
	focus = {20, 21}; const int beforeStop = stops;
	Check(!Settle() && speech.empty() && stops > beforeStop, "another modal covers NPC and returns focus to existing reader");
	panels.pop_back(); focus = {1, 2}; speech.clear();
	Check(Settle() && speech.size() == 1, "return from a covering modal reannounces the NPC");
	// The shop refuses in the same box, and the cursor stays on the goods (2026-12-27).
	const auto townsfolk = panels;
	panels = {Menu(), {60, 61, "VendorPanelLayout", UiText::Surface::Other, {{61, -1, UiText::Kind::Button, "Repair", "ButtonWidget", "Reparar"}}}};
	panels[0].nodes.resize(1); // behind an open shop it stands empty
	openPanels = {"NpcDialogPanel", "VendorPanelLayout"}; focus = {60, 61}; Settle(); speech.clear();
	panels[0].nodes.push_back({3, 0, UiText::Kind::Text, "Title", "TextBoxWidget", "No tienes suficiente oro"});
	panels[0].nodes.push_back({4, 0, UiText::Kind::ListItem, "ListItem0", "HoverListItemWidget", ""});
	Settle();
	Check(speech.size() == 1 && speech[0].text == "No tienes suficiente oro" && speech[0].interrupt, "a shop's refusal is read while the cursor is on the goods");
	Settle();
	Check(speech.size() == 1 && namedAgain == 0, "once");
	GameTextReader::RequestRepeat(); Settle();
	Check(speech.size() == 2 && speech[1].text == "No tienes suficiente oro", "and again when asked for");
	panels[0].nodes.resize(1); Settle();
	Check(namedAgain == 1 && cursorNamedAgain == 1, "when it closes the cursor's place is named again");
	panels = townsfolk; openPanels.clear(); focus = {1, 2}; Settle();
	speech.clear();
	panels.push_back({30, 0, "HUDLevelNames", UiText::Surface::Area, {{31, -1, UiText::Kind::Text, "NameText", "TextBoxWidget", "Páramo Sangriento"}}});
	Settle();
	Check(speech.size() == 1 && !speech.back().interrupt, "area name never interrupts an active conversation");
	panels.pop_back(); Settle(); speech.clear();
	panels.push_back({30, 0, "HUDLevelNames", UiText::Surface::Area, {
		{31, -1, UiText::Kind::Text, "NameText", "TextBoxWidget", "Páramo Sangriento"},
		{32, -1, UiText::Kind::Text, "DesecratedText", "TextBoxWidget", "Aterrorizado"}}});
	Settle();
	Check(speech.size() == 1 && speech.back().text == "Páramo Sangriento. Aterrorizado", "a terror zone's banner says the game's word after the area's name");
	panels.pop_back(); Settle(); speech.clear();
	const auto banner = [](std::string name, std::string under = {}) {
		panels.push_back({30, 0, "HUDLevelNames", UiText::Surface::Area, {{31, -1, UiText::Kind::Text, "NameText", "TextBoxWidget", name}}});
		if (!under.empty()) panels.back().nodes.push_back({32, -1, UiText::Kind::Text, "DesecratedText", "TextBoxWidget", under});
	};
	levelName = "Pantano de Sangre";
	Event(GameplayEventKind::LevelChanged, 2);
	Check(speech.size() == 1 && speech.back().text == "Pantano de Sangre", "an area is named as the level changes, by the level's own name");
	banner("Entrando en el Pantano de Sangre"); Settle();
	Check(speech.size() == 1, "and the banner that follows says nothing more");
	panels.pop_back(); Settle(); banner("Entrando en el Pantano de Sangre"); Settle();
	Check(speech.size() == 1, "nor does one that comes up again in the same area");
	panels.pop_back(); Settle();
	Event(GameplayEventKind::LevelChanged, 3); banner("Entrando en el Pantano de Sangre", "Aterrorizado"); Settle();
	Check(speech.size() == 3 && speech.back().text == "Aterrorizado", "a terror zone's word is added from the banner");
	speech.clear(); News::waits = true;
	panels.pop_back(); Settle();
	Event(GameplayEventKind::LevelChanged, 4); banner("Entrando en el Pantano de Sangre", "Aterrorizado"); Settle();
	Check(speech.back().text == "Pantano de Sangre. Aterrorizado", "with the name, while that still waits");
	News::waits = false;
	panels.pop_back(); Settle(); speech.clear(); levelName.clear();
	Event(GameplayEventKind::LevelChanged, 5);
	Check(speech.empty(), "a name that can't be read is not made up");
	banner("Entrando en el Páramo"); Settle();
	Check(speech.size() == 1 && speech.back().text == "Entrando en el Páramo", "and then the banner is said as it is");
	speech.clear(); GameTextReader::SetEnabled(false);
	Check(!Settle() && speech.size() == 1 && speech.back().text == Strings::Current().gameTextDisabled, "feature can be disabled");
	speech.clear(); GameTextReader::SetEnabled(true); Settle();
	Check(!speech.empty() && speech.front().text == Strings::Current().gameTextEnabled, "reenabling announces mode and rebuilds context");
	panels.clear(); focus = {}; Settle(); speech.clear();
	const std::string warning = "Solo disponible en partidas de clásico y de expansión";
	panels.push_back({40, 0, "HUDMessagePanel", UiText::Surface::NotificationFeed, {
		{40, -1, UiText::Kind::Other, "Root", "HUDMessagePanel", ""},
		{41, 0, UiText::Kind::NotificationList, "Messages", "ChatListWidget", ""},
		{42, 1, UiText::Kind::ListItem, "ChatEntryTemplate", "ListItemWidget", ""},
		{43, 2, UiText::Kind::LinkedText, "MessageText", "TextBoxWithLinksWidget", warning},
	}});
	Check(!Settle() && speech.size() == 1 && speech.back().text == warning && !speech.back().interrupt, "G-style notice reads without controller focus and does not interrupt");
	panels[0].nodes[1].text = warning;
	panels[0].nodes[1].contentId = 100;
	speech.clear(); Settle();
	Check(speech.empty(), "persistent G warning is not repeated");
	panels[0].nodes[1].contentId = 101;
	Check(!Settle() && speech.size() == 1 && speech.back().text == warning, "second G delivery reads even with identical visible text");
	speech.clear(); Settle();
	Check(speech.empty(), "second G delivery does not repeat on later polls");
	GameTextReader::RequestRepeat(); Settle();
	Check(speech.size() == 1 && speech.back().text == warning, "repeat works for the current notification");
	panels.push_back(Menu()); focus = {1, 2}; Settle(); speech.clear();
	panels[0].nodes.back().text = "A new system message";
	Check(Settle() && speech.size() == 1 && speech.back().text == "A new system message" && !speech.back().interrupt, "notifications coexist with an NPC conversation without stealing focus");
	speech.clear();
	panels[0].nodes.back().text = "I feel much stronger now";
	Check(Settle() && speech.size() == 1 && speech.back().text.find("I feel much stronger now") != std::string::npos
		&& speech.back().text != "I feel much stronger now", "the mercenary's level-up line says who speaks");
	speech.clear(); GameTextReader::SetMercenaryBark(false);
	panels[0].nodes.back().text = "A newer system message"; Settle();
	panels[0].nodes.back().text = "I feel much stronger now"; speech.clear();
	Check(Settle() && speech.size() == 1 && speech.back().text == "I feel much stronger now", "and only the line itself with the switch off");
	GameTextReader::SetMercenaryBark(true);
	const auto named = GameTextReader::NameSpeaker("I feel much stronger now");
	Check(named != "I feel much stronger now" && named.find("I feel much stronger now") != std::string::npos
		&& GameTextReader::NameSpeaker("Akara") == "Akara", "the same naming serves the world target's tooltip");
	panels.pop_back(); focus = {};
	panels[0].nodes.clear(); Settle(); speech.clear();
	panels.push_back({50, 0, "NotificationPanel", UiText::Surface::Notice, {{51, -1, UiText::Kind::Text, "Prompt", "TextBoxWidget", "An informative notice"}}});
	Check(!Settle() && speech.size() == 1 && speech.back().text == "An informative notice", "unfocused temporary information panel is readable");
	speech.clear(); GameTextReader::SetEnabled(false); Settle(); speech.clear();
	panels.back().nodes[0].text = "Disabled notice";
	Check(!Settle() && speech.empty(), "disabling game text also disables notifications");
	GameTextReader::SetEnabled(true); Settle();
	panels = {{80, 81, "PlayerInventoryExpansionLayout", UiText::Surface::Other,
		{{81, -1, UiText::Kind::InventoryGrid, "grid", "InventoryGridWidget", ""}}}};
	focus = {80, 81}; inventoryOwns = true;
	Check(Settle() && GameTextReader::Tick(&context), "inventory retains focus ownership between text polls");
	Check(inventorySnapshots == 0, "conversation reader does not walk and discard the inventory tree or grid");
	focus.widget = 82;
	Check(Settle() && inventorySnapshots == 0, "focused inventory button avoids the discarded full panel/fallback walks");
	focus.widget = 81;
	GameTextReader::RequestDump(); Settle();
	Check(inventorySnapshots == 1, "explicit diagnostics can still inspect the inventory tree");
	const int beforeDisable = stops;
	GameTextReader::SetEnabled(false); Settle();
	const int disabledTicks = interactionTicks;
	Settle();
	Check(stops > beforeDisable && interactionTicks == disabledTicks, "disabling text stops inventory speech and polling");
	inventoryOwns = false; GameTextReader::SetEnabled(true); Settle();
	panels = {{90, 91, "QuestLogPanelExpansion", UiText::Surface::Menu, {
		{90, -1, UiText::Kind::Other, "Root", "QuestLogPanel", ""},
		{91, 0, UiText::Kind::QuestButton, "Quest0", "QuestLogButtonWidget", "Den of Evil"},
		{92, 0, UiText::Kind::Text, "ShortDescription", "TextBoxWidget", "Den of Evil"},
		{93, 0, UiText::Kind::Text, "LongDescription", "TextBoxWidget", "Monsters left: 3"},
	}}};
	focus = {90, 91}; speech.clear(); questHelp = "Y: Play Quest Dialogue";
	Check(Settle() && speech.size() == 1 && speech.back().text == "Den of Evil. Monsters left: 3",
		"quest selection speaks its details; the controller action is a hint, not part of them");
	GameTextReader::RequestRepeat(); speech.clear(); Settle();
	Check(speech.size() == 1 && speech.back().text == "Den of Evil. Monsters left: 3",
		"repeat reads the same details");
	panels[0].nodes[3].text = "Monsters left: 2"; speech.clear();
	Check(Settle() && speech.size() == 1 && speech.back().text == "Monsters left: 2" && !speech.back().interrupt,
		"journal counter updates do not repeat the title or unchanged action hint");
	questHelp.clear(); speech.clear();
	Check(Settle() && speech.empty(), "a footer disappearing does not interrupt the quest objective");
	questHelp = "Y: Play Quest Dialogue"; speech.clear(); automaticHints = true;
	Check(Settle() && speech.size() == 1 && speech.back().text == "Y: Play Quest Dialogue" && !speech.back().interrupt,
		"with autodetail and control tooltips on a newly available action hint is queued once");
	automaticHints = false;
	Check(questHelpReads > 0, "controller help is consulted for a populated quest selection");
	// A tab switch: the name leads. The window behind it says nothing at all on
	// that tick -- it used to start speaking and be cut off mid-word by the name
	// a moment later -- and follows on the next tick, queued behind it.
	panels[0].nodes[3].text = "Monsters left: 1"; speech.clear(); tabChange = "Quest Log";
	Settle();
	Check(speech.empty(), "the window says nothing on the tick its tab changed");
	tabChange.clear();
	Check(Settle() && speech.size() == 1 && speech.back().text == "Monsters left: 1" && !speech.back().interrupt,
		"and follows on the next tick without interrupting the name it queues behind");
	// A Chronicle category of undiscovered uniques: rows read alone, each with the same words.
	const auto previousPanels = panels;
	const auto previousFocus = focus;
	panels = {{70, 71, "ChronicleUniquesListPanel", UiText::Surface::Other, {
		{70, -1, UiText::Kind::Other, "Root", "ChronicleUniquesListPanel", ""},
		{71, 0, UiText::Kind::ListItem, "ListItem", "ChronicleItemListItem", "Anillo"},
		{72, 0, UiText::Kind::ListItem, "ListItem", "ChronicleItemListItem", "Anillo"},
	}}};
	speech.clear(); focus = {70, 71}; Settle();
	Check(speech.size() == 1 && speech.back().text == "Anillo", "a row read alone is heard");
	speech.clear(); focus = {70, 72}; Settle();
	Check(speech.size() == 1 && speech.back().text == "Anillo", "and so is the next row with the same words");
	speech.clear(); Settle();
	Check(speech.empty(), "while the same row stays silent");
	panels = previousPanels; focus = previousFocus; speech.clear(); Settle(); speech.clear();
	const int populatedQuestHelpReads = questHelpReads;
	panels[0].nodes[2].text.clear(); panels[0].nodes[3].text.clear(); speech.clear(); Settle();
	Check(questHelpReads == populatedQuestHelpReads, "an unpopulated quest detail pane does not acquire controller actions");
	{
		const auto keptPanels = panels;
		const auto keptFocus = focus;
		panels.clear(); focus = {};
		Check(!Settle() && !GameTextReader::Tick(&context), "in play the focus reader has its turn");
		int before = interactionTicks;
		(void)GameTextReader::Tick(&context); (void)GameTextReader::Tick(&context);
		Check(interactionTicks == before, "and play is not read in every update");
		focus = {80, 81}; inventoryOwns = true; before = interactionTicks;
		Check(GameTextReader::Tick(&context) && interactionTicks == before + 1, "a button that has just got the focus is read in that update, and is not the focus reader's to name first");
		Check(GameTextReader::Tick(&context) && interactionTicks == before + 2, "with a window open every update is");
		inventoryOwns = false;
		panels = keptPanels; focus = keptFocus; Settle(); speech.clear();
	}
	QuestLog();
	SayAgainOfAnItem();
	speech.clear(); Event(GameplayEventKind::GameLeft);
	Check(!Settle() && speech.empty(), "leaving the game clears speech context");
	GameTextReader::Unregister();
	GameSession::Unregister();
	Check(removed == static_cast<int>(listeners.size()), "all lifecycle listeners are removed");
	Passed();
}
