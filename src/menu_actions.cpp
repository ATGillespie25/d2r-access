#include "menu_actions.h"

#include "act_tabs.h"
#include "async_log.h"
#include "belt_fill.h"
#include "character_stats.h"
#include "click_guard.h"
#include "click_words.h"
#include "control_phrase.h"
#include "covered_message.h"
#include "delete_countdown.h"
#include "dialog_answer.h"
#include "game_text_reader.h"
#include "hire_stats.h"
#include "inventory_arrival_service.h"
#include "inventory_cursor.h"
#include "item_hand_reader.h"
#include "localization.h"
#include "menu_controls.h"
#include "menu_cursor_service.h"
#include "menu_keys.h"
#include "menu_model.h"
#include "menu_parts.h"
#include "native_class_choice.h"
#include "native_ground_items.h"
#include "native_list_rows.h"
#include "native_skill_icons.h"
#include "native_pointer.h"
#include "progress_service.h"
#include "native_sort.h"
#include "native_tooltips.h"
#include "place_here.h"
#include "native_value_controls.h"
#include "native_widgets.h"
#include "panel_state.h"
#include "screen_keys.h"
#include "screen_reader.h"
#include "skill_list_hand.h"
#include "sort_report.h"
#include "speech_strings.h"
#include "stash_pages.h"
#include "tooltip_text.h"

#include <windows.h>
#include <algorithm>
#include <iterator>
#include <optional>
#include <string>
#include <vector>

namespace D2RAccess::MenuActions {
namespace {
using UiText::Kind;
using MenuCursorService::At;
using MenuCursorService::Engaged;
using MenuCursorService::ForgetPath;
using MenuCursorService::Menu;
using MenuCursorService::Refresh;
using MenuCursorService::LookOut;
using MenuCursorService::SayTab;
using MenuKeys::Down;
using MenuModel::Entries;
using MenuModel::Entry;
using MenuModel::EntryOf;
using MenuModel::FindNamed;
using MenuModel::Hud;
using MenuModel::Name;
using MenuModel::Pack;
using MenuModel::PointerRect;
using MenuModel::TabText;
using MenuModel::Targets;

constexpr std::string_view DeleteButton = "DeleteCharacter";
// Character creation's help button beside the game version (CharacterCreatePanelHD.json). The game gives it no click:
// its words are about the version chosen, so the press is answered with that.
constexpr std::string_view VersionHelp = "GameVersionInfoButton", VersionList = "GameVersionDropdown", CreationPanel = "CharacterCreatePanel";
// The HUD's two skill buttons. Between them the HUD has nothing of its own.
constexpr std::string_view LeftSkill = "LeftSkillButton", RightSkill = "RightSkillButton";

// The menus Home and End go through, each with its button of the mini menu
// and the start of the name of the panel it opens.
struct MiniMenu { std::string_view button, panel; };
constexpr MiniMenu Menus[] = {
	{"MiniMenuCharacter", "CharacterStatsPanel"}, {"MiniMenuInventory", "PlayerInventory"},
	{"MiniMenuSkillTree", "SkillsTreePanel"}, {"MiniMenuQuestLog", "QuestLogPanel"}, {"MiniMenuPauseMenu", "PauseLayout"},
};
constexpr std::string_view ReturnToGame = "ReturnToGame";
constexpr std::string_view PauseMenu = "PauseLayout"; // the start of its name

std::string_view ButtonOf(KeyboardMenu::GameScreen screen) {
	using KeyboardMenu::GameScreen;
	switch (screen) {
	case GameScreen::QuestLog:    return "MiniMenuQuestLog";
	case GameScreen::Character:   return "MiniMenuCharacter";
	case GameScreen::RightSkills: return RightSkill;
	case GameScreen::LeftSkills:  return LeftSkill;
	}
	return {};
}
// The game menu and a dialog take every click, whatever is drawn under them.
bool Covered() {
	return std::ranges::any_of(PanelState::OpenPanels(), [](const std::string& name) {
		return name.starts_with(PauseMenu) || name.ends_with(DialogAnswer::ModalSuffix); });
}

constexpr std::string_view HirelingPanel = "HirelingInventoryPanel";

uint64_t g_lastClick = 0;
}

void Click(const D2RL::PluginContext* context, uint64_t now, MenuMouse::Button button, ClickModifiers::Keys with, int key) {
	g_lastClick = now;
	const auto [shift, control, alt] = with;
	// What is asked before it is done is asked of the game as it is now, not as last looked at.
	if (Engaged() && (MenuParts::Asking() || MenuParts::AtOnce(At()))) Refresh(context, now);
	const auto* entry = Engaged() ? EntryOf(At().widget) : nullptr;
	if (entry && !MenuCursorService::Landed()) {
		// Never a click on whatever the pointer happens to be over.
		AsyncLog::WarnF(context, "[cursor] no click: the pointer is not on %s", entry->name.c_str());
		ScreenReader::Speak(Strings::Current().unavailable, true);
		return;
	}
	if (entry && ClickGuard::HeldBack(context, now, *entry)) return;
	entry = Engaged() ? EntryOf(At().widget) : nullptr; // the guard may have read the menu again
	const MenuPart::Press press{context, now, button == MenuMouse::Button::Left ? MenuPart::Button::Left : MenuPart::Button::Right, with};
	if (entry) {
		const auto acted = MenuParts::Act(At(), press);
		if (acted.kind == MenuLayer::Acted::Kind::Say) {
			AsyncLog::InfoF(context, "[cursor] no click on %s yet: \"%s\"", entry->name.c_str(), acted.say.c_str());
			ScreenReader::Speak(acted.say, true);
			// The readers do not name the place again over the answer.
			PlaceSpeech::Shared().SpokenFor(PlaceSpeech::PlaceOf({0, entry->widget}));
			return;
		}
		if (acted.kind == MenuLayer::Acted::Kind::NoRoom) {
			AsyncLog::Info(context, "[cursor] no click: the item in hand would lie over several others");
			ScreenReader::Speak(Strings::Current().noRoom, true);
			return;
		}
		if (acted.kind == MenuLayer::Acted::Kind::Done) {
			AsyncLog::InfoF(context, "[cursor] %s has the key to itself", entry->name.c_str());
			LookOut(now);
			return;
		}
	}
	// A line of the character's stats is read, and nothing more: a click on it was answered by nothing.
	if (entry && !alt && entry->kind != Kind::StatButton
		&& CharacterStats::HandlesFocus({entry->panel, entry->widget}, NativeUi::Classify(entry->widget))) {
		AsyncLog::InfoF(context, "[cursor] no click on %s: it is a line to read", entry->name.c_str());
		ScreenReader::Speak(Strings::Current().enterNoButton, true);
		return;
	}
	// A click on a slider sets its value to where the click was, the middle of
	// it here. The value is said instead; the arrows change it. A click on an
	// option that steps goes to its next state, as Enter does for the game.
	if (entry && !alt && NativeValueControls::Of(entry->widget) == NativeValueControls::Kind::Slider) {
		AsyncLog::InfoF(context, "[cursor] no click on the slider %s: its value is said", entry->name.c_str());
		ScreenReader::Speak(NativeValueControls::Shown(entry->widget), true);
		return;
	}
	// An Alt click goes to the game's own mouse path with Alt held (stat reset).
	if (entry && !alt && button == MenuMouse::Button::Left && MenuControls::Adjust(context, now, *entry, true)) return;
	// A skill icon or a gold line of the hire list has nothing a click does, and
	// two of them would be two clicks on the row it is in, which hires. It is said
	// again; the row is what hires.
	if (entry) {
		if (const auto said = HireStats::Said(entry->widget, entry->panel); !said.empty()) {
			AsyncLog::InfoF(context, "[cursor] no click on %s of the hire list: it is said", entry->name.c_str());
			ScreenReader::Speak(said, true);
			return;
		}
	}
	if (entry && entry->name == VersionHelp && NativeWidgets::ReadName(entry->panel) == CreationPanel) {
		if (const auto version = NativeUi::DropdownText(FindNamed(entry->panel, VersionList, false, 0)); !version.empty()) {
			const auto said = ControlPhrase::Say({.name = UiText::Clean(Localization::Text("GameVersionLabel")), .value = version});
			AsyncLog::InfoF(context, "[cursor] no click on %s, which has none: \"%s\"", entry->name.c_str(), said.c_str());
			ScreenReader::Speak(said, true);
			return;
		}
	}
	// A click on the class that is chosen would put it back, and one on a figure
	// that is stepping forward or back is lost. Another class is chosen by a
	// click on it, which puts this one back.
	if (entry && NativeClassChoice::IsFigure(entry->widget)) {
		const auto state = NativeClassChoice::Of(entry->widget);
		if (state != NativeClassChoice::State::NotChosen && state != NativeClassChoice::State::Unknown) {
			AsyncLog::InfoF(context, "[cursor] no click on %s: its state is %d", entry->name.c_str(), static_cast<int>(state));
			ScreenReader::Speak(Name(*entry, At()), true);
			return;
		}
		MenuControls::Choose(entry->widget, now);
	}
	const auto rect = entry ? PointerRect(*entry, At(), InventoryCursor::HoldingItem(context).value_or(false)) : std::nullopt;
	// A row that one click only chooses is acted on by two, as the mouse does it
	// (the user, 2026-09-27, of five clicks on a character that began no game:
	// the click "should have clicked").
	const bool twice = entry && rect && button == MenuMouse::Button::Left && !shift && !control && !alt && NativeListRows::TwoClicks(entry->widget);
	AsyncLog::InfoF(context, "[cursor] %s click%s%s%s%s on %s", button == MenuMouse::Button::Left ? "left" : "right",
		shift ? " with Shift" : "", control ? " with Ctrl" : "", alt ? " with Alt" : "", twice ? ", twice" : "", entry ? entry->name.c_str() : "where the pointer is");
	if (entry && entry->name == DeleteButton) MenuCursorService::NoteDeletion();
	// Ctrl + left click sells, moves or drops the item there, Shift + left click puts it on or takes it off, a right
	// click drinks or uses it; what came of it is said.
	if (entry && ((control || shift) || button == MenuMouse::Button::Right)) {
		const auto item = NativeGroundItems::ItemUnitLabel(MenuModel::ItemAt(*entry, At())).id;
		if (button == MenuMouse::Button::Right) InventoryArrivalService::Used(context, item, shift);
		else InventoryArrivalService::Asked(context, item, !control);
	}
	// With an item in hand the right button uses nothing, whatever is under it.
	if (entry && (button == MenuMouse::Button::Left ? entry->kind == Kind::InventorySlot || entry->belt
		: MenuCursorService::Holding() && (entry->kind == Kind::InventoryGrid || entry->kind == Kind::InventorySlot || entry->belt)))
		ItemHandReader::Pressed(context, {.slot = entry->kind == Kind::InventorySlot && button == MenuMouse::Button::Left, .own = NativeWidgets::ReadName(entry->panel) != HirelingPanel,
			.occupied = MenuModel::ItemAt(*entry, At()) != 0});
	if (entry) ClickGuard::Sent(*entry);
	// The one button that has to be held is held for as long as the key. Any other is let go at once, for they act as it
	// comes up: a window opened as the key did.
	const bool holds = entry && entry->name == DeleteCountdown::Confirm && NativeWidgets::ReadName(entry->panel) == DeleteCountdown::Panel;
	const int heldBy = !holds ? 0 : key ? key : button == MenuMouse::Button::Left ? 'A' : 'D';
	if (twice) MenuMouse::ClickTwiceAt(*rect, button);
	else if (rect) MenuMouse::ClickAt(*rect, button, {}, heldBy, with);
	else MenuMouse::Click(button, heldBy, with);
	if (entry && button == MenuMouse::Button::Left && !shift && !control && !alt && NativeSkillIcons::InList(entry->widget)) SkillListHand::Clicked(context, entry->widget, now);
	if (entry && button == MenuMouse::Button::Left && NativeSkillIcons::InTree(entry->widget)) ProgressService::Clicked(entry->widget, now);
	// The game answers nothing to this one.
	if (entry && ClickWords::OnEmpty(
		entry->kind == Kind::InventoryGrid || entry->kind == Kind::InventorySlot || entry->belt,
		MenuModel::ItemAt(*entry, At()) != 0, MenuCursorService::Holding())) ScreenReader::Speak(Strings::Current().slotEmpty, true);
	LookOut(now);
}

uint64_t LastClick() { return g_lastClick; }

void ClickWidget(const D2RL::PluginContext* context, uint64_t now, uintptr_t widget, uint64_t selection, const char* what) {
	const auto rect = NativePointer::RectAt(widget, selection);
	if (!rect) {
		AsyncLog::WarnF(context, "[cursor] %s: no rectangle for %s", what, NativeWidgets::ReadName(widget).c_str());
		ScreenReader::Speak(Strings::Current().unavailable, true);
		return;
	}
	const auto* entry = EntryOf(At().widget);
	const auto back = entry ? PointerRect(*entry, At(), MenuCursorService::Holding()) : std::nullopt;
	AsyncLog::InfoF(context, "[cursor] %s: click on %s", what, NativeWidgets::ReadName(widget).c_str());
	MenuMouse::ClickAt(*rect, MenuMouse::Button::Left, back.value_or(NativeUi::Rect{}));
	NativeTooltips::Away();
	LookOut(now);
}

void StepTab(const D2RL::PluginContext* context, uint64_t now, int delta) {
	ForgetPath();
	if (MenuCursorService::TurnTab(context, now, delta)) return;
	Refresh(context, now);
	// A bar of tabs first: the stash, the shop, the quest log, the waypoints, the options.
	for (const auto& entry : Entries()) {
		if (entry.kind != Kind::Tabs) continue;
		// The acts first: with one act reached the bar is a single place, and what can't be opened is named.
		const auto acts = ActTabs::On(NativeWidgets::ReadName(entry.panel)) ? NativeUi::TabStates(entry.widget) : std::vector<bool>{};
		if (!entry.cells && acts.empty()) continue;
		const int open = NativeUi::SelectedTab(entry.widget);
		// A bar whose enabled flags cannot be read steps by its captions, as before.
		int next = NativeUi::AdjacentTab(entry.widget, delta);
		if (next < 0) next = std::clamp((open < 0 ? 0 : open) + delta, 0, NativeUi::TabCount(entry.widget) - 1);
		if (!acts.empty()) {
			const auto step = ActTabs::To(acts, open, delta);
			if (step.outcome != ActTabs::Outcome::Turn) {
				ScreenReader::Speak(ActTabs::Answer(step, TabText(entry, step.tab)), true);
				return;
			}
			next = step.tab;
		}
		if (next == open) { ScreenReader::Speak(TabText(entry, next), true); return; }
		// A cursor on the bar goes along with the tab. One on a control of the panel the bar is in,
		// that stands whichever tab is open (the options' Apply), goes to the new page; in a grid
		// or in another panel, the stash's or the inventory beside it, it stays where it was.
		const auto* on = EntryOf(At().widget);
		const bool bar = At().widget == entry.widget;
		const bool page = on && !bar && !on->cells && on->panel == entry.panel;
		if (bar && entry.cells) MenuCursorService::Follow({entry.widget, {next, 0}, {next, 0}});
		ClickWidget(context, now, entry.widget, Pack({next, 0}), "tab");
		SayTab(TabText(entry, next), bar);
		// In a set order the layer knows that the list is another, and goes to it.
		if (page && !MenuParts::Holds()) MenuCursorService::Leave();
		return;
	}
	// Tabs that are controls of their own: the skill tree's. The open one is
	// the one the skills shown are drawn inside.
	std::vector<const Entry*> tabs;
	for (const auto& entry : Entries()) if (entry.kind == Kind::TabButton) tabs.push_back(&entry);
	if (tabs.size() < 2) { ScreenReader::Speak(Strings::Current().unavailable, true); return; }
	std::sort(tabs.begin(), tabs.end(), [](const Entry* a, const Entry* b) {
		const auto* first = MenuCursor::Find(Targets(), a->widget);
		const auto* second = MenuCursor::Find(Targets(), b->widget);
		return first->rect.y != second->rect.y ? first->rect.y < second->rect.y : first->rect.x < second->rect.x;
	});
	int open = -1;
	for (size_t i = 0; i < tabs.size() && open < 0; ++i)
		for (const auto& entry : Entries()) if (entry.tab == tabs[i]->widget) { open = static_cast<int>(i); break; }
	const int next = std::clamp((open < 0 ? 0 : open) + delta, 0, static_cast<int>(tabs.size()) - 1);
	const auto* tab = tabs[static_cast<size_t>(next)];
	AsyncLog::InfoF(context, "[cursor] tabs: %zu, open %d, to %d", tabs.size(), open, next);
	if (next == open) { ScreenReader::Speak(Name(*tab, {}), true); return; }
	const std::string name = Name(*tab, {});
	ClickWidget(context, now, tab->widget, NativeUi::FocusSelection(tab->widget), "tab");
	// The skill tree's reader says the branch with the points left to spend. Said here too, it cut
	// this one's first syllable each time ("Po-Poison and Bone": bfbeast, 2026-11-17).
	SayTab(name, At().widget == tab->widget, true);
}

void StepPage(int delta, int pages) {
	const int moved = StashPages::Change(delta, pages);
	if (moved < 0) ScreenReader::Speak(Strings::Current().unavailable, true);
	else if (moved == 0) ScreenReader::Speak(StashPages::Label(), true);
}

void StepMenu(const D2RL::PluginContext* context, uint64_t now, int delta) {
	// A click on another menu's button would shut the dialog.
	if (const std::string dialog = MenuModel::Dialog(); !dialog.empty()) {
		AsyncLog::InfoF(context, "[cursor] menus: none from %s", dialog.c_str());
		ScreenReader::Speak(Strings::Current().unavailable, true);
		return;
	}
	// Beside a shop the character screen, the skill tree and the quest log don't open, and the game menu shuts it: there
	// is no other menu to go to, and where the cursor is gets said again, as at an end of a list.
	const auto& panels = PanelState::OpenPanels();
	if (std::ranges::find(panels, CoveredMessage::Shop) != panels.end()) {
		AsyncLog::Info(context, "[cursor] menus: none opens beside a shop");
		MenuCursorService::SayAgain(context);
		return;
	}
	ForgetPath();
	// The menu that is open: the one opened last.
	int open = -1;
	for (auto name = panels.rbegin(); name != panels.rend() && open < 0; ++name)
		for (size_t i = 0; i < std::size(Menus); ++i)
			if (name->starts_with(Menus[i].panel)) { open = static_cast<int>(i); break; }
	const int count = static_cast<int>(std::size(Menus));
	const int next = open < 0 ? (delta > 0 ? 0 : count - 1) : ((open + delta) % count + count) % count;
	const uintptr_t hud = NativeWidgets::FindPanel(Hud);
	const uintptr_t button = FindNamed(hud, Menus[next].button, false, 0);
	const auto to = button ? NativePointer::RectAt(button, NativeUi::FocusSelection(button)) : std::nullopt;
	AsyncLog::InfoF(context, "[cursor] menus: open %d, to %d (%.*s), button %s", open, next,
		static_cast<int>(Menus[next].button.size()), Menus[next].button.data(), !button ? "not shown" : to ? "found" : "has no rectangle");
	if (!to) { ScreenReader::Speak(Strings::Current().unavailable, true); return; }
	// The open menu is shut the way it was opened, by its own button; the game
	// menu covers the mini menu, and is left by its own way back.
	if (open >= 0) {
		const bool paused = Menus[open].button == Menus[std::size(Menus) - 1].button;
		uintptr_t shut = paused ? 0 : FindNamed(hud, Menus[open].button, false, 0);
		if (paused) for (const auto& entry : Entries()) if (entry.name == ReturnToGame) shut = entry.widget;
		if (const auto from = shut ? NativePointer::RectAt(shut, NativeUi::FocusSelection(shut)) : std::nullopt)
			MenuMouse::ClickAt(*from, MenuMouse::Button::Left);
	}
	MenuMouse::ClickAt(*to, MenuMouse::Button::Left);
	NativeTooltips::Away();
	LookOut(now, Menus[next].panel);
}

void SayAgain(const D2RL::PluginContext* context) {
	if (std::ranges::none_of(MenuModel::SpeechPanels, [](std::string_view name) { return Menu().find(name) != std::string::npos; })) {
		MenuCursorService::SayAgain(context);
		return;
	}
	AsyncLog::Info(context, "[cursor] say again: the dialogue that is open");
	GameTextReader::RequestRepeat();
}

void DeleteRow(const D2RL::PluginContext* context, uint64_t now) {
	const auto* entry = Engaged() ? EntryOf(At().widget) : nullptr;
	if (!entry || !NativeListRows::TwoClicks(entry->widget)) return;
	for (const auto& button : Entries()) {
		if (button.name != DeleteButton) continue;
		MenuCursorService::NoteDeletion();
		ClickWidget(context, now, button.widget, NativeUi::FocusSelection(button.widget), "delete");
		return;
	}
	ScreenReader::Speak(Strings::Current().unavailable, true);
}

bool SayStatTooltip(const D2RL::PluginContext* context, uint64_t now) {
	if (Menu().find("CharacterStatsPanel") == std::string::npos) return false;
	const auto tooltip = NativeTooltips::Latest(now);
	std::string text;
	if (At().widget && tooltip.widget == At().widget) text = TooltipText::Prose(tooltip.body);
	AsyncLog::InfoF(context, "[cursor] stat tooltip of %s: \"%s\"%s", EntryOf(At().widget) ? EntryOf(At().widget)->name.c_str() : "nothing",
		text.c_str(), tooltip.widget && tooltip.widget != At().widget ? " (the tooltip drawn is another's)" : "");
	ScreenReader::Speak(text.empty() ? std::string(NativeTooltips::Available() ? Strings::Current().detailNone : Strings::Current().unavailable) : text, true);
	return true;
}

bool Press(const D2RL::PluginContext* context, std::string_view button) {
	const uint64_t now = GetTickCount64();
	Refresh(context, now);
	for (const auto& entry : Entries()) {
		if (entry.name != button) continue;
		ClickWidget(context, now, entry.widget, NativeUi::FocusSelection(entry.widget), "key");
		return true;
	}
	AsyncLog::InfoF(context, "[cursor] key: %.*s is not in this menu", static_cast<int>(button.size()), button.data());
	return false;
}

bool Screen(const D2RL::PluginContext* context, KeyboardMenu::GameScreen screen) {
	if (ScreenKeys::KeepsOthersOut()) {
		AsyncLog::Info(context, "[cursor] screen: none opens beside a conversation, the stash or a shop");
		return false;
	}
	const uint64_t now = GetTickCount64();
	const std::string_view name = ButtonOf(screen);
	const uintptr_t hud = MenuKeys::Foreground() && !Covered() ? NativeWidgets::FindPanel(Hud) : 0;
	const uintptr_t button = hud && NativeUi::Visible(hud) ? FindNamed(hud, name, false, 0) : 0;
	const auto rect = button ? NativePointer::RectAt(button, NativeUi::FocusSelection(button)) : std::nullopt;
	const bool there = rect && MenuModel::OnScreen(*rect);
	AsyncLog::InfoF(context, "[cursor] screen: the HUD's %.*s %s", static_cast<int>(name.size()), name.data(), !button ? "is not shown" : !rect ? "has no rectangle"
		: there ? "is clicked" : "is off the screen");
	if (!there) return false;
	MenuMouse::ClickAt(*rect, MenuMouse::Button::Left);
	ScreenKeys::Clicked();
	NativeTooltips::Away();
	LookOut(now);
	return true;
}

bool Sort(const D2RL::PluginContext* context) {
	const uint64_t now = GetTickCount64();
	Refresh(context, now);
	const Entry* grid = nullptr;
	if (const auto* on = EntryOf(At().widget); on && on->kind == Kind::InventoryGrid) grid = on;
	for (const auto& entry : Entries()) {
		if (grid) break;
		if (entry.kind == Kind::InventoryGrid && NativeWidgets::ReadName(entry.panel).starts_with("PlayerInventory")) grid = &entry;
	}
	if (!grid) return false;
	const uintptr_t widget = grid->widget;
	const auto result = NativeSort::Sort(context, widget);
	if (result == NativeSort::Result::Refused) { ScreenReader::Speak(Strings::Current().sortRefused, true); return true; }
	if (result != NativeSort::Result::Sorted) return false;
	SortReport::Asked(widget, now);
	// The items are where the game put them now, and the cursor is on another.
	NativeTooltips::Landed();
	LookOut(now);
	return true;
}

bool FillBelt(const D2RL::PluginContext* context) {
	const uint64_t now = GetTickCount64();
	Refresh(context, now);
	for (const auto& entry : Entries()) {
		if (!entry.belt) continue;
		if (!BeltFill::Press(context, entry.widget)) return false;
		// The potions are where the game put them now.
		NativeTooltips::Landed();
		LookOut(now);
		return true;
	}
	AsyncLog::Info(context, "[cursor] fill: the belt is not in this menu");
	return false;
}
}
