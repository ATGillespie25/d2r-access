#include "multiplayer_part.h"

#include "async_log.h"
#include "character_rows.h"
#include "frontend_native_fallback.h"
#include "localization.h"
#include "menu_actions.h"
#include "menu_cursor_service.h"
#include "menu_model.h"
#include "menu_mouse.h"
#include "multiplayer_reader.h"
#include "native_list_rows.h"
#include "native_memory.h"
#include "native_text_box.h"
#include "native_ui.h"
#include "native_widgets.h"
#include "patience.h"
#include "phrase.h"
#include "place_speech.h"
#include "screen_reader.h"
#include "speech_strings.h"
#include "text_field_edit.h"

#include <windows.h>

#include <algorithm>
#include <cmath>
#include <utility>

namespace D2RAccess::MultiplayerPart {
namespace {
using MenuModel::Entry;
using MultiplayerLists::Raises;
using UiText::Kind;

// Policy.
// Waits for the loader's own answer, as nothing signals a press that changed nothing, or a page being filled.
constexpr uint64_t OutcomeMs = 600; // from a press to its outcome being said, changed or not
constexpr uint64_t PageMs = 200;    // from a page of details opening to its words standing,
constexpr int PageUpdates = 3;      // and so many updates, for a slow one
constexpr uint64_t LookMs = 160;    // how often what is waited for is looked at

// A small button that was pressed, and the words it had: what is said is what it says after.
struct Pressed { uintptr_t widget = 0; std::string line; uint64_t until = 0; DWORD clipboard = 0; };
Pressed g_pressed;
struct Stepped { uintptr_t widget = 0; uint64_t look = 0; };
Stepped g_stepped;
struct Page { uintptr_t bar = 0; int tab = 0; uint64_t since = 0; bool open = false; Patience filling{PageUpdates, PageMs}; };
Page g_page;
MultiplayerLists::Wait g_wait;
struct Told { std::string front, text; };
Told g_told; // the words of the panel in front, as the cursor read them
uint64_t g_look = 0;

// The controls of a part are the menu's entries in their order, less those of other panels.
const Entry* EntryOf(const MenuPart::At& at) {
	int index = at.stop.control;
	for (const auto& entry : MenuModel::Entries()) {
		if (NativeWidgets::ReadName(entry.panel) != MultiplayerWindow::Panel) continue;
		if (index-- == 0) return &entry;
	}
	return nullptr;
}
const Entry* Beside(const Entry& entry, std::string_view name) {
	const auto found = std::ranges::find_if(MenuModel::Entries(), [&](const Entry& other) { return other.panel == entry.panel && other.name == name; });
	return found == MenuModel::Entries().end() ? nullptr : &*found;
}

UiText::Snapshot SnapshotOf(uintptr_t panel, uintptr_t widget) {
	const uintptr_t front = MenuModel::Front().widget;
	return NativeUi::Snapshot(front ? front : panel, widget, panel);
}

// The difficulty chosen in the host's form, which only a frame drawn over its button shows (READ in the loader's
// layout names; INFERRED that it stands beside the buttons). Nothing when that cannot be told.
bool Marked(const Entry& entry) {
	const uintptr_t parent = NativeUi::Parent(entry.widget);
	const uintptr_t mark = parent ? NativeWidgets::FindChild(parent, MultiplayerLists::DifficultyMark) : 0;
	const auto frame = mark && NativeUi::Visible(mark) ? NativeUi::LocalRect(mark) : std::nullopt;
	const auto button = frame ? NativeUi::LocalRect(entry.widget) : std::nullopt;
	return button && button->width > 0 && std::abs(frame->x + frame->width / 2 - button->x - button->width / 2) < button->width / 2;
}

// A control with no caption of its own: the label the layout gives its name, "UnlistedLabel", else that name in words.
std::string Called(const UiText::Snapshot& snapshot, const std::string& name) {
	const auto label = std::ranges::find(snapshot.nodes, MultiplayerLists::Stem(name) + "Label", &UiText::Node::name);
	const auto text = label == snapshot.nodes.end() ? std::string{} : UiText::Clean(label->text);
	return text.empty() ? MultiplayerLists::Spelled(name) : text;
}

FrontendNativeFallback::Readout Read(const Entry& entry) {
	const NativeMemory::ReadScope scope;
	const auto snapshot = SnapshotOf(entry.panel, entry.widget);
	auto readout = FrontendNativeFallback::Describe(snapshot);
	// The game's button state is not in every class's node.
	readout.enabled = readout.enabled && NativeUi::ButtonDisabled(entry.widget) != true;
	const auto label = Localization::Text(readout.labelKey);
	if (!label.empty()) readout.text = label;
	else if (Raises(entry.name) ? readout.text.empty() || readout.text == readout.value || readout.text == entry.name
		: readout.text.empty() || readout.text == entry.name) readout.text = Called(snapshot, entry.name);
	else if (const auto hint = UiText::Clean(NativeWidgets::ReadText(entry.widget)); !hint.empty() && (readout.kind == Kind::Toggle || readout.kind == Kind::Button)) {
		// A tooltip is drawn into the caption, or stands for a missing one. On a button it says what that does; a box
		// is called by its name, and the state is not to wait behind an explanation.
		if (auto name = MultiplayerLists::WithoutHint(readout.text, hint); name != readout.text) {
			readout.text = std::move(name);
			readout.detail = hint;
		} else if (readout.text == hint && readout.kind == Kind::Toggle) {
			readout.text = Called(snapshot, entry.name);
			readout.detail = hint;
		}
	}
	readout.nameless = false; // Called has words for it
	if (NativeTextBox::Masked(entry.widget))
		if (const auto secret = NativeTextBox::SecretOf(entry.widget); secret && secret->characters) readout.contents = TextField::CountWords(secret->characters);
	return readout;
}

bool IsOff(const Entry& entry) { return NativeUi::Enabled(entry.widget) == false || NativeUi::ButtonDisabled(entry.widget) == true; }

// Of a number, by the button that raises it.
MultiplayerLists::Number Presses(const Entry& raises, bool up) {
	const auto* lower = Beside(raises, MultiplayerLists::LowerOf(raises.name));
	const bool raise = !IsOff(raises), lowers = lower && !IsOff(*lower);
	return MultiplayerLists::Pressed(up ? raise : lowers, up ? lowers : raise);
}

std::string LineOf(const Entry& entry, GridJump::Cell cell) {
	const auto& strings = Strings::Current();
	const auto chosen = [&](std::string words, bool is) { return is ? words + strings.listSeparator + strings.selected : words; };
	if (entry.kind == Kind::Tabs && entry.cells) return chosen(MenuModel::TabText(entry, cell.x), NativeUi::SelectedTab(entry.widget) == cell.x);
	if (entry.kind == Kind::ListItem)
		return MultiplayerLists::Row(FrontendNativeFallback::DescribeRow(NativeUi::Snapshot(entry.widget, entry.widget)).text);
	auto readout = Read(entry);
	readout.detail.clear(); // Where has it
	// The number is changed with the arrows, as a slider is; the button under it is not what it is.
	if (Raises(entry.name)) {
		readout.kind = Kind::Other;
		readout.enabled = Presses(entry, true) != MultiplayerLists::Number::Off;
	}
	return chosen(FrontendNativeFallback::Phrase(readout, {}), entry.name.starts_with(MultiplayerLists::DifficultyPrefix) && Marked(entry));
}

// What a panel in front has to tell, apart from its buttons.
std::string FrontText() {
	const auto& front = MenuModel::Front();
	if (!front.widget || !MultiplayerLists::Tells(front.name)) return {};
	const NativeMemory::ReadScope scope;
	const auto snapshot = NativeUi::Snapshot(front.widget, 0);
	const auto inControl = [&](const UiText::Node& node) {
		for (int at = node.parent; at >= 0; at = snapshot.nodes[static_cast<size_t>(at)].parent)
			if (const auto kind = snapshot.nodes[static_cast<size_t>(at)].kind; kind == Kind::Button || kind == Kind::Toggle || kind == Kind::TextInput) return true;
		return false;
	};
	std::string words;
	for (const auto& node : snapshot.nodes) {
		if ((node.kind != Kind::Text && node.kind != Kind::LinkedText && node.kind != Kind::ScrollingText) || inControl(node)) continue;
		const auto text = UiText::Clean(node.text);
		if (text.empty() || words.find(text) != std::string::npos) continue;
		if (!words.empty()) words += Phrase::Gap(words);
		words += text;
	}
	return words;
}

// The character the game would begin with: the row its list has chosen. The loader takes the same one (INFERRED).
std::string Character(const D2RL::PluginContext* context) {
	const NativeMemory::ReadScope scope;
	const uintptr_t panel = NativeWidgets::FindPanel(CharacterRows::CharacterSelectPanelName);
	for (const uintptr_t row : NativeUi::FindControls(panel, Kind::ListItem)) {
		const auto places = NativeListRows::Of(row);
		if (!places || places->chosen < 0 || places->chosen != places->row) continue;
		if (auto words = CharacterRows::CharacterRowText(row); !words.empty()) return words;
	}
	AsyncLog::WarnF(context, "[multiplayer] the character that goes in could not be read: panel %s, %zu rows",
		panel ? (NativeUi::Visible(panel) ? "shown" : "hidden") : "missing", NativeUi::FindControls(panel, Kind::ListItem).size());
	return {};
}
std::string Entering(const D2RL::PluginContext* context, bool host) {
	const std::string who = Character(context);
	return who.empty() ? Strings::Current().characterUnknown : Phrase::Formatted(host ? Strings::Current().hostingAs : Strings::Current().joiningAs, who);
}

void Ask(const MenuPart::Press& press, bool host) {
	const std::string words = Entering(press.context, host);
	AsyncLog::InfoF(press.context, "[multiplayer] asked for a game: %s", words.c_str());
	ScreenReader::Speak(words, true);
	g_wait.Begin(MenuModel::Front().name, press.now);
}

bool Refused(const Entry& entry) {
	if (!IsOff(entry)) return false;
	ScreenReader::Speak(Strings::Current().unavailable, true);
	return true;
}

// The page of the chosen game that a tab opens is read whole: it was asked for.
void ReadPage(const D2RL::PluginContext* context, uint64_t now) {
	const auto* bar = MenuModel::EntryOf(g_page.bar);
	if (!bar) { g_page = {}; return; }
	if (NativeUi::SelectedTab(bar->widget) != g_page.tab) {
		if (now - g_page.since < OutcomeMs) return;
		AsyncLog::WarnF(context, "[multiplayer] the page %d of the game did not open", g_page.tab);
		ScreenReader::Speak(Strings::Current().unavailable, true);
		g_page = {};
		return;
	}
	if (!std::exchange(g_page.open, true)) g_page.filling.Begin(now);
	if (!g_page.filling.Over(now)) return;
	const std::string words = MultiplayerReader::DetailsPage();
	ScreenReader::Speak(words.empty() ? std::string(Strings::Current().slotEmpty) : words, true);
	g_page = {};
}

void SayOutcome(const D2RL::PluginContext* context, uint64_t now) {
	const auto at = MenuCursorService::At();
	const auto* entry = MenuModel::EntryOf(g_pressed.widget);
	// Something else opened, or the player went on: that is the outcome.
	if (!entry || at.widget != g_pressed.widget) { g_pressed = {}; return; }
	const auto& strings = Strings::Current();
	const std::string line = LineOf(*entry, at.anchor);
	std::string words;
	if (entry->name == MultiplayerLists::CopyAddress) {
		if (GetClipboardSequenceNumber() != g_pressed.clipboard) words = strings.copied;
		else if (now >= g_pressed.until) words = strings.nothingCopied;
	} else if (line != g_pressed.line) words = line;
	else if (now >= g_pressed.until) {
		const auto games = std::ranges::count(MenuModel::Entries(), Kind::ListItem, &Entry::kind);
		words = entry->name == MultiplayerLists::Refresh ? std::string(strings.gamesHeading) + strings.listSeparator + std::to_string(games) : line;
	}
	if (words.empty()) return;
	AsyncLog::InfoF(context, "[multiplayer] %s was pressed: \"%s\"", entry->name.c_str(), words.c_str());
	ScreenReader::Speak(words, true);
	g_pressed = {};
}
}

std::string Line(const MenuPart::At& at) {
	const auto* entry = EntryOf(at);
	if (!entry) return {};
	std::string line = LineOf(*entry, at.stop.cell);
	// What the panel tells comes with the button it opens on.
	if (at.stop.id == at.list.opens)
		if (const std::string told = FrontText(); !told.empty()) {
			g_told = {MenuModel::Front().name, told};
			line = told + Phrase::Gap(told) + line;
		}
	return line;
}

// Who goes in, on a button that hosts or joins; on any other control the loader's explanation of it.
std::string Where(const MenuPart::At& at) {
	const auto* entry = EntryOf(at);
	if (!entry || entry->cells || entry->kind == Kind::ListItem) return {};
	const bool host = entry->name == MultiplayerLists::Host;
	return host || MultiplayerLists::Joins(entry->name) ? Entering(nullptr, host) : Read(*entry).detail;
}

bool Step(const MenuPart::At& at, bool up, const MenuPart::Press& press) {
	const auto* entry = EntryOf(at);
	if (!entry || !Raises(entry->name)) return false;
	const auto* button = up ? entry : Beside(*entry, MultiplayerLists::LowerOf(entry->name));
	if (!button) return false;
	if (Presses(*entry, up) == MultiplayerLists::Number::Stays) {
		ScreenReader::Speak(Read(*entry).value, true);
		return true;
	}
	if (Refused(*button)) return true;
	PlaceSpeech::Shared().Step({0, entry->widget});
	g_stepped = {entry->widget, press.now + OutcomeMs};
	MenuActions::ClickWidget(press.context, press.now, button->widget, NativeUi::FocusSelection(button->widget), up ? "one more" : "one less");
	return true;
}

bool Press(const MenuPart::At& at, const MenuPart::Press& press) {
	const auto* entry = EntryOf(at);
	if (!entry || press.button != MenuPart::Button::Left) return false;
	if (Raises(entry->name)) return Step(at, true, press);
	if (Refused(*entry)) return true;
	if (entry->kind == Kind::ListItem) {
		// The row was chosen as the cursor came to it; the button beside it joins.
		const auto* join = Beside(*entry, MultiplayerLists::JoinSelected);
		if (!join || !at.controls[static_cast<size_t>(at.stop.control)].chosen) {
			AsyncLog::WarnF(press.context, "[multiplayer] no joining from the row: %s", join ? "another is chosen" : "there is no button to join");
			ScreenReader::Speak(Strings::Current().unavailable, true);
			return true;
		}
		if (Refused(*join)) return true;
		Ask(press, false);
		MenuActions::ClickWidget(press.context, press.now, join->widget, NativeUi::FocusSelection(join->widget), "join the game of the row");
		return true;
	}
	if (entry->name == MultiplayerLists::MainTabs && entry->cells) {
		// As PageUp and PageDown do it, but the cursor is not to stay on the bar.
		MenuActions::ClickWidget(press.context, press.now, entry->widget, MenuModel::Pack(at.stop.cell), "tab");
		MenuCursorService::SayTab(MenuModel::TabText(*entry, at.stop.cell.x), false);
		return true;
	}
	if (entry->name == MultiplayerLists::DetailsTabs) {
		g_page = {entry->widget, entry->cells ? at.stop.cell.x : NativeUi::SelectedTab(entry->widget), press.now};
		return entry->cells && NativeUi::SelectedTab(entry->widget) == at.stop.cell.x; // open already: only read
	}
	if (entry->name == MultiplayerLists::Host || MultiplayerLists::Joins(entry->name)) Ask(press, entry->name == MultiplayerLists::Host);
	else if (entry->kind == Kind::Button) g_pressed = {entry->widget, LineOf(*entry, at.stop.cell), press.now + OutcomeMs, GetClipboardSequenceNumber()};
	return false;
}

void Tick(const D2RL::PluginContext* context) {
	const uint64_t now = GetTickCount64();
	if (!MultiplayerWindow::Open() || !MenuCursorService::Engaged()) {
		g_pressed = {};
		g_stepped = {};
		g_page = {};
		g_told = {};
		g_wait.End();
		return;
	}
	if (now < g_look || MenuMouse::Busy()) return;
	g_look = now + LookMs;
	if (g_wait.Look(MenuModel::Front().name, now)) {
		AsyncLog::Warn(context, "[multiplayer] the game asked for has not answered");
		ScreenReader::Speak(Strings::Current().noAnswerYet, false);
	}
	if (g_told.front != MenuModel::Front().name) g_told = {};
	else if (!g_told.front.empty())
		if (auto text = FrontText(); !text.empty() && text != g_told.text) {
			ScreenReader::Speak(text, false);
			g_told.text = std::move(text);
		}
	if (g_pressed.widget) SayOutcome(context, now);
	if (g_page.bar) ReadPage(context, now);
	if (g_stepped.widget && now >= g_stepped.look) {
		// The focus reader says a number that changed; one that did not is said here.
		const PlaceSpeech::Place place{0, g_stepped.widget};
		const auto* entry = MenuModel::EntryOf(g_stepped.widget);
		if (auto& book = PlaceSpeech::Shared(); entry && book.Owed(place))
			if (const auto value = Read(*entry).value; !value.empty() && book.Value(PlaceSpeech::By::Cursor, place, value)) ScreenReader::Speak(value, true);
		g_stepped = {};
	}
}
bool Owes() { return g_pressed.widget || g_stepped.widget || g_page.bar || g_wait.Waiting(); }
}
