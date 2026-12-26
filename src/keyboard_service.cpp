#include "keyboard_service.h"

#include "act_service.h"
#include "act_watch.h"
#include "async_log.h"
#include "auto_walk.h"
#include "combat_service.h"
#include "direction_frame.h"
#include "game_text_reader.h"
#include "ground_items.h"
#include "hand_notice.h"
#include "input_actions.h"
#include "input_direction.h"
#include "jump_service.h"
#include "key_bindings.h"
#include "keyboard_console.h"
#include "keyboard_menu.h"
#include "level_memory.h"
#include "map_survey_service.h"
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
#include "native_skill_navigation.h"
#include "native_sort.h"
#include "native_stash_pages.h"
#include "native_swap.h"
#include "native_value_controls.h"
#include "native_weapon_set.h"
#include "native_world.h"
#include "panel_state.h"
#include "play_reach.h"
#include "play_requests.h"
#include "radar_ui.h"
#include "screen_reader.h"
#include "settings_menu.h"
#include "speech_strings.h"
#include "target_service.h"
#include "teleport_probe.h"
#include "typing_guard.h"
#include "walk_orders.h"
#include "wall_slide_service.h"

#include <D2RLPlugin/context.h>
#include <D2RLPlugin/input.h>
#include <D2RLPlugin/lifecycle_events.h>

#include <windows.h>
#include <algorithm>
#include <atomic>
#include <cmath>
#include <mutex>
#include <string_view>
#include <vector>

namespace D2RAccess::KeyboardService {
namespace {
using Kind = D2RL::Lifecycle::GameplayEventKind;
using NativeActions::Hand;
using MovementService::Mode;
using Play::Command;
using Play::Distance;
using Play::Lifecycle;
using Radar::Position;

// Policy, not game constants. Distances are collision subtiles.
constexpr uint64_t StepMs = 200;      // how often a held arrow gives its next order
constexpr double Stride = 10;         // how far ahead a held arrow aims
constexpr uint64_t SwapAnswerMs = 700; // a swap the game has not made by then was refused

std::mutex g_mutex;
Lifecycle g_state;
const D2RL::PluginContext* g_context = nullptr;
const D2RL::LifecycleService* g_lifecycle = nullptr;
const D2RL::InputService* g_input = nullptr;
std::vector<D2RL::Lifecycle::ListenerHandle> g_listeners;
std::vector<D2RL::Input::ActionHandle> g_actions;
Play::Requests g_requests;
// A key that presses a button of the open menu, by the button's name in the layout.
std::atomic<const char*> g_press{nullptr};
std::atomic<bool> g_sort{false}, g_fill{false};
// A swap that was asked for: when, and the set that was in use. 0 when none is waited for.
uint64_t g_swapAsked = 0;
bool g_swapFrom = false;
constexpr const char* RepairAllButton = "button_repair_all";
constexpr const char* RepairButton = "button_repair";
constexpr const char* TransmuteButton = "convert";
// Whether the game was in play at the last update. Out of play the keys that
// act on the world are left to the game, so A still opens the character screen
// from a menu and Tab is the game's own there.
std::atomic<bool> g_playing{false};
std::atomic<bool> g_skillList{false};
constexpr std::string_view SkillList = "SkillSelect"; // one panel for both hands

int g_revision = 0;
uint64_t g_nextStep = 0, g_nextBeside = 0;
bool g_stepping = false;    // a held arrow is walking the character
Position g_pushing{};       // the way a held arrow found no step at its last look; zero when it found one

// ---- the arrows ----

bool Down(int key) { return (GetAsyncKeyState(key) & 0x8000) != 0; }

// The world direction the held arrows ask for; zero when none is held.
Position Heading() {
	return DirectionFrame::Heading({.up = Down(VK_UP), .right = Down(VK_RIGHT), .down = Down(VK_DOWN), .left = Down(VK_LEFT)});
}

// The push into a wall, refused by the mod since the game is given no order to refuse:
// the wall bump and the radar's wall ahead hear it as they hear the stick's.
void Push(Position heading) { WallSlideService::CountRefusal(static_cast<float>(heading.x), static_cast<float>(heading.y)); }

void Step(const Lifecycle& state, Position heading, uint64_t now) {
	if (now < g_nextStep) {
		// Between looks the push goes on every tick, as a held stick retries every frame:
		// one look every StepMs, slowed by a long tick, would outlast the bump's releaseMs
		// and thud again.
		if (heading.x == g_pushing.x && heading.y == g_pushing.y) Push(heading);
		return;
	}
	g_nextStep = now + StepMs;
	g_pushing = {};
	Radar::World world;
	if (!NativeWorld::Read(state.player, state.session, state.level, world)) return;
	// As far that way as the body walks straight, so a wall stops the walk at the wall.
	for (double reach = Stride; reach >= 1; reach -= 1) {
		const Position aim{std::round(world.player.x + heading.x * reach), std::round(world.player.y + heading.y * reach)};
		if (Distance(aim, world.player) < 1 || !AutoWalk::Straight(world, world.player, aim)) continue;
		g_stepping = true;
		(void)WalkOrders::Order(state, world, aim, now);
		return;
	}
	// No step that way at all: a marker left beside the character is one of
	// the things that does it, and no order is given here for the game to refuse.
	// The bump's own contact test keeps a creature in the way silent: only terrain thuds.
	g_pushing = heading;
	Push(heading);
	if (now >= g_nextBeside) {
		g_nextBeside = now + WalkOrders::StuckMs;
		WalkOrders::TakeOffMarkers(state, world, true);
	}
}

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

// ---- the weapon swap ----

// The game's own key handler is run; the weapons in hand are named by the
// weapon swap's own announcement when the set changes (weapon_swap_service.h).
void Swap(const D2RL::PluginContext* context, uint64_t now) {
	const auto set = NativeWeaponSet::SecondSet();
	if (NativeSwap::Swap(context) != NativeSwap::Result::Asked) {
		ScreenReader::Speak(Strings::Current().unavailable, true);
		return;
	}
	if (!set) return;
	g_swapAsked = now;
	g_swapFrom = *set;
}

// The game refuses in silence: in the middle of a blow, with input taken by
// something else, and whatever the server refuses. The player is told.
void SwapAnswer(const D2RL::PluginContext* context, uint64_t now) {
	if (!g_swapAsked) return;
	const auto set = NativeWeaponSet::SecondSet();
	if (set && *set != g_swapFrom) { g_swapAsked = 0; return; }
	if (now - g_swapAsked < SwapAnswerMs) return;
	g_swapAsked = 0;
	AsyncLog::InfoF(context, "[swap] the set in use did not change in %llu ms: refused", static_cast<unsigned long long>(SwapAnswerMs));
	ScreenReader::Speak(Strings::Current().unavailable, true);
}

// ---- the game's screens, and running ----

void Open(const D2RL::PluginContext* context, const Lifecycle& state, Command command) {
	using KeyboardMenu::GameScreen;
	const auto screen = command == Command::QuestLog ? GameScreen::QuestLog : command == Command::CharacterScreen ? GameScreen::Character
		: command == Command::RightSkills ? GameScreen::RightSkills : GameScreen::LeftSkills;
	if (!state.ready || !KeyboardMenu::Screen(context, screen)) ScreenReader::Speak(Strings::Current().unavailable, true);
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
	return {.cinematic = PanelState::MoviePlaying(), .playing = g_playing.load(), .typing = TypingGuard::Active(),
		.menu = menu, .menuBox = KeyboardMenu::Typing(), .menuList = KeyboardMenu::TabList(), .skillList = g_skillList.load(),
		.settings = SettingsMenu::IsOpen(),
		.editing = NativeSkillNavigation::TextEditing().value_or(false), .controlShift = menu && Down(VK_CONTROL) && Down(VK_SHIFT)};
}

void Press(KeyBindings::Menu key) {
	using KeyBindings::Menu;
	using KeyboardMenu::Act;
	switch (key) {
	case Menu::ClickLeft:    KeyboardMenu::Deliver(Act::ClickLeft); break;
	case Menu::ClickRight:   KeyboardMenu::Deliver(Act::ClickRight); break;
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
	case Menu::FillBelt:     g_fill = true; break;
	case Menu::None:
	case Menu::Nothing:      break;
	}
}

auto __cdecl OnAction(const D2RL::PluginContext*, const D2RL::Input::ActionEvent* event, void* userData) noexcept
	-> D2RL::Input::ActionResult {
	using KeyBindings::HoldChange;
	if (!D2RL::Input::HasActionEventField(event, D2RL::Input::ActionEventRequiredSize)) return D2RL::Input::ActionResult::Ignored;
	const auto& row = *static_cast<const KeyBindings::Row*>(userData);
	const bool pressed = event->kind == D2RL::Input::ActionEventKind::Pressed;
	const auto verdict = KeyBindings::Resolve(row, pressed, event->binding.modifier, Now());
	if (verdict.hold == HoldChange::End) g_requests.Up(verdict.command);
	if (!verdict.kept) {
		if (pressed) TypingGuard::Stopped(row.key.id);
		return D2RL::Input::ActionResult::Ignored;
	}
	if (verdict.hold != HoldChange::None && !g_requests.Down(verdict.command, static_cast<uint32_t>(event->binding.key)))
		return D2RL::Input::ActionResult::Handled;
	// The press that shut the list of skills over a menu is not that menu's too.
	if (verdict.menu != KeyBindings::Menu::None && Play::IsOnce(row.command) && g_requests.Held(row.command)) return D2RL::Input::ActionResult::Handled;
	if (verdict.menu != KeyBindings::Menu::None) Press(verdict.menu);
	else if (verdict.hold == HoldChange::Begin) g_requests.Begin(verdict.command);
	else g_requests.Post(verdict.command);
	return D2RL::Input::ActionResult::Handled;
}

void __cdecl OnGameplay(const D2RL::PluginContext*, const D2RL::Lifecycle::GameplayEvent* event, void*) noexcept {
	if (!D2RL::Lifecycle::HasGameplayEventField(event, D2RL::Lifecycle::GameplayEventRequiredSize)) return;
	std::lock_guard lock(g_mutex);
	g_state.session = event->sessionGeneration;
	if (event->kind == Kind::GameJoined || event->kind == Kind::GameLeft) {
		g_state.ready = false;
		g_state.level = g_state.cameFrom = 0;
		g_state.levelChangedMs = 0;
		MovementService::ForgetWarp();
	}
	else if (event->kind == Kind::LocalPlayerReady) { g_state.ready = true; g_state.player = event->playerId; g_state.level = g_state.cameFrom = 0; }
	else if (event->kind == Kind::ActChanged) { g_state.level = 0; g_state.levelChangedMs = GetTickCount64(); }
	else if (event->kind == Kind::LevelChanged) {
		// The level left is the way back; the first level of a game has none.
		g_state.cameFrom = event->previousValue > 0 ? event->previousValue : 0;
		g_state.level = event->currentValue;
		g_state.levelChangedMs = GetTickCount64();
	}
	++g_state.revision;
}

}

bool Register(const D2RL::PluginContext* context, bool nativeHooks) {
	if (!context) return false;
	g_context = context;
	LevelMemory::Register(context);
	WalkOrders::Register(context);
	MovementService::Register(context);
	ActWatch::Register(context);
	CombatService::Register(context);
	JumpService::Register(context);
	TeleportProbe::Register(context);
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
	if (context->QueryService(&g_lifecycle) != D2RL::ServiceQueryResult::Success
		|| !D2RL::HasLifecycleServiceField(g_lifecycle, D2RL::LifecycleServiceRequiredSize)) { Unregister(); return false; }
	for (auto kind : {Kind::GameJoined, Kind::GameLeft, Kind::LocalPlayerReady, Kind::ActChanged, Kind::LevelChanged}) {
		const D2RL::Lifecycle::GameplayEventListener listener{.structSize = D2RL::Lifecycle::GameplayEventListenerSize, .kind = kind, .callback = OnGameplay};
		D2RL::Lifecycle::ListenerHandle handle = D2RL::Lifecycle::InvalidHandle;
		if (g_lifecycle->registerGameplayEventListener(context, &listener, &handle) != D2RL::Lifecycle::Result::Success) { Unregister(); return false; }
		g_listeners.push_back(handle);
	}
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
	KeyboardConsole::Register(context);
	return true;
}

void Tick(const D2RL::PluginContext* context) {
	if (!g_context) return;
	const uint64_t now = GetTickCount64();
	InputActions::Tick(context, now);
	const Lifecycle state = State();
	const bool inPlay = state.ready && RadarUi::InPlay();
	// Before g_playing: a key held down across the opening of the list must not find a menu without it.
	g_skillList = !inPlay && std::ranges::find(PanelState::OpenPanels(), SkillList) != PanelState::OpenPanels().end();
	g_playing = inPlay;
	TypingGuard::Sample(context, inPlay);
	HandNotice::Watch(context, state.session, inPlay, now);
	ActWatch::Tick(state, inPlay, now);
	if (const char* button = g_press.exchange(nullptr); button && !KeyboardMenu::Press(context, button))
		ScreenReader::Speak(Strings::Current().unavailable, true);
	if (g_sort.exchange(false) && !KeyboardMenu::Sort(context)) ScreenReader::Speak(Strings::Current().unavailable, true);
	if (g_fill.exchange(false) && !KeyboardMenu::FillBelt(context)) ScreenReader::Speak(Strings::Current().unavailable, true);
	g_requests.Post(SettingsMenu::PadCommand(inPlay));
	auto command = g_requests.Take(inPlay);
	if (SettingsMenu::Handle(command, now)) command = Command::None;
	if (command == Command::LootFilter) {
		const bool on = !GroundItems::LootFilter::Active();
		GroundItems::LootFilter::SetActive(on);
		AsyncLog::InfoF(context, "[items] loot filter %s (LB)", on ? "on" : "off");
		ScreenReader::Speak(on ? Strings::Current().lootFilterOn : Strings::Current().lootFilterOff, true);
	}
	if (command == Command::Swap && state.ready) Swap(context, now);
	SwapAnswer(context, now);
	switch (command) {
	case Command::QuestLog:
	case Command::CharacterScreen:
	case Command::RightSkills:
	case Command::LeftSkills: Open(context, state, command); break;
	case Command::RunOrWalk:  RunOrWalk(context); break;
	default: break;
	}
	Read(command, inPlay);
	if (state.revision != g_revision) {
		g_revision = state.revision;
		MovementService::CarryWalk(state, now);
		MovementService::End("lifecycle", false);
		TargetService::Held().Enter(state.session, state.level);
		TargetService::Log("another level or game");
		CombatService::Clear();
		MovementService::EnterLevel();
		g_stepping = false;
	}
	const bool typing = TypingGuard::Active();
	if (typing) g_requests.ReleaseHolds();
	else g_requests.ReleaseLost([](uint32_t key) { return Down(static_cast<int>(key)); });
	const bool attack = g_requests.TakeBegun(Command::Attack), cast = g_requests.TakeBegun(Command::Cast);
	if (command == Command::LogOn || command == Command::LogOff || command == Command::TestStatus) KeyboardConsole::Run(state, command);
	if (!inPlay) {
		// A menu or a dialogue has the keyboard now. What was under way ends
		// without a word, and without a stop the menu did not ask for.
		if (MovementService::CurrentMode() != Mode::Idle) MovementService::End("not in play", false);
		g_stepping = false;
		return;
	}
	if (command == Command::TestRun || command == Command::TestPlain || command == Command::TestHalt) KeyboardConsole::Run(state, command);
	TeleportProbe::Tick(state, now);
	MovementService::Sweep(state, now);
	MovementService::Sent(state, now);

	// The arrows walk while held, and end whatever else was walking. While the
	// player types they are the text cursor's.
	if (const Position heading = typing ? Position{} : Heading(); heading.x != 0 || heading.y != 0) {
		if (NativeActions::Available()) {
			ActWatch::Cancel("player took over");
			if (MovementService::CurrentMode() != Mode::Idle && MovementService::CurrentMode() != Mode::Fight) MovementService::End("arrow key", false);
			if (MovementService::CurrentMode() == Mode::Idle) Step(state, heading, now);
		}
	} else if (g_stepping) {
		g_stepping = false;
		(void)NativeActions::Halt();
	}

	if (attack) CombatService::BeginFight(context, state, Hand::Left, now);
	else if (cast) CombatService::BeginFight(context, state, Hand::Right, now);
	switch (command) {
	case Command::Act:        ActService::Begin(state, false, now); break;
	case Command::ActInPlace: ActService::Begin(state, true, now); break;
	case Command::TargetNext: JumpService::Step(state, Jump::Kind::Enemy, 1); break;
	case Command::TargetPrevious: JumpService::Step(state, Jump::Kind::Enemy, -1); break;
	case Command::UnexploredNext: JumpService::Step(state, Jump::Kind::Unexplored, 1); break;
	case Command::UnexploredPrevious: JumpService::Step(state, Jump::Kind::Unexplored, -1); break;
	case Command::LootNext: JumpService::Step(state, Jump::Kind::Loot, 1); break;
	case Command::LootPrevious: JumpService::Step(state, Jump::Kind::Loot, -1); break;
	case Command::ObjectNext: JumpService::Step(state, Jump::Kind::Object, 1); break;
	case Command::ObjectPrevious: JumpService::Step(state, Jump::Kind::Object, -1); break;
	case Command::ExitNext: JumpService::Step(state, Jump::Kind::Exit, 1); break;
	case Command::ExitPrevious: JumpService::Step(state, Jump::Kind::Exit, -1); break;
	case Command::PlayerNext: JumpService::Step(state, Jump::Kind::Player, 1); break;
	case Command::PlayerPrevious: JumpService::Step(state, Jump::Kind::Player, -1); break;
	case Command::TownNext: JumpService::Step(state, Jump::Kind::Townsfolk, 1); break;
	case Command::TownPrevious: JumpService::Step(state, Jump::Kind::Townsfolk, -1); break;
	case Command::WalkToTarget:   MovementService::BeginWalk(state); break;
	case Command::Explore:        if (JumpService::Nearest(state, Jump::Kind::Unexplored)) ActService::Begin(state, false, now); break;
	case Command::Retreat:        MovementService::BeginRetreat(state); break;
	case Command::Stop: {
		// With nothing under way it lets go of the target.
		const bool idle = MovementService::CurrentMode() == Mode::Idle && !g_stepping && !ActWatch::Owes() && TargetService::Held().Get();
		ActWatch::Cancel("stopped");
		MovementService::End("stop key", true);
		if (idle) TargetService::Clear("stop key");
		ScreenReader::Speak(idle ? Strings::Current().targetCleared : Strings::Current().walkStopped, true);
		break;
	}
	default: break;
	}

	if (MovementService::CurrentMode() == Mode::Fight && !CombatService::Striking()
		&& !g_requests.Held(CombatService::FightingHand() == Hand::Left ? Command::Attack : Command::Cast)) CombatService::Release();
	MovementService::WalkOn(state, now);
	if (!MovementService::Due(now)) return;
	switch (MovementService::CurrentMode()) {
	case Mode::Walk:
	case Mode::Interact:
	case Mode::Explore:
	case Mode::Retreat: (void)MovementService::Walk(state, now); break;
	// The enemy has come into view: from there on the blow finds its own way.
	case Mode::Approach: if (const auto enemy = MovementService::Walk(state, now)) CombatService::Strike(state, *enemy, false, now); break;
	case Mode::Fight:   CombatService::Fight(context, state, now); break;
	case Mode::Idle:    break;
	}
}

bool Playing() { return g_playing.load(); }
bool SkillListOpen() { return g_skillList.load(); }
bool SettingsOpen() { return SettingsMenu::IsOpen(); }
Lifecycle State() {
	std::lock_guard lock(g_mutex);
	return g_state;
}
void Post(Command command) { g_requests.Post(command); }
void PostInPlay(Command command) { g_requests.PostInPlay(command); }

void CancelAfterFault() noexcept {
	const bool moving = MovementService::CurrentMode() != Mode::Idle || g_stepping;
	MovementService::CancelAfterFault(moving && g_playing.load());
	ActWatch::Reset();
	g_requests.Clear();
	g_press = nullptr;
	g_sort = g_fill = false;
	g_swapAsked = 0;
	g_stepping = false;
	TargetService::Reset();
	JumpService::Reset();
	CombatService::Clear();
}

void Unregister() {
	ActWatch::Reset();
	MovementService::End("unregister", false);
	g_press = nullptr;
	g_sort = false;
	g_fill = false;
	g_swapAsked = 0;
	if (g_context && g_lifecycle) for (const auto handle : g_listeners) (void)g_lifecycle->unregisterGameplayEventListener(g_context, handle);
	if (g_context && g_input) for (const auto handle : g_actions) (void)InputActions::Unregister(g_input, g_context, handle);
	g_listeners.clear();
	g_actions.clear();
	{ std::lock_guard lock(g_mutex); g_state = {}; }
	g_context = nullptr;
	g_lifecycle = nullptr;
	g_input = nullptr;
	g_requests.Clear();
	TypingGuard::Reset();
	TargetService::Reset();
	CombatService::Reset();
	JumpService::Reset();
	MovementService::Reset();
	LevelMemory::Reset();
	TeleportProbe::Reset();
	SettingsMenu::Reset();
	KeyboardConsole::Reset();
	g_revision = 0;
	g_stepping = false;
	g_playing = g_skillList = false;
}
}
