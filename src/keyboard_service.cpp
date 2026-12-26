#include "keyboard_service.h"

#include "async_log.h"
#include "auto_walk.h"
#include "combat_service.h"
#include "direction_frame.h"
#include "game_text_reader.h"
#include "ground_items.h"
#include "hand_notice.h"
#include "input_actions.h"
#include "input_direction.h"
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
#include "radar_ui.h"
#include "screen_reader.h"
#include "settings_menu.h"
#include "speech_strings.h"
#include "target_service.h"
#include "teleport_probe.h"
#include "wall_slide_service.h"

#include <D2RLPlugin/context.h>
#include <D2RLPlugin/input.h>
#include <D2RLPlugin/lifecycle_events.h>

#include <windows.h>
#include <atomic>
#include <cmath>
#include <mutex>
#include <vector>

namespace D2RAccess::KeyboardService {
namespace {
using Kind = D2RL::Lifecycle::GameplayEventKind;
using NativeActions::Hand;
using MovementService::Mode;
using MovementService::Picks;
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
std::atomic<Command> g_command{Command::None};
// A command typed in the console waits here until the console is closed and
// the game is in play again: the console itself is not play.
std::atomic<Command> g_deferred{Command::None};
// A key that presses a button of the open menu, by the button's name in the layout.
std::atomic<const char*> g_press{nullptr};
std::atomic<bool> g_sort{false}, g_fill{false};
// A swap that was asked for: when, and the set that was in use. 0 when none is waited for.
uint64_t g_swapAsked = 0;
bool g_swapFrom = false;
constexpr const char* RepairAllButton = "button_repair_all";
constexpr const char* RepairButton = "button_repair";
constexpr const char* TransmuteButton = "convert";
// The fighting keys, left hand then right: the key while it is held (its
// virtual-key code, 0 when up) and whether it went down since the last update.
std::atomic<uint32_t> g_held[2]{};
std::atomic<bool> g_pressed[2]{};
// Whether the game was in play at the last update. Out of play the keys that
// act on the world are left to the game, so A still opens the character screen
// from a menu and Tab is the game's own there.
std::atomic<bool> g_playing{false};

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
		MovementService::Order(state, world, aim, now);
		return;
	}
	// No step that way at all: a marker left beside the character is one of
	// the things that does it, and no order is given here for the game to refuse.
	// The bump's own contact test keeps a creature in the way silent: only terrain thuds.
	g_pushing = heading;
	Push(heading);
	if (now >= g_nextBeside) {
		g_nextBeside = now + MovementService::StuckMs;
		MovementService::TakeOffMarkers(state, world, true);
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

auto __cdecl OnAction(const D2RL::PluginContext*, const D2RL::Input::ActionEvent* event, void* userData) noexcept
	-> D2RL::Input::ActionResult {
	if (!D2RL::Input::HasActionEventField(event, D2RL::Input::ActionEventRequiredSize)) return D2RL::Input::ActionResult::Ignored;
	auto command = static_cast<Command>(reinterpret_cast<uintptr_t>(userData));
	const bool pressed = event->kind == D2RL::Input::ActionEventKind::Pressed;
	// While a cinematic plays every key is the game's (hold to skip); the mod's come back when it
	// ends (the user, 2026-11-01). A hand let go meanwhile is still let go.
	if (PanelState::MoviePlaying()) {
		if (!pressed && (command == Command::Attack || command == Command::Cast)) g_held[command == Command::Attack ? 0 : 1] = 0;
		return D2RL::Input::ActionResult::Ignored;
	}
	// Space changes a switch of the settings list and is the game's otherwise.
	if ((command == Command::SettingsChange || command == Command::SettingsBack || command == Command::SettingsLower)
		&& !SettingsMenu::IsOpen()) return D2RL::Input::ActionResult::Ignored;
	// With the keyboard's cursor on a box of text the keys that type are the
	// box's: a letter alone or with Shift, and the keys that move in the text.
	if (KeyboardMenu::Typing() && !SettingsMenu::IsOpen()
		&& (event->binding.modifier == D2RL::Input::Modifier::None || event->binding.modifier == D2RL::Input::Modifier::Shift)) {
		if (!pressed && (command == Command::Attack || command == Command::Cast)) g_held[command == Command::Attack ? 0 : 1] = 0;
		return D2RL::Input::ActionResult::Ignored;
	}
	// In a menu the keys are the menu's: a click, a tab, a button (keyboard_menu.h).
	if (!g_playing.load() && !SettingsMenu::IsOpen() && KeyboardMenu::Active()) {
		using KeyboardMenu::Act;
		if (command == Command::Attack || command == Command::Cast) {
			const size_t hand = command == Command::Attack ? 0 : 1;
			// A held key repeats its press; only the first one is a click. W is
			// kept from the game and does nothing here: the game's W swaps weapons.
			if (pressed && g_held[hand].exchange(static_cast<uint32_t>(event->binding.key)) == 0 && hand == 0)
				KeyboardMenu::Deliver(Act::ClickLeft);
			if (!pressed) g_held[hand] = 0;
			return pressed ? D2RL::Input::ActionResult::Handled : D2RL::Input::ActionResult::Ignored;
		}
		// D is the right click in a menu, as it is the hand that uses a thing in play.
		if (command == Command::Interact) command = Command::ClickRight;
		const char* button = command == Command::Retreat ? RepairAllButton : command == Command::Repair ? RepairButton
			: command == Command::Transmute ? TransmuteButton : nullptr;
		const bool menuKey = button || command == Command::ClickLeft || command == Command::ClickRight
			|| command == Command::ReadPrevious || command == Command::ReadNext || command == Command::Repeat || command == Command::Stop
			|| command == Command::ReadDetail || command == Command::StashPagePrevious || command == Command::StashPageNext
			|| ((command == Command::TargetNext || command == Command::TargetPrevious) && KeyboardMenu::TabList());
		if (menuKey || command == Command::Sort || command == Command::FillBelt) {
			if (!pressed) return D2RL::Input::ActionResult::Ignored;
			if (command == Command::Sort) g_sort = true;
			else if (command == Command::FillBelt) g_fill = true;
			else if (button) g_press = button;
			else KeyboardMenu::Deliver(command == Command::ClickLeft ? Act::ClickLeft : command == Command::ClickRight ? Act::ClickRight
				: command == Command::ReadPrevious ? Act::TabPrevious : command == Command::ReadNext ? Act::TabNext
				: command == Command::ReadDetail ? Act::Detail
				: command == Command::StashPagePrevious ? Act::PagePrevious : command == Command::StashPageNext ? Act::PageNext
				: command == Command::TargetNext ? Act::ListNext : command == Command::TargetPrevious ? Act::ListPrevious
				: command == Command::Repeat ? Act::MenuPrevious : Act::MenuNext);
			return D2RL::Input::ActionResult::Handled;
		}
	}
	// Alt+Page keys are the stash's in a menu (above), the game's elsewhere.
	if (command == Command::StashPagePrevious || command == Command::StashPageNext) return D2RL::Input::ActionResult::Ignored;
	// Ctrl+Shift+Page keys are the menu's page jump, seen directly (keyboard_menu.cpp); the loader's one-modifier reads stay silent.
	if ((command == Command::ReadFirst || command == Command::ReadLast || command == Command::CompareItem || command == Command::CompareEquipped)
		&& KeyboardMenu::Active() && !g_playing.load() && (GetAsyncKeyState(VK_CONTROL) & 0x8000) && (GetAsyncKeyState(VK_SHIFT) & 0x8000))
		return D2RL::Input::ActionResult::Handled;
	// Shift+A is the equip click in a menu (above); in play it attacks in place.
	if (command == Command::ClickLeft && event->binding.modifier == D2RL::Input::Modifier::Shift) command = Command::Attack;
	// Other modified clicks and the cube's key are the game's keys out of a menu.
	if (command == Command::ClickLeft || command == Command::ClickRight || command == Command::Transmute || command == Command::Sort
		|| command == Command::FillBelt || command == Command::Repair)
		return D2RL::Input::ActionResult::Ignored;
	// A letter typed into a line of chat is the chat's.
	if ((command == Command::Swap || command == Command::LeftSkill || command == Command::ItemNext || command == Command::ItemPrevious
		|| command == Command::NpcNext || command == Command::NpcPrevious || command == Command::ObjectNext
		|| command == Command::ObjectPrevious) && NativeSkillNavigation::TextEditing().value_or(false))
		return D2RL::Input::ActionResult::Ignored;
	const bool reading = command == Command::Swap || command == Command::LeftSkill
		|| command == Command::ReadPrevious || command == Command::ReadNext || command == Command::ReadFirst
		|| command == Command::ReadLast || command == Command::CompareItem || command == Command::CompareEquipped
		|| command == Command::Repeat || command == Command::Settings || command == Command::SettingsChange || command == Command::SettingsBack
		|| command == Command::SettingsLower;
	if (!reading && !g_playing.load()) {
		// A release still has to end a hold begun in play.
		if (!pressed && (command == Command::Attack || command == Command::Cast)) g_held[command == Command::Attack ? 0 : 1] = 0;
		return D2RL::Input::ActionResult::Ignored;
	}
	if (command == Command::Attack || command == Command::Cast) {
		const size_t hand = command == Command::Attack ? 0 : 1;
		// A held key repeats its press; only the first one begins a fight.
		if (pressed && g_held[hand].exchange(static_cast<uint32_t>(event->binding.key)) == 0) g_pressed[hand] = true;
		if (!pressed) g_held[hand] = 0;
		return pressed ? D2RL::Input::ActionResult::Handled : D2RL::Input::ActionResult::Ignored;
	}
	if (!pressed) return D2RL::Input::ActionResult::Ignored;
	g_command = command;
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

// A key the game did not report released: the window lost focus, or a menu
// took the keyboard. The key itself says whether it is still down.
void ReleaseLostHolds() {
	for (auto& held : g_held) {
		const uint32_t key = held.load();
		if (key && !Down(static_cast<int>(key))) held = 0;
	}
}
}

bool Register(const D2RL::PluginContext* context, bool nativeHooks) {
	if (!context) return false;
	g_context = context;
	LevelMemory::Register(context);
	MovementService::Register(context);
	CombatService::Register(context);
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
		using D2RL::Input::Key;
		using D2RL::Input::Modifier;
		struct Entry { const char* id; const char* label; Key key; Modifier modifier; Command command; };
		size_t registered = 0, offered = 0;
		for (const Entry& entry : {
			Entry{"keyboard-attack", "Fight with the left skill (hold)", Key::A, Modifier::None, Command::Attack},
			Entry{"keyboard-cast", "Fight with the right skill (hold)", Key::W, Modifier::None, Command::Cast},
			Entry{"keyboard-target-next", "Next monster", Key::Tab, Modifier::None, Command::TargetNext},
			Entry{"keyboard-target-previous", "Previous monster", Key::Tab, Modifier::Shift, Command::TargetPrevious},
			Entry{"keyboard-item-next", "Next dropped item on screen, as the target", Key::Period, Modifier::None, Command::ItemNext},
			Entry{"keyboard-item-previous", "Previous dropped item on screen, as the target", Key::Comma, Modifier::None, Command::ItemPrevious},
			Entry{"keyboard-object-next", "Next object on screen, as the target", Key::Period, Modifier::Shift, Command::ObjectNext},
			Entry{"keyboard-object-previous", "Previous object on screen, as the target", Key::Comma, Modifier::Shift, Command::ObjectPrevious},
			Entry{"keyboard-npc-next", "Next NPC on screen, as the target", Key::RightBracket, Modifier::None, Command::NpcNext},
			Entry{"keyboard-npc-previous", "Previous NPC on screen, as the target", Key::LeftBracket, Modifier::None, Command::NpcPrevious},
			Entry{"keyboard-use", "Act on the target, or use the nearest thing; in a menu, right click", Key::D, Modifier::None, Command::Interact},
			Entry{"keyboard-walk", "Walk to the target", Key::Home, Modifier::Shift, Command::WalkToTarget},
			Entry{"keyboard-explore", "Walk to unexplored ground", Key::H, Modifier::None, Command::Explore},
			Entry{"keyboard-retreat", "Retreat to the way you came in; in a menu, repair all", Key::R, Modifier::Control, Command::Retreat},
			Entry{"keyboard-stop", "Stop walking or fighting; else let go of the target", Key::End, Modifier::None, Command::Stop},
			Entry{"keyboard-room", "Say the ways out of this room", Key::Y, Modifier::Control, Command::RoomLayout},
			Entry{"keyboard-area-description", "Describe the area you are in", Key::Y, Modifier::Shift, Command::AreaDescription},
			Entry{"keyboard-companions", "The next companion: summons, mercenary, party", Key::Z, Modifier::Shift, Command::Companions},
			Entry{"keyboard-read-previous", "Read: previous", Key::PageUp, Modifier::None, Command::ReadPrevious},
			Entry{"keyboard-read-next", "Read: next", Key::PageDown, Modifier::None, Command::ReadNext},
			Entry{"keyboard-read-first", "Read: previous category, or first", Key::PageUp, Modifier::Control, Command::ReadFirst},
			Entry{"keyboard-read-last", "Read: next category, or last", Key::PageDown, Modifier::Control, Command::ReadLast},
			Entry{"keyboard-compare-item", "Compare: the item in full", Key::PageUp, Modifier::Shift, Command::CompareItem},
			Entry{"keyboard-compare-equipped", "Compare: the item equipped", Key::PageDown, Modifier::Shift, Command::CompareEquipped},
			Entry{"keyboard-stash-page-previous", "Menu: shared stash, previous page", Key::PageUp, Modifier::Alt, Command::StashPagePrevious},
			Entry{"keyboard-stash-page-next", "Menu: shared stash, next page", Key::PageDown, Modifier::Alt, Command::StashPageNext},
			Entry{"keyboard-repeat", "Say it again", Key::Home, Modifier::None, Command::Repeat},
			Entry{"keyboard-read-detail", "Menu: read the description", Key::J, Modifier::None, Command::ReadDetail},
			Entry{"keyboard-swap", "Swap weapons", Key::Y, Modifier::None, Command::Swap},
			Entry{"keyboard-left-skill", "Choose the skill of the left hand", Key::S, Modifier::Shift, Command::LeftSkill},
			Entry{"keyboard-settings", "Open or close the settings list", Key::S, Modifier::Control, Command::Settings},
			Entry{"keyboard-settings-change", "Open the group or change the setting (settings list open)", Key::Space, Modifier::None, Command::SettingsChange},
			Entry{"keyboard-settings-back", "Back to the groups (settings list open)", Key::Backspace, Modifier::None, Command::SettingsBack},
			Entry{"keyboard-settings-lower", "Lower the setting (settings list open)", Key::Space, Modifier::Shift, Command::SettingsLower},
			Entry{"keyboard-click-shift", "Shift+A: attack in place in play; left click with Shift (equip) in a menu", Key::A, Modifier::Shift, Command::ClickLeft},
			Entry{"keyboard-click-control", "Menu: left click with Ctrl (sell, move, drop)", Key::A, Modifier::Control, Command::ClickLeft},
			Entry{"keyboard-click-alt", "Menu: left click with Alt", Key::A, Modifier::Alt, Command::ClickLeft},
			Entry{"keyboard-right-click-shift", "Menu: right click with Shift", Key::D, Modifier::Shift, Command::ClickRight},
			Entry{"keyboard-right-click-control", "Menu: right click with Ctrl", Key::D, Modifier::Control, Command::ClickRight},
			Entry{"keyboard-right-click-alt", "Menu: right click with Alt", Key::D, Modifier::Alt, Command::ClickRight},
			Entry{"keyboard-transmute", "Menu: transmute (Horadric Cube)", Key::T, Modifier::Alt, Command::Transmute},
			Entry{"keyboard-sort", "Menu: sort the items", Key::S, Modifier::Alt, Command::Sort},
			Entry{"keyboard-fill-belt", "Menu: fill the belt from the inventory", Key::F, Modifier::Alt, Command::FillBelt},
			Entry{"keyboard-repair", "Menu: repair", Key::R, Modifier::Shift, Command::Repair}}) {
			const D2RL::Input::ActionRegistration action{.structSize = D2RL::Input::ActionRegistrationSize,
				.logicalId = entry.id, .displayName = entry.label, .category = "Accessibility",
				.defaultPrimary = {entry.key, entry.modifier}, .callback = OnAction,
				.userData = reinterpret_cast<void*>(static_cast<uintptr_t>(entry.command))};
			D2RL::Input::ActionHandle handle = D2RL::Input::InvalidHandle;
			const auto result = InputActions::Register(g_input, context, &action, &handle);
			++offered;
			if (result != D2RL::Input::Result::Success) {
				AsyncLog::WarnF(context, "[keyboard] %s was refused by the loader: result %u", entry.id, static_cast<unsigned>(result));
				continue;
			}
			++registered;
			g_actions.push_back(handle);
			// The key the loader really gave it: a saved or a clashing binding shows here.
			D2RL::Input::Binding bound{};
			if (g_input->getBinding && g_input->getBinding(context, handle, D2RL::Input::BindingSlot::Primary, &bound) == D2RL::Input::Result::Success
				&& (bound.key != entry.key || bound.modifier != entry.modifier))
				AsyncLog::WarnF(context, "[keyboard] %s is bound to key 0x%X modifier %u, not its default 0x%X modifier %u", entry.id,
					static_cast<unsigned>(bound.key), static_cast<unsigned>(bound.modifier),
					static_cast<unsigned>(entry.key), static_cast<unsigned>(entry.modifier));
		}
		AsyncLog::InfoF(context, "[keyboard] %zu of %zu keys registered; actions=%u.", registered, offered, NativeActions::Available() ? 1u : 0u);
	}
	KeyboardConsole::Register(context);
	return true;
}

void Tick(const D2RL::PluginContext* context) {
	if (!g_context) return;
	auto command = g_command.exchange(Command::None);
	const uint64_t now = GetTickCount64();
	InputActions::Tick(context, now);
	const Lifecycle state = State();
	const bool inPlay = state.ready && RadarUi::InPlay();
	g_playing = inPlay;
	HandNotice::Watch(context, state.session, inPlay, now);
	if (const char* button = g_press.exchange(nullptr); button && !KeyboardMenu::Press(context, button))
		ScreenReader::Speak(Strings::Current().unavailable, true);
	if (g_sort.exchange(false) && !KeyboardMenu::Sort(context)) ScreenReader::Speak(Strings::Current().unavailable, true);
	if (g_fill.exchange(false) && !KeyboardMenu::FillBelt(context)) ScreenReader::Speak(Strings::Current().unavailable, true);
	if (inPlay && command == Command::None) command = g_deferred.exchange(Command::None);
	if (const Command pad = SettingsMenu::PadCommand(inPlay); command == Command::None) command = pad;
	if (SettingsMenu::Handle(command, now)) command = Command::None;
	if (command == Command::LootFilter) {
		const bool on = !GroundItems::LootFilter::Active();
		GroundItems::LootFilter::SetActive(on);
		AsyncLog::InfoF(context, "[items] loot filter %s (LB)", on ? "on" : "off");
		ScreenReader::Speak(on ? Strings::Current().lootFilterOn : Strings::Current().lootFilterOff, true);
	}
	if (command == Command::Swap && state.ready) Swap(context, now);
	SwapAnswer(context, now);
	if (command == Command::LeftSkill && !(state.ready && KeyboardMenu::LeftSkillList(context)))
		ScreenReader::Speak(Strings::Current().unavailable, true);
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
	ReleaseLostHolds();
	const bool attack = g_pressed[0].exchange(false), cast = g_pressed[1].exchange(false);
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

	// The arrows walk while held, and end whatever else was walking. While a
	// line of chat is being typed they are the text cursor's.
	const bool typing = NativeSkillNavigation::TextEditing().value_or(false);
	if (const Position heading = typing ? Position{} : Heading(); heading.x != 0 || heading.y != 0) {
		if (NativeActions::Available()) {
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
	case Command::Interact:       MovementService::BeginUse(state); break;
	case Command::TargetNext:     CombatService::StepTarget(state, 1); break;
	case Command::TargetPrevious: CombatService::StepTarget(state, -1); break;
	case Command::ItemNext:       MovementService::StepPick(state, 1, MovementService::ItemsApart() ? Picks::Items : Picks::Everything); break;
	case Command::ItemPrevious:   MovementService::StepPick(state, -1, MovementService::ItemsApart() ? Picks::Items : Picks::Everything); break;
	case Command::ObjectNext:     MovementService::StepPick(state, 1, Picks::Objects); break;
	case Command::ObjectPrevious: MovementService::StepPick(state, -1, Picks::Objects); break;
	case Command::NpcNext:        MovementService::StepPick(state, 1, Picks::Npcs); break;
	case Command::NpcPrevious:    MovementService::StepPick(state, -1, Picks::Npcs); break;
	case Command::WalkToTarget:   MovementService::BeginWalk(state); break;
	case Command::Explore:        MovementService::BeginExplore(state); break;
	case Command::Retreat:        MovementService::BeginRetreat(state); break;
	case Command::Stop: {
		// With nothing under way it lets go of the target.
		const bool idle = MovementService::CurrentMode() == Mode::Idle && !g_stepping && TargetService::Held().Get();
		MovementService::End("stop key", true);
		if (idle) TargetService::Clear("stop key");
		ScreenReader::Speak(idle ? Strings::Current().targetCleared : Strings::Current().walkStopped, true);
		break;
	}
	default: break;
	}

	if (MovementService::CurrentMode() == Mode::Fight && !g_held[CombatService::FightingHand() == Hand::Left ? 0 : 1].load()) CombatService::Release();
	MovementService::WalkOn(state, now);
	if (!MovementService::Due(now)) return;
	switch (MovementService::CurrentMode()) {
	case Mode::Walk:
	case Mode::Interact:
	case Mode::Explore:
	case Mode::Retreat: MovementService::Walk(state, now); break;
	case Mode::Fight:   CombatService::Fight(context, state, now); break;
	case Mode::Idle:    break;
	}
}

bool Playing() { return g_playing.load(); }
bool SettingsOpen() { return SettingsMenu::IsOpen(); }
Lifecycle State() {
	std::lock_guard lock(g_mutex);
	return g_state;
}
void Post(Command command) { g_command = command; }
void PostInPlay(Command command) { g_deferred = command; }

void CancelAfterFault() noexcept {
	const bool moving = MovementService::CurrentMode() != Mode::Idle || g_stepping;
	MovementService::CancelAfterFault(moving && g_playing.load());
	g_command = Command::None;
	g_deferred = Command::None;
	g_press = nullptr;
	g_sort = g_fill = false;
	g_swapAsked = 0;
	for (auto& held : g_held) held = 0;
	for (auto& pressed : g_pressed) pressed = false;
	g_stepping = false;
	TargetService::Reset();
	CombatService::Clear();
}

void Unregister() {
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
	g_command = Command::None;
	g_deferred = Command::None;
	for (auto& held : g_held) held = 0;
	for (auto& pressed : g_pressed) pressed = false;
	TargetService::Reset();
	CombatService::Reset();
	MovementService::Reset();
	LevelMemory::Reset();
	TeleportProbe::Reset();
	SettingsMenu::Reset();
	KeyboardConsole::Reset();
	g_revision = 0;
	g_stepping = false;
	g_playing = false;
}
}
