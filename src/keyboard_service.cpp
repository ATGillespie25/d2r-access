#include "keyboard_service.h"

#include "act_service.h"
#include "act_watch.h"
#include "async_log.h"
#include "body_state.h"
#include "combat_service.h"
#include "describe_service.h"
#include "direction_frame.h"
#include "game_keys.h"
#include "game_session.h"
#include "game_text_reader.h"
#include "game_window.h"
#include "ground_items.h"
#include "hand_notice.h"
#include "input_actions.h"
#include "input_direction.h"
#include "jump_service.h"
#include "pack_service.h"
#include "kill_notice.h"
#include "key_bindings.h"
#include "key_watch.h"
#include "keyboard_console.h"
#include "keyboard_menu.h"
#include "menu_parts.h"
#include "known_ground_service.h"
#include "level_memory.h"
#include "map_survey_service.h"
#include "menu_keys.h"
#include "movement_service.h"
#include "native_actions.h"
#include "native_belt_fill.h"
#include "native_belt_rows.h"
#include "native_class_choice.h"
#include "native_list_rows.h"
#include "native_pad_approach.h"
#include "native_skill_hand.h"
#include "native_skill_hotkeys.h"
#include "native_skill_icons.h"
#include "native_pointer.h"
#include "native_sort.h"
#include "native_stash_pages.h"
#include "native_swap.h"
#include "native_value_controls.h"
#include "native_widgets.h"
#include "pad_watch.h"
#include "panel_state.h"
#include "play_reach.h"
#include "play_requests.h"
#include "play_screen.h"
#include "press_gate.h"
#include "screen_keys.h"
#include "screen_reader.h"
#include "settings_menu.h"
#include "skill_assign_service.h"
#include "skill_key_service.h"
#include "speech_strings.h"
#include "steer_service.h"
#include "target_service.h"
#include "hop_watch.h"
#include "tutorial.h"
#include "typing_guard.h"
#include "weapon_swap_order.h"
#include "walk_leg.h"
#include "walk_orders.h"
#include "way_out.h"

#include <D2RLPlugin/context.h>
#include <D2RLPlugin/input.h>

#include <windows.h>
#include <algorithm>
#include <atomic>
#include <optional>
#include <string_view>
#include <vector>

namespace D2RAccess::KeyboardService {
namespace {
using NativeActions::Hand;
using MovementService::Mode;
using Play::Command;
using Play::Lifecycle;

const D2RL::PluginContext* g_context = nullptr;
const D2RL::InputService* g_input = nullptr;
std::vector<D2RL::Input::ActionHandle> g_actions;
Play::Requests g_requests;
// A key that presses a button of the open menu, by the button's name in the layout.
std::atomic<const char*> g_press{nullptr};
std::atomic<bool> g_sort{false}, g_fill{false};
std::atomic<bool> g_fillHeld{false}; // the key that fills the belt has not come up since it was taken
constexpr KeyBindings::Menu ActOnce[] = {KeyBindings::Menu::ClickLeft, KeyBindings::Menu::ClickRight, KeyBindings::Menu::FillBelt};
PressGate::Bound<std::size(ActOnce)> g_actOnce; // the keys these are on
constexpr const char* RepairAllButton = "button_repair_all";
constexpr const char* RepairButton = "button_repair";
constexpr const char* TransmuteButton = "convert";
// Whether the game was in play at the last update. Out of play the keys that
// act on the world are left to the game, so A still opens the character screen
// from a menu and Tab is the game's own there.
std::atomic<bool> g_playing{false}, g_loading{false}, g_dead{false};
std::atomic<bool> g_skillList{false};
constexpr std::string_view SkillList = "SkillSelect"; // one panel for both hands

int g_revision = 0;
WaitingOrder g_waiting;

// ---- the arrows ----

bool Down(int key) { return GameWindow::KeyDown(key); }
bool KeyDown(uint32_t key) { return Down(static_cast<int>(key)); }

DirectionFrame::Arrows Arrows() { return {.up = Down(VK_UP), .right = Down(VK_RIGHT), .down = Down(VK_DOWN), .left = Down(VK_LEFT)}; }

// ---- reading keys: the pad's right stick, and its left stick under Y ----

void Read(Command command, bool inPlay) {
	using InputDirection::StickPush;
	switch (command) {
	// In play the stick's left and right step through objects and its up and
	// down through categories; in a menu up and down step through what is read.
	case Command::ReadPrevious: InputDirection::PostRightStickPush(inPlay ? StickPush::Left : StickPush::Up); break;
	case Command::ReadNext:     InputDirection::PostRightStickPush(inPlay ? StickPush::Right : StickPush::Down); break;
	case Command::ReadFirst:    InputDirection::PostRightStickPush(inPlay ? StickPush::Up : StickPush::Left); break;
	case Command::ReadLast:     InputDirection::PostRightStickPush(inPlay ? StickPush::Down : StickPush::Right); break;
	case Command::CompareItem:     InputDirection::PostLeftStickPush(StickPush::Left); break;
	case Command::CompareEquipped: InputDirection::PostLeftStickPush(StickPush::Right); break;
	case Command::RoomLayout:   InputDirection::PostBackWith(InputDirection::FaceButton::Y); break;
	case Command::AreaDescription: InputDirection::PostBackWithRightStick(StickPush::Up); break;
	case Command::Companions:      InputDirection::PostBackWithTrigger(true); break;
	case Command::Repeat:
		if (inPlay) MapSurveyService::Repeat();
		else GameTextReader::RequestRepeat();
		break;
	default: break;
	}
}

// ---- the orders ----

// An order that waited is not to be carried out any more.
void Dropped(const WaitingOrder::Order& order, const char* reason) {
	if (order.behind == WaitingOrder::Behind::Cast) ScreenReader::Withhold(Play::OrderName(order.command), "order", reason);
	else if (order) WayOut::Dropped(reason);
}

// The command to carry out now: one that comes after a tap still to be cast waits for that. `later`: a skill key or one
// that walks was pressed.
Command InTurn(Command pressed, bool later, uint64_t now) {
	const auto tap = SkillKeyService::Pending();
	const auto turn = g_waiting.Look(pressed, {.ms = now, .uncast = tap.any, .walks = tap.walks, .stuck = tap.stuck, .tapped = tap.pressed, .later = later});
	Dropped(turn.replaced, pressed == Command::Stop ? "stopped" : "replaced");
	if (turn.drops) {
		SkillKeyService::GiveWay();
		// Its walk up too: nobody would end a fight whose key was dropped.
		if (MovementService::CurrentMode() == Mode::Fight) MovementService::End("an order took its place", true);
		TargetService::NameNext();
	}
	if (Play::IsOrder(pressed) && g_waiting.What() == WaitingOrder::Behind::Cast)
		AsyncLog::InfoF(g_context, "[keyboard] %s: after the skill key before it", Play::OrderName(pressed));
	return turn.command;
}

bool Dead() { return BodyState::Now().body == BodyState::Body::Down; }

// ---- the game's screens, and running ----

void Open(const D2RL::PluginContext* context, const Lifecycle& state, Command command) {
	using KeyboardMenu::GameScreen;
	const auto screen = command == Command::QuestLog ? GameScreen::QuestLog : command == Command::CharacterScreen ? GameScreen::Character
		: command == Command::RightSkills ? GameScreen::RightSkills : GameScreen::LeftSkills;
	if (!state.ready || !KeyboardMenu::Screen(context, screen))
		ScreenReader::Speak(Strings::Current().unavailable, true);
}

void RunOrWalk(const D2RL::PluginContext* context) {
	const bool runs = !WalkOrders::Runs();
	WalkOrders::SetRuns(runs);
	AsyncLog::InfoF(context, "[keyboard] orders to walk: %s", runs ? "run" : "walk");
	ScreenReader::Speak(runs ? Strings::Current().gaitRunning : Strings::Current().gaitWalking, true);
}

// ---- the keys ----

KeyBindings::Context Now() {
	const bool menu = KeyboardMenu::Active();
	return {.cinematic = PanelState::MoviePlaying(), .playing = g_playing.load(), .loading = g_loading.load(), .typing = TypingGuard::Active(),
		.menu = menu, .menuBox = KeyboardMenu::Typing(), .menuList = KeyboardMenu::TabList() || (menu && MenuParts::Holds()), .skillList = g_skillList.load(),
		.settings = SettingsMenu::IsOpen(),
		.editing = NativePointer::TextEditing().value_or(false), .dead = g_dead.load(), .controlShift = menu && Down(VK_CONTROL) && Down(VK_SHIFT)};
}

void Press(KeyBindings::Menu key, uint32_t code, D2RL::Input::Modifier modifier) {
	using KeyBindings::Menu;
	using KeyboardMenu::Act;
	for (size_t use = 0; use < std::size(ActOnce); ++use) if (ActOnce[use] == key) g_actOnce.Took(use, code);
	switch (key) {
	case Menu::ClickLeft:    KeyboardMenu::Deliver(Act::ClickLeft, modifier); break;
	case Menu::ClickRight:   KeyboardMenu::Deliver(Act::ClickRight, modifier); break;
	case Menu::TabPrevious:  KeyboardMenu::Deliver(Act::TabPrevious); break;
	case Menu::TabNext:      KeyboardMenu::Deliver(Act::TabNext); break;
	case Menu::MenuPrevious: KeyboardMenu::Deliver(Act::MenuPrevious); break;
	case Menu::MenuNext:     KeyboardMenu::Deliver(Act::MenuNext); break;
	case Menu::Detail:       KeyboardMenu::Deliver(Act::Detail); break;
	case Menu::PagePrevious: KeyboardMenu::Deliver(Act::PagePrevious); break;
	case Menu::PageNext:     KeyboardMenu::Deliver(Act::PageNext); break;
	case Menu::ListPrevious: KeyboardMenu::Deliver(Act::ListPrevious); break;
	case Menu::ListNext:     KeyboardMenu::Deliver(Act::ListNext); break;
	case Menu::RepairAll:    g_press = RepairAllButton; break;
	case Menu::Repair:       g_press = RepairButton; break;
	case Menu::Transmute:    g_press = TransmuteButton; break;
	case Menu::Sort:         g_sort = true; break;
	case Menu::FillBelt:     if (!g_fillHeld.exchange(true)) g_fill = true; break;
	case Menu::Usable:
		KeyboardMenu::Deliver(modifier == D2RL::Input::Modifier::Shift ? Act::UsablePrevious : Act::Usable);
		break;
	case Menu::PanelPrevious: KeyboardMenu::Deliver(Act::PanelPrevious); break;
	case Menu::PanelNext:     KeyboardMenu::Deliver(Act::PanelNext); break;
	case Menu::None:
	case Menu::Nothing:      break;
	}
}

// A click's or the fill's key has come up: its next press is anew.
void LetGo(KeyBindings::Menu key) {
	using KeyBindings::Menu;
	if (key == Menu::ClickLeft) KeyboardMenu::LetGo(KeyboardMenu::Act::ClickLeft);
	if (key == Menu::ClickRight) KeyboardMenu::LetGo(KeyboardMenu::Act::ClickRight);
	if (key == Menu::FillBelt) g_fillHeld = false;
}

// What a key means here and now, done or posted; whether it is kept from the game. Any thread. `describing`: for a
// press made up later, whether the describe key was down as it went down.
bool Answer(const KeyBindings::Row& row, bool pressed, uint32_t key, D2RL::Input::Modifier modifier, std::optional<bool> describing = std::nullopt) {
	using KeyBindings::HoldChange;
	const auto context = Now();
	const auto verdict = KeyBindings::Resolve(row, pressed, modifier, context);
	if (verdict.hold == HoldChange::End) g_requests.Released(verdict.command, KeyDown);
	if (!pressed) {
		g_requests.Unspend(key, KeyDown);
		LetGo(row.menu);
	}
	const bool counts = !pressed || g_requests.Takes(key, KeyBindings::Plays(context));
	if (!verdict.kept) {
		if (pressed) {
			KeyWatch::Reported(key);
			TypingGuard::Stopped(row.key.id);
		}
		return false;
	}
	// The repeats of a held key end here. They are no report of its next press.
	if (!counts) return true;
	if (verdict.hold == HoldChange::Begin && verdict.menu == KeyBindings::Menu::None && DescribeService::Enabled()
		&& g_requests.Describes(verdict.command, key, describing ? *describing : g_requests.Describing() || KeyWatch::DescribeKeyDown())) {
		KeyWatch::Reported(key);
		return true;
	}
	if (verdict.hold != HoldChange::None && !g_requests.Down(verdict.command, key)) return true;
	if (pressed) KeyWatch::Reported(key);
	if (verdict.hold == HoldChange::Once) g_requests.Spend(key);
	// The press that shut the list of skills over a menu is not that menu's too.
	if (verdict.menu != KeyBindings::Menu::None && Play::IsOnce(row.command) && g_requests.Held(row.command)) return true;
	if (verdict.menu != KeyBindings::Menu::None) Press(verdict.menu, key, modifier);
	else if (verdict.hold == HoldChange::Begin) g_requests.Begin(verdict.command, row.inPlace, DirectionFrame::Heading(Arrows()));
	else g_requests.Post(verdict.command);
	return true;
}

auto __cdecl OnAction(const D2RL::PluginContext*, const D2RL::Input::ActionEvent* event, void* userData) noexcept
	-> D2RL::Input::ActionResult {
	if (!D2RL::Input::HasActionEventField(event, D2RL::Input::ActionEventRequiredSize)) return D2RL::Input::ActionResult::Ignored;
	const bool kept = Answer(*static_cast<const KeyBindings::Row*>(userData), event->kind == D2RL::Input::ActionEventKind::Pressed,
		static_cast<uint32_t>(event->binding.key), event->binding.modifier);
	return kept ? D2RL::Input::ActionResult::Handled : D2RL::Input::ActionResult::Ignored;
}

// A press the loader kept to itself is answered as any other. One that is for play and finds the area still loading is
// answered too; in a menu one that would act on the world means nothing, and leaves a line.
void WatchKeys(const Lifecycle& state, uint64_t now) {
	const auto context = Now();
	for (const auto& press : KeyWatch::Look(g_context, {.ms = now, .plays = KeyBindings::Plays(context),
		.noGame = !state.ready && MenuKeys::Foreground(), .settings = context.settings, .revision = state.revision,
		.describing = g_requests.Describing()})) {
		if (press.found == MissedPress::Found::Missed) { (void)Answer(*press.row, true, press.key, press.modifier, press.describing); continue; }
		// A game being entered has its loading screen up before it has begun.
		if ((!state.ready && !context.loading) || !MenuKeys::Foreground()) continue;
		auto where = context;
		where.loading = context.loading || (!context.menu && (!state.level || PlayScreen::Inspect(true) == PlayScreen::State::Unavailable));
		if (KeyboardMenu::Off() && KeyBindings::MenuKeyUnanswered(*press.row, context, NativeWidgets::SupportsTree())) {
			AsyncLog::InfoF(g_context, "[keys] %s went down in a menu, and the keyboard's menus are off", press.row->key.id);
			ScreenReader::Answer(FeatureReport::Off(Strings::Current(), FeatureReport::Group::KeyboardMenus));
			continue;
		}
		const auto unplayed = KeyBindings::OutOfPlay(*press.row, where);
		if (unplayed == KeyBindings::Unplayed::Nothing) continue;
		const bool loading = unplayed == KeyBindings::Unplayed::Loading, dead = unplayed == KeyBindings::Unplayed::Dead;
		AsyncLog::InfoF(g_context, "[keys] %s went down out of play: %s", press.row->key.id,
			loading ? "the area is still loading" : dead ? "the player is dead" : "a menu is up");
		if (loading || dead) ScreenReader::Answer(loading ? Strings::Current().loading : Strings::Current().playerDead);
	}
}

void OnSession(const D2RL::PluginContext*, const GameSession::Event&) { WayOut::Forget(); }
}

bool Register(const D2RL::PluginContext* context, bool nativeHooks) {
	if (!context) return false;
	g_context = context;
	LevelMemory::Register(context);
	KnownGroundService::Register(context);
	WalkOrders::Register(context);
	WalkLeg::Register(context);
	MovementService::Register(context);
	WayOut::Register(context);
	SteerService::Register(context);
	ActWatch::Register(context);
	CombatService::Register(context);
	SkillKeyService::Register(context);
	JumpService::Register(context);
	PackService::Register(context);
	DescribeService::Register(context);
	HopWatch::Register(context);
	SettingsMenu::Register(context);
	TargetService::Register(context);
	(void)NativeActions::Initialize(context, nativeHooks);
	if (nativeHooks) (void)NativeSort::Initialize(context);
	if (nativeHooks) (void)NativeSwap::Initialize(context);
	if (nativeHooks) (void)NativePadApproach::Initialize(context);
	if (nativeHooks) (void)NativeBeltRows::Initialize(context);
	if (nativeHooks) (void)NativeBeltFill::Initialize(context);
	if (nativeHooks) (void)NativeSkillHand::Initialize(context);
	if (nativeHooks) (void)NativeSkillIcons::Initialize(context);
	if (nativeHooks) (void)NativeValueControls::Initialize(context);
	if (nativeHooks) (void)NativeClassChoice::Initialize(context);
	if (nativeHooks) (void)NativeListRows::Initialize(context);
	if (nativeHooks) (void)NativeStashPages::Initialize(context);
	NativeSkillHotkeys::SetQuickAim(CombatService::AimQuickCast, CombatService::QuickCastOnCorpse);
	if (!GameSession::Subscribe("keyboard", GameSession::Kind::Joined | GameSession::Kind::Left, OnSession)) { Unregister(); return false; }
	if (context->QueryService(&g_input) == D2RL::ServiceQueryResult::Success
		&& D2RL::HasInputServiceField(g_input, D2RL::InputServiceRequiredSize)) {
		size_t registered = 0, offered = 0;
		for (const auto& row : KeyBindings::Rows()) {
			const auto& key = row.key;
			const auto action = Registration(key, OnAction, const_cast<KeyBindings::Row*>(&row));
			D2RL::Input::ActionHandle handle = D2RL::Input::InvalidHandle;
			const auto result = InputActions::Register(g_input, context, &action, &handle);
			++offered;
			if (result != D2RL::Input::Result::Success) {
				AsyncLog::WarnF(context, "[keyboard] %s was refused by the loader: result %u", key.id, static_cast<unsigned>(result));
				continue;
			}
			++registered;
			g_actions.push_back(handle);
			// The key the loader really gave it: a saved or a clashing binding shows here.
			D2RL::Input::Binding bound{};
			if (g_input->getBinding && g_input->getBinding(context, handle, D2RL::Input::BindingSlot::Primary, &bound) == D2RL::Input::Result::Success
				&& (bound.key != key.key || bound.modifier != key.modifier))
				AsyncLog::WarnF(context, "[keyboard] %s is bound to key 0x%X modifier %u, not its default 0x%X modifier %u", key.id,
					static_cast<unsigned>(bound.key), static_cast<unsigned>(bound.modifier),
					static_cast<unsigned>(key.key), static_cast<unsigned>(key.modifier));
		}
		AsyncLog::InfoF(context, "[keyboard] %zu of %zu keys registered; actions=%u.", registered, offered, NativeActions::Available() ? 1u : 0u);
	}
	InputActions::SetPressHook(GameKeys::Pressed);
	KeyboardConsole::Register(context);
	return true;
}

void Tick(const D2RL::PluginContext* context) {
	if (!g_context) return;
	const uint64_t now = GetTickCount64();
	InputActions::Tick(context, now);
	const Lifecycle state = GameSession::Now();
	const bool inPlay = state.ready && PlayScreen::InPlay();
	g_loading = PlayScreen::Loading();
	// What is down as the keys begin to play again was pressed before, and is no press of play.
	if (inPlay && !KeyBindings::Plays(Now())) g_requests.Spend(KeyDown);
	// Before g_playing: a key held down across the opening of the list must not find a menu without it.
	g_skillList = !inPlay && std::ranges::find(PanelState::OpenPanels(), SkillList) != PanelState::OpenPanels().end();
	g_playing = inPlay;
	TypingGuard::Sample(context, inPlay);
	g_actOnce.Look(KeyDown, [](size_t use) { LetGo(ActOnce[use]); });
	WatchKeys(state, now);
	HandNotice::Watch(context, state.session, inPlay, now);
	BodyState::Sample();
	g_dead = state.ready && !inPlay && Dead();
	const auto keys = Now();
	GameKeys::Tick(context, {.plays = KeyBindings::Plays(keys), .dead = state.ready && !keys.loading && Dead(), .elsewhere = keys.typing || keys.editing || keys.menuBox});
	ScreenKeys::Tick(context, keys, state.ready && MenuKeys::Foreground() && !keys.typing && !keys.editing && !keys.menuBox, now);
	ActWatch::Tick(state, inPlay, now);
	if (const char* button = g_press.exchange(nullptr); button && !KeyboardMenu::Press(context, button))
		ScreenReader::Speak(Strings::Current().unavailable, true);
	if (g_sort.exchange(false) && !KeyboardMenu::Sort(context)) ScreenReader::Speak(Strings::Current().unavailable, true);
	if (g_fill.exchange(false) && !KeyboardMenu::FillBelt(context)) ScreenReader::Speak(Strings::Current().unavailable, true);
	g_requests.Post(SettingsMenu::PadCommand(inPlay));
	auto command = g_requests.Take(inPlay);
	if (SettingsMenu::Handle(command, now)) command = Command::None;
	// Dying, or dead with its screen still coming up; with it up the key has been answered.
	if (inPlay && Dead() && KeyBindings::NeedsLife(command)) {
		ScreenReader::Answer(Strings::Current().playerDead);
		command = Command::None;
	}
	if (DescribeService::Handle(state, inPlay, command)) command = Command::None;
	if (command == Command::LootFilter) {
		const bool on = !GroundItems::LootFilter::Active();
		GroundItems::LootFilter::SetActive(on);
		AsyncLog::InfoF(context, "[items] loot filter %s (LB)", on ? "on" : "off");
		ScreenReader::Speak(on ? Strings::Current().lootFilterOn : Strings::Current().lootFilterOff, true);
	}
	WeaponSwapOrder::Tick(context);
	if (command == Command::Swap && state.ready) WeaponSwapOrder::Give(context);
	switch (command) {
	case Command::QuestLog:
	case Command::CharacterScreen:
	case Command::RightSkills:
	case Command::LeftSkills: Open(context, state, command); break;
	case Command::RunOrWalk:  RunOrWalk(context); break;
	default: break;
	}
	SkillAssignService::Tick(context, g_skillList.load(), command, now);
	Read(command, inPlay);
	if (state.revision != g_revision) {
		g_revision = state.revision;
		MovementService::CarryWalk(state, now);
		TargetService::Held().Enter(state.session, state.level);
		TargetService::Log("another level or game");
		CombatService::Clear();
		SkillKeyService::Drop("stale");
		Dropped(g_waiting.Leave(), "stale");
		MovementService::EnterLevel();
	}
	const bool typing = TypingGuard::Active();
	if (typing) g_requests.ReleaseHolds();
	else g_requests.ReleaseLost(KeyDown);
	// An arrow held through a change of area walks on after it, so the loading screen is no menu to them.
	auto arrowKeys = Now();
	arrowKeys.loading = false;
	const auto arrows = SteerService::Count(Arrows(), KeyBindings::Plays(arrowKeys));
	const bool arrowsTurn = SteerService::ArrowsTurn(arrows, g_requests, inPlay, now);
	if (command == Command::LogOn || command == Command::LogOff || command == Command::TestStatus) KeyboardConsole::Run(state, command);
	if (!inPlay) {
		// A menu or a dialogue has the keyboard now. What was under way ends
		// without a word, and without a stop the menu did not ask for.
		SkillKeyService::Rest(state, g_requests, now);
		(void)WayOut::Tick(state, false, now);
		Dropped(g_waiting.Leave(), "player took over");
		if (Play::IsOrder(command)) ScreenReader::Withhold(Play::OrderName(command), "order", "player took over");
		if (MovementService::Underway()) {
			ActWatch::Cancel("player took over");
			MovementService::End("not in play", false);
		}
		WalkOrders::Overtaken();
		return;
	}
	if (command == Command::TestRun || command == Command::TestPlain || command == Command::TestHalt) KeyboardConsole::Run(state, command);
	HopWatch::Tick(state, now);
	MovementService::Sweep(state, now);
	PadWatch::Tick(state, now);

	if (arrowsTurn) SteerService::Arrows(state, SkillKeyService::Busy(), now);
	else (void)WalkOrders::Stand(WalkOrders::By::Arrows);

	if (!PackService::Run(state, command)) JumpService::Run(state, command);
	SkillKeyService::Tick(state, g_requests, DirectionFrame::Heading(arrows), now);
	PackService::Tick(state, now);
	KillNotice::Tick(state, now);
	const bool waited = g_waiting.What() != WaitingOrder::Behind::Nothing;
	const bool later = SkillKeyService::TookPress() | SteerService::TookPress();
	command = InTurn(command, later, now);
	Tutorial::Carried(command);
	SteerService::Pressed(command);
	switch (command) {
	case Command::Act:        ActService::Begin(state, false, now); break;
	case Command::ActInPlace: ActService::Begin(state, true, now); break;
	case Command::WalkToTarget:   MovementService::BeginWalk(state); break;
	case Command::Explore:        if (JumpService::Nearest(state, Jump::Kind::Unexplored)) ActService::Begin(state, false, now); break;
	case Command::Retreat:        MovementService::BeginRetreat(state); break;
	case Command::Stop: {
		// With nothing under way it lets go of the target.
		const bool idle = !waited && !MovementService::Underway() && WalkOrders::Walking() != WalkOrders::By::Arrows && SkillKeyService::Idle() && !ActWatch::Owes() && TargetService::Held().Get();
		ActWatch::Cancel("stopped");
		SteerService::Drop();
		SkillKeyService::Drop("stopped");
		MovementService::End("stop key", true);
		if (idle) TargetService::Clear("stop key");
		ScreenReader::Speak(idle ? Strings::Current().targetCleared : Strings::Current().walkStopped, true);
		break;
	}
	default: break;
	}
	if (const auto kept = WayOut::Tick(state, true, now)) {
		TargetService::Named(*kept); // by "Waiting", and nobody asks now
		MovementService::Use(state, *kept, false);
	}

	SteerService::Take(state, SkillKeyService::Busy(), now);
	MovementService::WalkOn(state, now);
	const bool free = !SkillKeyService::Busy();
	if (!MovementService::Due(now, free && CombatService::Waits())) return;
	switch (MovementService::CurrentMode()) {
	case Mode::Walk:
	case Mode::Interact:
	case Mode::Explore:
	case Mode::Retreat: (void)MovementService::Walk(state, now); break;
	case Mode::Fight:
		// The act key's blow is of the left hand's own skill.
		if (!CombatService::StrikingOwn() || !SkillKeyService::Owes(Hand::Left)) CombatService::Fight(context, state, free, now);
		break;
	case Mode::Steer:   SteerService::Look(state, now); break;
	case Mode::Idle:    break;
	}
}

bool Playing() { return g_playing.load(); }
WaitingOrder& Waiting() { return g_waiting; }
bool SkillListOpen() { return g_skillList.load(); }
bool SettingsOpen() { return SettingsMenu::IsOpen(); }
void Post(Command command) { g_requests.Post(command); }
void Hold(Command command, bool down) {
	if (!down) g_requests.Up(command);
	else if (Play::IsHold(command) && g_requests.Down(command, 0)) g_requests.Begin(command);
}
void PostInPlay(Command command) { g_requests.PostInPlay(command); }

void CancelAfterFault() noexcept {
	const bool moving = MovementService::CurrentMode() != Mode::Idle || WalkOrders::Walking() == WalkOrders::By::Arrows;
	MovementService::CancelAfterFault(moving && g_playing.load());
	ActWatch::Reset();
	SteerService::Reset();
	g_requests.Clear();
	g_press = nullptr;
	g_sort = g_fill = false;
	WeaponSwapOrder::Reset();
	WalkOrders::Overtaken();
	(void)g_waiting.Drop();
	TargetService::Reset();
	JumpService::Reset();
	PackService::Reset();
	CombatService::Clear();
	SkillKeyService::Clear();
	SkillAssignService::Reset();
}

void Unregister() {
	InputActions::SetPressHook(nullptr);
	ActWatch::Reset();
	SteerService::Reset();
	MovementService::End("unregister", false);
	g_press = nullptr;
	g_sort = false;
	g_fill = g_fillHeld = false;
	WeaponSwapOrder::Reset();
	GameSession::Unsubscribe(OnSession);
	if (g_context && g_input) for (const auto handle : g_actions) (void)InputActions::Unregister(g_input, g_context, handle);
	g_actions.clear();
	g_context = nullptr;
	g_input = nullptr;
	g_requests.Clear();
	TypingGuard::Reset();
	KeyWatch::Reset();
	TargetService::Reset();
	CombatService::Reset();
	SkillKeyService::Clear();
	SkillAssignService::Reset();
	JumpService::Reset();
	PackService::Reset();
	MovementService::Reset();
	LevelMemory::Reset();
	KnownGroundService::Reset();
	HopWatch::Reset();
	SettingsMenu::Reset();
	KeyboardConsole::Reset();
	ScreenKeys::Reset();
	g_revision = 0;
	(void)g_waiting.Drop();
	WalkOrders::Overtaken();
	g_playing = g_loading = g_skillList = false;
}
}
