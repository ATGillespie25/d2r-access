#include "keyboard_menu.h"

#include "async_log.h"
#include "body_state.h"
#include "click_words.h"
#include "delete_countdown.h"
#include "dialog_answer.h"
#include "focus_tracker.h"
#include "game_session.h"
#include "game_text_reader.h"
#include "input_direction.h"
#include "keyboard_service.h"
#include "loader_notifications.h"
#include "menu_actions.h"
#include "menu_controls.h"
#include "menu_cursor_service.h"
#include "menu_keys.h"
#include "menu_model.h"
#include "menu_mouse.h"
#include "menu_nearest.h"
#include "menu_parts.h"
#include "modal_reader.h"
#include "multiplayer_window.h"
#include "native_class_choice.h"
#include "native_skill_hand.h"
#include "native_pointer.h"
#include "native_stash_pages.h"
#include "native_text_box.h"
#include "native_widgets.h"
#include "panel_readers.h"
#include "panel_state.h"
#include "question_reader.h"
#include "screen_reader.h"
#include "settings_menu.h"
#include "skill_list_hand.h"
#include "speech_strings.h"
#include "text_entry.h"
#include "text_field.h"
#include "title_screen.h"
#include "typing_guard.h"
#include "window_announcer.h"

#include <windows.h>
#include <algorithm>
#include <atomic>
#include <cstdint>
#include <string>

// The service itself: whether a menu is up and whose it is, the box of text being typed in,
// and each update's order. The parts it drives are menu_model (what the menu holds),
// menu_cursor_service (where the cursor is), menu_controls (values and classes under way),
// menu_actions (what the keys do) and menu_keys (the keys themselves).
namespace D2RAccess::KeyboardMenu {
namespace {
using GridJump::Direction;
using MenuActions::Click;
using MenuActions::ClickWidget;
using MenuCursorService::At;
using MenuCursorService::Menu;
using MenuCursorService::Refresh;
using MenuKeys::Down;
using MenuModel::EntryOf;
using UiText::Kind;

std::atomic<bool> g_active{false};
bool g_beganByA = false;    // the A that began the typing is still down
std::string g_dialog;       // the dialog that has the menu, "" when none has
uint64_t g_dialogAt = 0;    // since when the cursor waits to land on it, 0 once it may
bool g_enterHolds = false;  // Enter pressed a button and is still down, as A holds one
// Ctrl+S `menu-tab-list`, on: Tab and Shift+Tab walk the items and skills as a list (a tester, 2026-12-06).
std::atomic<bool> g_tabList{true};

bool OnBox(const MenuModel::Entry* entry) { return entry && entry->kind == Kind::TextInput; }

void Do(const D2RL::PluginContext* context, uint64_t now, Act act) {
	if (act != Act::ClickLeft && act != Act::ClickRight) MenuParts::Unask();
	switch (act) {
	case Act::ClickLeft:
		if (!MenuKeys::Anew(act)) break; // the repeat of a held key
		if (MenuCursorService::Engaged() && !KeyboardService::SettingsOpen() && OnBox(EntryOf(At().widget))) {
			g_beganByA = true;
			TextEntry::Begin(context, now, At().widget);
			break;
		}
		Click(context, now, MenuMouse::Button::Left, MenuKeys::PressedWith(act));
		break;
	case Act::ClickRight:
		if (MenuKeys::Anew(act)) Click(context, now, MenuMouse::Button::Right, MenuKeys::PressedWith(act));
		break;
	case Act::TabPrevious:  MenuActions::StepTab(context, now, -1); break;
	case Act::TabNext:      MenuActions::StepTab(context, now, 1); break;
	case Act::PagePrevious: MenuActions::StepPage(-1, NativeStashPages::OnePage); break;
	case Act::PageNext:     MenuActions::StepPage(1, NativeStashPages::OnePage); break;
	case Act::PageBack:     MenuActions::StepPage(-1, NativeStashPages::TenPages); break;
	case Act::PageForward:  MenuActions::StepPage(1, NativeStashPages::TenPages); break;
	// Home and End: the ends of the list that is up. A menu with no lists still steps to the menu beside it.
	case Act::MenuPrevious:
	case Act::MenuNext: {
		const bool last = act == Act::MenuNext;
		if (KeyboardService::SettingsOpen()) SettingsMenu::Jump(last);
		else if (!MenuCursorService::Jump(context, now, last)) MenuActions::StepMenu(context, now, last ? 1 : -1);
		break;
	}
	case Act::PanelPrevious:
	case Act::PanelNext:
		if (!KeyboardService::SettingsOpen()) MenuActions::StepMenu(context, now, act == Act::PanelNext ? 1 : -1);
		break;
	case Act::Usable:         MenuCursorService::Usable(context, now, false); break;
	case Act::UsablePrevious: MenuCursorService::Usable(context, now, true); break;
	case Act::SayAgain:     MenuActions::SayAgain(context); break;
	case Act::DeleteRow:    MenuActions::DeleteRow(context, now); break;
	// In a box Tab goes on to the next control, as in any form; elsewhere from list to list.
	case Act::ListPrevious:
	case Act::ListNext: {
		const bool next = act == Act::ListNext;
		if (TextEntry::Typing()) MenuCursorService::Step(context, now, next ? Direction::Down : Direction::Up, false);
		else MenuCursorService::StepList(context, now, next ? 1 : -1);
		break;
	}
	// The pad's right stick up: the description of what the cursor is on, for
	// a player with autodetail off (the user, 2026-09-28).
	case Act::Detail:
		if (MenuActions::SayStatTooltip(context, now)) break;
		AsyncLog::Info(context, "[cursor] description asked for");
		InputDirection::PostRightStickPush(InputDirection::StickPush::Up);
		break;
	}
}

// The loader's center has Enter and Escape to itself; anywhere else nothing is asked of them here.
void WatchNotices(const D2RL::PluginContext* context, uint64_t now) {
	const auto action = MenuKeys::TakeNoticeAction();
	if (MenuKeys::KeepingNoticeKeys()) {
		if (!action || MenuMouse::Busy()) return;
		if (action == VK_RETURN && MenuCursorService::Engaged() && Menu().starts_with(LoaderNotifications::Panel) && EntryOf(At().widget)) {
			Click(context, now, MenuMouse::Button::Left, MenuKeys::HeldKeys());
			return;
		}
		const auto panel = NativeWidgets::FindPanel(LoaderNotifications::Panel);
		if (const auto close = panel ? MenuModel::FindNamed(panel, LoaderNotifications::Close, false, 0) : 0)
			ClickWidget(context, now, close, 0, "close notifications");
	}
}

// Something a click answers with, and not a text, a tooltip's place or a box to type in.
bool Clickable(const MenuModel::Entry& entry) {
	switch (entry.kind) {
	case Kind::Button: case Kind::Toggle: case Kind::ListItem: case Kind::Tabs: case Kind::TabButton:
	case Kind::ValueControl: case Kind::StatButton: case Kind::QuestButton: return true;
	default: return NativeClassChoice::IsFigure(entry.widget);
	}
}

// Whether Enter is ours: the cursor's to answer with, or the mod's settings list's. `editing`: the game says a text is
// being typed in, which outside a dialog leaves Enter to it.
bool AnswersEnter(bool inBox, bool editing) {
	if (KeyboardService::SettingsOpen()) return DialogAnswer::Ours({.list = true});
	if (!MenuCursorService::Engaged()) return DialogAnswer::Ours({.box = inBox || editing, .sealed = MultiplayerWindow::Open()});
	// A skill answers from the moment the tree opens.
	if (!inBox && !editing && MenuParts::AtOnce(At())) return true;
	const auto* entry = EntryOf(At().widget);
	const bool game = GameSession::Now().ready && !editing;
	const auto holdsItems = [](const MenuModel::Entry& one) { return MenuModel::HasItems(one.panel); };
	return DialogAnswer::Ours({
		.dialog = !g_dialog.empty(),
		.choice = entry && entry->kind == Kind::ListItem && NativeWidgets::ReadName(entry->panel) == DialogAnswer::Choices,
		.box = inBox,
		.onBox = OnBox(entry),
		.sealed = MultiplayerWindow::Open(),
		.moved = MenuCursorService::Moved() && !editing,
		.thing = entry != nullptr,
		.button = entry && Clickable(*entry),
		.frontEnd = !GameSession::Now().ready && !editing,
		// With the cursor nowhere as yet, the window is still the bag's.
		.items = entry ? holdsItems(*entry) : std::ranges::any_of(MenuModel::Entries(), holdsItems),
		.game = game,
		.asked = GameTextReader::BesideShop(),
	});
}

// Enter kept from the game: the button the cursor is on, as A would click it. `stayed`: this update's
// look at the menu left the cursor where the player had it.
void Answer(const D2RL::PluginContext* context, uint64_t now, bool stayed) {
	const auto place = At();
	const std::string menu = Menu();
	const bool busy = MenuMouse::Busy();
	if (!busy) Refresh(context, now);
	const auto* entry = EntryOf(place.widget);
	// A dialog's buttons and a townsperson's choices are pressed as ever, over a bag or not.
	const bool items = entry && g_dialog.empty() && GameSession::Now().ready && MenuModel::HasItems(entry->panel);
	const DialogAnswer::Cursor cursor{
		.stayed = stayed && place.widget && Menu() == menu && At() == place && !KeyboardService::SettingsOpen(),
		.button = entry && DialogAnswer::Presses(Clickable(*entry), items, MenuCursorService::Moved()),
		.box = OnBox(entry),
		// A part that answers at once says itself why something is off.
		.enabled = !entry || MenuParts::AtOnce(place) || !(NativeUi::Enabled(entry->widget) == false || NativeUi::ButtonDisabled(entry->widget) == true),
		.busy = busy,
	};
	const auto answer = DialogAnswer::Decide(cursor);
	constexpr const char* Said[] = {"clicked", "left alone, a click is under way", "nothing, it is not on a button it was on before", "nothing, the button is switched off", "typing in the box"};
	AsyncLog::InfoF(context, "[menu-keys] Enter over %s, kept from the game: %s, %s", g_dialog.empty() ? "a menu" : g_dialog.c_str(),
		entry ? entry->name.c_str() : "nowhere", Said[static_cast<size_t>(answer)]);
	switch (answer) {
	case DialogAnswer::Answer::Press:
		g_enterHolds = true;
		Click(context, now, MenuMouse::Button::Left, MenuKeys::HeldKeys(), VK_RETURN);
		break;
	case DialogAnswer::Answer::Wait: break;
	case DialogAnswer::Answer::NoButton: ScreenReader::Speak(Strings::Current().enterNoButton, true); break;
	case DialogAnswer::Answer::Unavailable: ScreenReader::Speak(Strings::Current().unavailable, true); break;
	case DialogAnswer::Answer::Type: TextEntry::Begin(context, now, place.widget); break;
	}
}
}

bool Off() { return !NativeWidgets::SupportsTree() || !NativePointer::Available(); }
bool Active() { return g_active.load(); }
bool Engaged() { return g_active.load() && MenuCursorService::Engaged(); }
bool ArrowRepeat() { return MenuKeys::ArrowRepeat(); }
void SetArrowRepeat(bool on) { MenuKeys::SetArrowRepeat(on); }
bool ArrowGuard() { return MenuKeys::ArrowGuard(); }
void SetArrowGuard(bool on) { MenuKeys::SetArrowGuard(on); }
bool ArrowReturn() { return MenuNearest::ArrowReturn(); }
void SetArrowReturn(bool on) { MenuNearest::SetArrowReturn(on); }
bool TabList() { return g_tabList.load(); }
void SetTabList(bool on) { g_tabList = on; }
bool Typing() { return MenuKeys::Typing(); }
void Deliver(Act act, D2RL::Input::Modifier with) { MenuKeys::Deliver(act, with); }

bool Press(const D2RL::PluginContext* context, std::string_view button) { return g_active.load() && MenuActions::Press(context, button); }
bool Screen(const D2RL::PluginContext* context, GameScreen screen) { return MenuActions::Screen(context, screen); }
bool Sort(const D2RL::PluginContext* context) { return g_active.load() && MenuActions::Sort(context); }
void LetGo(Act act) { MenuKeys::CameUp(act); }
bool FillBelt(const D2RL::PluginContext* context) { return g_active.load() && MenuActions::FillBelt(context); }

void Reset() {
	MenuCursorService::Reset();
	MenuMouse::Reset();
	MenuModel::Clear();
	g_active = false;
	g_dialog.clear();
	g_dialogAt = 0;
	g_enterHolds = false;
	g_beganByA = false;
	TextEntry::Reset();
	MenuKeys::Reset();
}

void Tick(const D2RL::PluginContext* context) {
	const uint64_t now = GetTickCount64();
	MenuMouse::Tick(now);
	MenuCursorService::BeginTick(now);
	// A window that a click of ours opened is named before the cursor and the readers come to what stands in it.
	WindowAnnouncer::Tick(context);
	SkillListHand::Tick(context, now);
	if (!KeyboardService::Playing() && LoaderNotifications::Sync(context)) {
		FocusTracker::PanelsChanged();
		MenuCursorService::RefreshAt(0);
	}
	const bool padUsed = InputDirection::TakePadUse();
	// A cinematic hides the menu under it: the Videos list must not step while one plays, and the
	// keys come back when it ends (the user, 2026-11-01).
	const bool movie = PanelState::MoviePlaying();
	const bool menu = MenuKeys::Foreground() && !Off()
		&& !KeyboardService::Playing() && !movie;
	g_active = menu;
	const auto& open = PanelState::OpenPanels();
	MenuKeys::KeepNoticeKeys(menu && !KeyboardService::SettingsOpen() && std::ranges::find(open, LoaderNotifications::Panel) != open.end());
	if (!menu) {
		// In a game the other keys are answered with those of play (KeyboardService::WatchKeys).
		if (Off() && MenuKeys::WentDown(GameSession::Now().ready) && MenuKeys::Foreground() && !KeyboardService::Playing() && !KeyboardService::SettingsOpen() && !movie
			&& PanelState::Active() != TitleScreen::Panel) ScreenReader::Speak(Strings::Current().unavailable, true);
		MenuKeys::KeepNothing();
		g_beganByA = false;
		TextEntry::Reset();
		if (MenuCursorService::Engaged() || At().widget) MenuCursorService::Release(context, movie ? "a cinematic plays" : "no menu, or the game is not in front");
		MenuModel::HideBelt(context);
		// Play from a menu (Play on the character list) starts with the pointer where the cursor
		// left it, over the world, and the game names whatever passes under it (2026-11-03: Cain, every second).
		if (MenuCursorService::ParkOwed() && MenuKeys::Foreground() && KeyboardService::Playing()) (void)MenuCursorService::Park(context);
		MenuKeys::Idle();
		g_dialog.clear();
		g_dialogAt = 0;
		g_enterHolds = false;
		return;
	}
	// A pad used while the keyboard has the menu takes the menu back: the game
	// is in its controller mode again, and its focus is the one to read.
	if (MenuCursorService::Engaged() && padUsed) MenuCursorService::Release(context, ("a pad was used (" + InputDirection::LastPadUse() + ")").c_str());
	// A box of text the game says is being edited has every key; out of controller mode it says nothing (READ), and
	// there one the player types in has all but those that leave it (text_entry.h).
	const bool editing = NativePointer::TextEditing().value_or(false);
	const auto* on = MenuCursorService::Engaged() ? EntryOf(At().widget) : nullptr;
	g_enterHolds = g_enterHolds && Down(VK_RETURN);
	DeleteCountdown::SetKeyHold(on && on->name == DeleteCountdown::Confirm && (Down('A') || g_enterHolds));
	const bool cursor = MenuCursorService::Engaged();
	TextEntry::Tick(context, now, cursor ? (OnBox(on) ? At().widget : 0) : TextField::EditedWidget(), cursor);
	// Accepted with Enter, the box is left for what comes after it, which is said.
	if (TextEntry::Leave(context)) MenuCursorService::Step(context, now, Direction::Down, false);
	// The loader's multiplayer window stands over the character list, which hears every key the window leaves (2026-12-29:
	// the arrows chose another character behind it).
	const bool inBox = TextEntry::Typing(), sealed = MultiplayerWindow::Open();
	const bool chat = TypingGuard::Active(); // a line of chat over the bag has every key
	MenuKeys::SetTyping(inBox, TextEntry::Box());
	MenuKeys::Hook(context);
	g_beganByA = g_beganByA && Down('A');
	MenuKeys::KeepRepeats(g_beganByA);
	MenuKeys::KeepBoxMoves(cursor && inBox);
	// Where the box cannot be given the focus, what it has of its own is left to it.
	MenuKeys::KeepLetters(!editing && !inBox && !chat && (NativeTextBox::Available() || !OnBox(on)) && (sealed || (cursor && std::ranges::any_of(MenuModel::Entries(), [](const auto& entry) { return OnBox(&entry); }))));
	const bool typing = editing || inBox || chat;
	MenuKeys::KeepOrderKeys(!typing && !KeyboardService::SettingsOpen() && (sealed || (cursor && MenuParts::Holds())));
	MenuKeys::WalkWithTab(cursor && !typing && g_tabList && !KeyboardService::SettingsOpen() && !GameSession::Now().ready);
	MenuKeys::KeepEnds(KeyboardService::SettingsOpen());
	MenuKeys::KeepListEscape(KeyboardService::SkillListOpen() && !KeyboardService::SettingsOpen() && !typing && NativeSkillHand::CanShut());
	if (MenuKeys::TakeShutList())
		AsyncLog::InfoF(context, "[menu-keys] Escape: the list of skills %s", NativeSkillHand::Shut() ? "is shut" : "was not open");
	// The game scrolls some lists by the arrow keys as well, under the cursor's own step (the key list, 2026-11-04).
	// The settings list has all four, whatever is under it.
	const bool settings = KeyboardService::SettingsOpen();
	MenuKeys::KeepArrows(settings || (MenuCursorService::Engaged() && !typing && (MenuModel::HasLists() || Menu().find("CharacterSelectPanel") != std::string::npos)), settings);
	// The menu is the keyboard's from the moment it opens, unless a pad was used last:
	// then it is the pad's until a key is pressed.
	if (!MenuCursorService::Engaged() && !InputDirection::PadPlayed()) {
		MenuCursorService::Engage();
		AsyncLog::Info(context, "[cursor] taken: a menu is up and no pad is in use");
		MenuCursorService::RefreshAt(0);
	}
	ClickWords::SetKeyboard(MenuCursorService::Engaged());
	ModalReader::SetKeyMenu(MenuCursorService::Engaged());
	if (auto dialog = MenuModel::Dialog(); dialog != g_dialog) {
		g_dialog = std::move(dialog);
		g_dialogAt = g_dialog.empty() ? 0 : now;
	}
	if (g_dialogAt) {
		if (DialogAnswer::Lands(now - g_dialogAt, PanelReaders::Question(g_dialog), QuestionReader::Said(g_dialog))) {
			g_dialogAt = 0;
			MenuCursorService::RefreshAt(0);
		} else MenuCursorService::HoldOff();
	}
	// What ends a question about a press, before this update's presses are dealt with.
	if (MenuKeys::TakeOtherKey()) MenuParts::Unask();
	// The controller's A presses the same question (skill_pad_ask.h).
	if (!Down('A') && !Down(VK_RETURN) && !InputDirection::FaceButtonHeld(InputDirection::FaceButton::A)) MenuParts::KeysUp();
	const std::string menuBefore = Menu();
	const auto placeBefore = At();
	MenuKeys::KeepAnswer(AnswersEnter(inBox || chat, editing));
	MenuKeys::KeepListKeys((KeyboardService::SettingsOpen() || (sealed && !typing)) && !GameSession::Now().ready);
	MenuCursorService::RefreshIfDue(context, now);
	const bool stayed = Menu() == menuBefore && At() == placeBefore;

	const bool control = Down(VK_CONTROL), shift = Down(VK_SHIFT), alt = Down(VK_MENU);
	MenuKeys::Arrows(context, now, MenuCursorService::Turning, [&](Direction direction, InputDirection::StickPush push, bool held) {
		if (KeyboardService::SettingsOpen() && !alt && !control && !shift) return SettingsMenu::Arrow(direction, held);
		if (editing || chat || alt) return;
		// Up and down leave a box of text; left and right move in what is typed.
		if (inBox && (direction == Direction::Left || direction == Direction::Right)) return;
		if (control) InputDirection::PostLineStep(push);
		else if (shift) InputDirection::PostLineStep(push, true);
		else MenuCursorService::Step(context, now, direction, held);
	});

	if (InputDirection::TakeUnansweredLineStep()) ScreenReader::Speak(Strings::Current().detailNone, true);

	const bool dead = GameSession::Now().ready && BodyState::Now().body == BodyState::Body::Down;
	MenuKeys::Watch(context, now, typing, dead, Menu());
	WatchNotices(context, now);
	if (MenuKeys::TakeAnswer()) {
		// Enter does what Space does there.
		if (KeyboardService::SettingsOpen()) {
			AsyncLog::Info(context, "[menu-keys] Enter over the settings list, kept from the game: opens or changes what it is on");
			KeyboardService::Post(Play::Command::SettingsChange);
		} else Answer(context, now, stayed);
	}
	if (MenuKeys::TakeLeftEnter())
		AsyncLog::InfoF(context, "[menu-keys] Enter left to the game: the cursor is on %s, %s", EntryOf(At().widget) ? EntryOf(At().widget)->name.c_str() : "nothing",
			MenuCursorService::Moved() ? "which it does not answer with" : "where the menu was entered");
	const uint32_t pending = MenuKeys::TakePending();
	for (size_t act = 0; act < MenuKeys::Acts; ++act)
		if (pending & (1u << act)) Do(context, now, static_cast<Act>(act));
	MenuControls::Adjusted(context, now, At());
	MenuControls::Chosen(context, now, At());
	MenuCursorService::Scrolled(context, now);
	MenuCursorService::EdgeTurned(context, now);
}
bool Landing() { return g_dialogAt && GetTickCount64() < g_dialogAt + DialogAnswer::LandAnywayMs; }
}
