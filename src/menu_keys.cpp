#include "menu_keys.h"

#include "async_log.h"
#include "dialog_answer.h"
#include "escape_key.h"
#include "game_window.h"
#include "key_bindings.h"
#include "key_repeat.h"
#include "keyboard_service.h"
#include "native_text_box.h"
#include "press_gate.h"
#include "seen_press.h"
#include "update_count.h"

#include <windows.h>
#include <atomic>
#include <iterator>
#include <mutex>
#include <utility>
#include <vector>

namespace D2RAccess::MenuKeys {
namespace {
using GridJump::Direction;
using KeyboardMenu::Act;

// Windows' keyboard settings are asked again this often, so a change made with the game open counts.
constexpr uint64_t RepeatSettingsMs = 2000;

// `owed`: a step asked for while the wheel was turning, made as soon as it stops.
struct Arrow { int key; Direction direction; InputDirection::StickPush push; KeyRepeat::Press press{}; bool owed = false, owedHeld = false; };
Arrow g_arrows[] = {
	{VK_LEFT, Direction::Left, InputDirection::StickPush::Left}, {VK_RIGHT, Direction::Right, InputDirection::StickPush::Right},
	{VK_UP, Direction::Up, InputDirection::StickPush::Up}, {VK_DOWN, Direction::Down, InputDirection::StickPush::Down},
};
// The keys of the menu, watched directly beside the loader's delivery of them,
// and what may be held with each for it still to be the menu's key.
enum class With { Nothing, Shift, Control, ClickModifiers };
struct Watched { int key; Act act; With with; bool down = false, waiting = false, logged = false; SeenPress seen{}; ClickModifiers::Keys held{}; };
Watched g_watched[] = {
	{'A', Act::ClickLeft, With::ClickModifiers}, {'D', Act::ClickRight, With::ClickModifiers}, {VK_PRIOR, Act::TabPrevious, With::Nothing},
	{VK_NEXT, Act::TabNext, With::Nothing}, {VK_HOME, Act::MenuPrevious, With::Nothing}, {VK_END, Act::MenuNext, With::Nothing},
	{VK_OEM_5, Act::SayAgain, With::Nothing}, {'J', Act::Detail, With::Nothing}, {VK_DELETE, Act::DeleteRow, With::Nothing},
	{VK_OEM_COMMA, Act::Detail, With::Nothing}, // Shift too
	{VK_TAB, Act::ListNext, With::Shift}, // with Shift held, ListPrevious
	{'U', Act::Usable, With::Shift},      // with Shift held, UsablePrevious
	{VK_TAB, Act::PanelNext, With::Control},
};
constexpr const char* ActNames[Acts] = {"left click", "right click", "previous tab", "next tab", "previous menu", "next menu",
	"say again", "description", "previous page", "next page", "ten pages back", "ten pages forward", "delete row",
	"previous on the list", "next on the list", "next usable place", "previous usable place", "previous panel", "next panel"};
std::atomic<uint64_t> g_delivered[Acts]{};
std::atomic<uint32_t> g_pending{0};
PressGate::Presses g_clicks; // by act
std::atomic<ClickModifiers::Keys> g_pressedWith[Acts]{};

// Ctrl+Shift+PageUp, PageDown and Tab: the loader's bindings hold one modifier, so these are seen here.
struct PageJump { int key; Act act; bool down = false; };
PageJump g_jumps[] = {{VK_PRIOR, Act::PageBack}, {VK_NEXT, Act::PageForward}, {VK_TAB, Act::PanelPrevious}};

std::atomic<bool> g_typing{false}; // a box of text is typed in, which has the keys that type
std::atomic<unsigned> g_leaveBox{0}; // Enter or Escape pressed in it, for the next tick
std::atomic<uint32_t> g_typed{0}, g_pasted{0};
std::atomic<TextField::CaretKey> g_caretKey{TextField::CaretKey::None};
std::atomic<bool> g_tabWalks{false};
std::atomic<uintptr_t> g_typedBox{0}; // the box the cursor types in, 0 for one the game chose
std::mutex g_heldLock;
std::vector<MSG> g_held;              // what waits for that box to have the focus again
constexpr size_t MaxHeld = 64;
std::atomic<bool> g_listEscape{false}, g_shutList{false}; // the list of skills is open; Escape pressed over it
EscapeKey::Keeper g_escape; // the hook's thread only
std::atomic<bool> g_keepAnswer{false}, g_answer{false}; // Enter is the cursor's, over a dialog; Enter pressed over it
DialogAnswer::Keeper g_enter; // the hook's thread only
std::atomic<bool> g_leftEnter{false}; // Enter pressed and left to the game, for the log
std::atomic<bool> g_keepListKeys{false};
std::atomic<bool> g_keepLetters{false}, g_keepRepeats{false}, g_keepBoxMoves{false};
std::atomic<bool> g_keepArrows{false}, g_keepSideways{false}; // up and down; left and right
std::atomic<bool> g_keepOrderKeys{false}, g_keepEnds{false};
std::atomic<bool> g_noticeKeys{false};
std::atomic<WPARAM> g_noticeAction{0};
// Arrows the game's window was told of, by their bit in g_arrows: a press that comes and goes
// inside one update is seen here, as polling does not (the key list takes 50 ms to read).
std::atomic<uint32_t> g_arrowTaps{0};
std::atomic<bool> g_otherKey{false};
// Ctrl+S `menu-arrow-repeat`: whether a held arrow walks on (a tester with cerebral palsy, 2026-11-17).
std::atomic<bool> g_arrowRepeat{true};
// Ctrl+S `menu-arrow-guard`, off: a bounced arrow and a neighbouring arrow brushed do nothing (key_repeat.h).
std::atomic<bool> g_arrowGuard{false};
KeyRepeat::Timing g_repeat;
std::atomic<uint64_t> g_repeatRead{0};
HHOOK g_letterHook = nullptr;
bool g_letterTried = false;
const D2RL::PluginContext* g_letterContext = nullptr;

// Whether a key that types waits, because the box typed in is without the focus or others wait before it.
bool Hold(const MSG& message) {
	const uintptr_t box = g_typing ? g_typedBox.load() : 0;
	if (!box) return false;
	const std::scoped_lock lock(g_heldLock);
	if (g_held.empty() && NativeTextBox::HasKeys(box)) return false;
	if (g_held.size() < MaxHeld) g_held.push_back(message);
	return true;
}

// What types in a box or changes it. The characters themselves are never logged: a password is typed here too.
void FeedBox(MSG& message) {
	const WPARAM key = message.wParam;
	const bool repeat = (message.lParam & (1 << 30)) != 0;
	if (message.message == WM_CHAR && key >= 0x20 && key != 0x7F) {
		if (g_keepLetters || (g_keepRepeats && repeat) || Hold(message)) message.message = WM_NULL;
		else if (g_typing) ++g_typed;
		return;
	}
	if (message.message != WM_KEYDOWN && message.message != WM_KEYUP) return;
	const bool control = GameWindow::KeyDownInMessage(VK_CONTROL);
	if (key == 'V' && control && message.message == WM_KEYDOWN && !repeat) ++g_pasted;
	const bool edits = key == VK_BACK || key == VK_DELETE || (control && (key == 'A' || key == 'C' || key == 'V' || key == 'X'));
	// A paste is not kept for later: the Ctrl key would be up by then. It is said that nothing came of it.
	const bool astray = edits && message.message == WM_KEYDOWN && (control ? g_typing && g_typedBox && !NativeTextBox::HasKeys(g_typedBox) : Hold(message));
	if ((g_keepLetters && edits) || astray || (g_keepBoxMoves && (key == VK_UP || key == VK_DOWN || key == VK_TAB))) message.message = WM_NULL;
	else if (message.message == WM_KEYDOWN && (key == VK_BACK || key == VK_DELETE)) g_caretKey = TextField::CaretKey::Takes;
	else if (message.message == WM_KEYDOWN && (key == VK_LEFT || key == VK_RIGHT || key == VK_HOME || key == VK_END)) g_caretKey = TextField::CaretKey::Moves;
}

void NoteKey(WPARAM key) {
	switch (key) {
	case 'A': case VK_RETURN: return; // the two that press
	// Alone they do nothing in a menu, and Control is how a player hushes the screen reader.
	case VK_SHIFT: case VK_CONTROL: case VK_MENU: return;
	default: g_otherKey = true; return;
	}
}

// Marks a key message of our own: Windows leaves these bits of it unused.
constexpr LPARAM OwnKey = 0x5 << 25;

LRESULT CALLBACK OnMessage(int code, WPARAM wParam, LPARAM lParam) {
	if (auto* message = reinterpret_cast<MSG*>(lParam); code == HC_ACTION && (message->message == WM_KEYDOWN || message->message == WM_KEYUP)
		&& (message->lParam & (0xF << 25)) == OwnKey) {
		if (wParam == PM_REMOVE) message->lParam &= ~OwnKey;
		return CallNextHookEx(nullptr, code, wParam, lParam);
	}
	// First, before anything below keeps the message from the game.
	if (code == HC_ACTION && wParam == PM_REMOVE) {
		const auto* message = reinterpret_cast<const MSG*>(lParam);
		if ((message->message == WM_KEYDOWN || message->message == WM_SYSKEYDOWN) && !(message->lParam & (1 << 30)))
			NoteKey(message->wParam);
	}
	// A key let go and pressed again within one update is seen up only here.
	if (code == HC_ACTION && wParam == PM_REMOVE) {
		const auto* message = reinterpret_cast<const MSG*>(lParam);
		if (message->message == WM_KEYUP && message->wParam == 'A') MenuKeys::CameUp(Act::ClickLeft);
		if (message->message == WM_KEYUP && message->wParam == 'D') MenuKeys::CameUp(Act::ClickRight);
	}
	if (code == HC_ACTION && wParam == PM_REMOVE) {
		auto* message = reinterpret_cast<MSG*>(lParam);
		if (message->message == WM_KEYDOWN && !(message->lParam & (1 << 30)))
			for (size_t i = 0; i < std::size(g_arrows); ++i)
				if (static_cast<WPARAM>(g_arrows[i].key) == message->wParam) g_arrowTaps |= 1u << i;
		if (g_noticeKeys && (message->message == WM_KEYDOWN || message->message == WM_KEYUP)) {
			const auto key = message->wParam;
			// A quick tap can fall between polls. Deliver coalesces it with the loader's click.
			if (key == 'A' && message->message == WM_KEYDOWN && !(message->lParam & (1 << 30)))
				MenuKeys::Deliver(Act::ClickLeft);
			if (key == VK_RETURN || key == VK_ESCAPE) {
				if (message->message == WM_KEYDOWN && !(message->lParam & (1 << 30))) g_noticeAction = key;
				message->message = WM_NULL;
			} else if (key == VK_DELETE || (key >= VK_LEFT && key <= VK_DOWN)) message->message = WM_NULL;
		}
	}
	if (code == HC_ACTION && wParam == PM_REMOVE) {
		auto* message = reinterpret_cast<MSG*>(lParam);
		if (message->wParam == VK_ESCAPE && (message->message == WM_KEYDOWN || message->message == WM_KEYUP)) {
			const auto verdict = g_escape.Feed(g_listEscape && !g_typing, message->message == WM_KEYDOWN, (message->lParam & (1 << 30)) != 0);
			if (verdict.shut) g_shutList = true;
			if (verdict.keep) message->message = WM_NULL;
		}
		if (message->wParam == VK_RETURN && (message->message == WM_KEYDOWN || message->message == WM_KEYUP)) {
			// Typed in a box it leaves the box, and its coming up is kept too: over a dialog the game must hear none of it.
			const bool typing = g_typing;
			const auto verdict = g_enter.Feed(g_keepAnswer || typing, message->message == WM_KEYDOWN, (message->lParam & (1 << 30)) != 0);
			// Over a box the cursor never answers; the settings list opened over one does.
			if (verdict.pressed) {
				if (g_keepAnswer) g_answer = true;
				else g_leaveBox = VK_RETURN;
			}
			if (verdict.left) g_leftEnter = true;
			if (verdict.keep) message->message = WM_NULL;
		}
		if (g_keepListKeys && (message->message == WM_KEYDOWN || message->message == WM_KEYUP) && (message->wParam == VK_SPACE
			|| message->wParam == VK_BACK || message->wParam == VK_PRIOR || message->wParam == VK_NEXT)) message->message = WM_NULL;
	}
	// Enter and Escape leave a box being typed in, and only that: the game would create the
	// character or go back a screen.
	if (code == HC_ACTION && wParam == PM_REMOVE && g_typing.load()) {
		auto* message = reinterpret_cast<MSG*>(lParam);
		if ((message->message == WM_KEYDOWN || message->message == WM_KEYUP)
			&& (message->wParam == VK_RETURN || message->wParam == VK_ESCAPE)) {
			if (message->message == WM_KEYDOWN && !(message->lParam & (1 << 30))) g_leaveBox = static_cast<unsigned>(message->wParam);
			message->message = WM_NULL;
		}
	}
	if (code == HC_ACTION && wParam == PM_REMOVE) FeedBox(*reinterpret_cast<MSG*>(lParam));
	if (code == HC_ACTION && wParam == PM_REMOVE) {
		auto* message = reinterpret_cast<MSG*>(lParam);
		if ((message->message == WM_KEYDOWN || message->message == WM_KEYUP)
			&& ((g_keepArrows && (message->wParam == VK_UP || message->wParam == VK_DOWN))
				|| (g_keepSideways && (message->wParam == VK_LEFT || message->wParam == VK_RIGHT))))
			message->message = WM_NULL;
	}
	if (code == HC_ACTION && wParam == PM_REMOVE && g_keepOrderKeys.load()) {
		auto* message = reinterpret_cast<MSG*>(lParam);
		// Alt+Tab comes as a system key, and is not touched.
		if (const auto key = message->wParam; (message->message == WM_KEYDOWN || message->message == WM_KEYUP)
			&& ((key >= VK_LEFT && key <= VK_DOWN) || key == VK_HOME || key == VK_END || key == VK_TAB))
			message->message = WM_NULL;
	}
	if (code == HC_ACTION && wParam == PM_REMOVE && g_keepEnds.load()) {
		auto* message = reinterpret_cast<MSG*>(lParam);
		if ((message->message == WM_KEYDOWN || message->message == WM_KEYUP) && (message->wParam == VK_HOME || message->wParam == VK_END))
			message->message = WM_NULL;
	}
	return CallNextHookEx(nullptr, code, wParam, lParam);
}

}

bool Down(int key) { return GameWindow::KeyDown(key); }
bool WentDown(bool arrowsOnly) {
	static struct { int key; bool arrow; bool down = false; } keys[] = {{VK_UP, true}, {VK_DOWN, true}, {VK_LEFT, true}, {VK_RIGHT, true},
		{VK_PRIOR, false}, {VK_NEXT, false}, {VK_HOME, false}, {VK_END, false}, {VK_TAB, false}};
	bool any = false;
	for (auto& key : keys) {
		const bool down = Down(key.key);
		any = any || (down && !key.down && (key.arrow || !arrowsOnly));
		key.down = down;
	}
	return any && !Down(VK_MENU); // Alt+Tab is Windows'
}
bool Foreground() { return GameWindow::InFront(); }

// On the thread of the game's window, which is in front when this is called.
void Hook(const D2RL::PluginContext* context) {
	if (g_letterHook || g_letterTried) return;
	const DWORD thread = GameWindow::Thread();
	if (!thread) return;
	g_letterTried = true;
	g_letterContext = context;
	g_letterHook = SetWindowsHookExW(WH_GETMESSAGE, OnMessage, nullptr, thread);
	if (g_letterHook) AsyncLog::InfoF(context, "[menu-keys] typed letters can be kept from a box of text (thread %lu)", thread);
	else AsyncLog::WarnF(context, "[menu-keys] typed letters cannot be kept from a box of text: error %lu", GetLastError());
}

void Watch(const D2RL::PluginContext* context, uint64_t now, bool typing, bool dead, const std::string& menu) {
	const bool shift = Down(VK_SHIFT), control = Down(VK_CONTROL), alt = Down(VK_MENU);
	static UpdateCount::Moment looked;
	const auto last = std::exchange(looked, UpdateCount::At(now));
	const uint64_t before = looked.update - last.update == 1 ? last.ms : now; // no older one: the menus were shut since
	for (auto& key : g_watched) {
		const bool down = Down(key.key);
		const bool pressed = down && !key.down;
		if (!down && key.down && key.with == With::ClickModifiers) CameUp(key.act);
		key.down = down;
		if (key.key == VK_TAB && key.with == With::Shift) {
			if (!g_keepOrderKeys && !g_keepBoxMoves && !g_tabWalks) { key.waiting = false; continue; }
			if (pressed) key.act = shift ? Act::ListPrevious : Act::ListNext;
		}
		if (key.key == 'U' && pressed) key.act = shift ? Act::UsablePrevious : Act::Usable;
		// PageUp, PageDown, Home and End with a modifier are reading keys, and
		// the settings list steps with them while it is open.
		const bool ends = key.key == VK_HOME || key.key == VK_END;
		const bool mine = key.with == With::ClickModifiers || (key.with == With::Shift && !control)
			|| (key.with == With::Control && control && !shift)
			|| (key.with == With::Nothing && (!shift || key.key == VK_OEM_COMMA) && !control && (ends || !KeyboardService::SettingsOpen()));
		// In the list of skills Alt+A opens the left hand's and Shift assigns: no click (key_bindings.h).
		const bool list = KeyboardService::SkillListOpen() && ((key.act == Act::ClickLeft && (alt || shift)) || (key.act == Act::ClickRight && shift));
		const bool leavesBox = g_keepBoxMoves && key.key == VK_TAB;
		// The loader's delivery of these is kept from the menu (key_bindings.cpp), and the watch must not make it up.
		const bool kept = dead && !KeyBindings::MenuKeyWorksDead(static_cast<uint32_t>(key.key), shift, control, alt);
		if (pressed && !kept && (!typing || leavesBox) && !list && (!alt || key.with == With::ClickModifiers) && mine) {
			key.waiting = true;
			key.seen.Begin(now, before);
			key.held = {shift, control, alt};
		}
		if (!key.waiting) continue;
		const size_t act = static_cast<size_t>(key.act);
		if (key.seen.Delivered(g_delivered[act].load())) { key.waiting = false; continue; }
		if (!key.seen.Over(now)) continue;
		key.waiting = false;
		if (!key.logged) {
			key.logged = true;
			AsyncLog::InfoF(context, "[menu-keys] %s came by watching the key: the loader did not deliver it here (menu: %s)",
				ActNames[act], menu.c_str());
		}
		g_pressedWith[act] = key.held;
		g_pending |= 1u << act;
	}
	for (auto& jump : g_jumps) {
		const bool down = Down(jump.key);
		if (down && !jump.down && !typing && !dead && shift && control && !alt) g_pending |= 1u << static_cast<size_t>(jump.act);
		jump.down = down;
	}
}

void Arrows(const D2RL::PluginContext* context, uint64_t now, const std::function<bool()>& turning,
	const std::function<void(GridJump::Direction direction, InputDirection::StickPush push, bool held)>& go) {
	const uint32_t taps = g_arrowTaps.exchange(0);
	if (now - g_repeatRead >= RepeatSettingsMs) {
		const auto timing = KeyRepeat::From(KeyRepeat::Read(), g_arrowRepeat.load(), g_arrowGuard.load());
		if (timing.delayMs != g_repeat.delayMs || timing.periodMs != g_repeat.periodMs || timing.bounceMs != g_repeat.bounceMs
			|| timing.repeats != g_repeat.repeats || timing.guard != g_repeat.guard || !g_repeatRead)
			AsyncLog::InfoF(context, "[menu-keys] a held arrow: %s, first after %llu ms, then every %llu ms; bounce %llu ms; "
				"guard %s", timing.repeats ? "repeats" : "does not repeat", static_cast<unsigned long long>(timing.delayMs),
				static_cast<unsigned long long>(timing.periodMs), static_cast<unsigned long long>(timing.bounceMs),
				timing.guard ? "on" : "off");
		g_repeat = timing;
		g_repeatRead = now;
	}
	const KeyRepeat::Timing timing = g_repeat;
	// Which arrows were held before this update and which go down in it, for the guard.
	bool downs[std::size(g_arrows)]{}, held[std::size(g_arrows)]{};
	size_t starting = 0;
	for (size_t i = 0; i < std::size(g_arrows); ++i) {
		downs[i] = Down(g_arrows[i].key);
		held[i] = g_arrows[i].press.down;
		if (!held[i] && (downs[i] || (taps & (1u << i)))) ++starting;
	}
	for (size_t i = 0; i < std::size(g_arrows); ++i) {
		auto& arrow = g_arrows[i];
		bool otherHeld = starting > 1;
		for (size_t j = 0; j < std::size(g_arrows); ++j) otherHeld = otherHeld || (j != i && held[j]);
		const bool tapped = (taps & (1u << i)) != 0;
		const bool starts = !arrow.press.down && (downs[i] || tapped);
		bool step = KeyRepeat::Step(arrow.press, downs[i], tapped, now, timing, otherHeld);
		if (starts && !step && timing.guard)
			AsyncLog::InfoF(context, "[menu-keys] arrow %zu ignored: %s", i, otherHeld ? "another arrow is down" : "it bounced");
		const bool repeat = step && !starts;
		if (turning()) {
			if (step && !arrow.owed) arrow.owedHeld = repeat;
			arrow.owed = arrow.owed || step;
			continue;
		}
		const bool heldStep = arrow.owed ? arrow.owedHeld : repeat;
		step = step || arrow.owed;
		arrow.owed = false;
		if (step) go(arrow.direction, arrow.push, heldStep);
	}
}

bool Anew(Act act) { return g_clicks.Take(static_cast<unsigned>(act)); }
void CameUp(Act act) { g_clicks.LetGo(static_cast<unsigned>(act)); }
ClickModifiers::Keys HeldKeys() { return {Down(VK_SHIFT), Down(VK_CONTROL), Down(VK_MENU)}; }
ClickModifiers::Keys PressedWith(Act act) { return g_pressedWith[static_cast<size_t>(act)]; }

void Deliver(Act act, D2RL::Input::Modifier with) {
	using D2RL::Input::Modifier;
	const size_t index = static_cast<size_t>(act);
	g_pressedWith[index] = ClickModifiers::Both(HeldKeys(), {.shift = with == Modifier::Shift, .control = with == Modifier::Control, .alt = with == Modifier::Alt});
	g_delivered[index] = GetTickCount64();
	g_pending |= 1u << index;
}

uint32_t TakePending() { return g_pending.exchange(0); }
bool TakeOtherKey() { return g_otherKey.exchange(false); }

void KeepLetters(bool keep) { g_keepLetters = keep; }
void KeepRepeats(bool keep) { g_keepRepeats = keep; }
void KeepBoxMoves(bool keep) { g_keepBoxMoves = keep; }
uint32_t TakeTyped() { return g_typed.exchange(0); }
uint32_t TakePasted() { return g_pasted.exchange(0); }
void KeepArrows(bool keep, bool sideways) { g_keepArrows = keep; g_keepSideways = sideways; }
void KeepOrderKeys(bool keep) { g_keepOrderKeys = keep; }
TextField::CaretKey TakeCaretKey() { return g_caretKey.exchange(TextField::CaretKey::None); }
void WalkWithTab(bool walk) { g_tabWalks = walk; }
bool GiveArrow(bool up) {
	const HWND window = GameWindow::Window();
	const WPARAM key = up ? VK_UP : VK_DOWN;
	const LPARAM scan = static_cast<LPARAM>(MapVirtualKeyW(static_cast<UINT>(key), MAPVK_VK_TO_VSC)) << 16 | 1 << 24 | OwnKey | 1;
	constexpr LPARAM Up = LPARAM{0x3} << 30; // it was down, and is let go
	return g_letterHook && Foreground() && PostMessageW(window, WM_KEYDOWN, key, scan) && PostMessageW(window, WM_KEYUP, key, scan | Up);
}
void KeepEnds(bool keep) { g_keepEnds = keep; }
void KeepNoticeKeys(bool keep) { g_noticeKeys = keep; }
bool KeepingNoticeKeys() { return g_noticeKeys; }
unsigned TakeNoticeAction() { return static_cast<unsigned>(g_noticeAction.exchange(0)); }
void SetTyping(bool typing, uintptr_t box) {
	g_typedBox = typing ? box : 0;
	g_typing = typing;
	if (g_typedBox) return;
	const std::scoped_lock lock(g_heldLock);
	g_held.clear();
}
void ReturnHeld() {
	std::vector<MSG> held;
	{
		const std::scoped_lock lock(g_heldLock);
		held.swap(g_held);
	}
	for (const auto& message : held) PostMessageW(message.hwnd, message.message, message.wParam, message.lParam);
	if (!held.empty()) AsyncLog::InfoF(g_letterContext, "[menu-keys] %zu keys waited for the box to have the focus back", held.size());
}
bool Typing() { return g_typing.load(); }
unsigned TakeLeaveBox() { return g_leaveBox.exchange(0); }
void KeepListEscape(bool keep) { g_listEscape = keep; }
bool TakeShutList() { return g_shutList.exchange(false); }
void KeepAnswer(bool keep) { g_keepAnswer = keep; }
void KeepListKeys(bool keep) { g_keepListKeys = keep; }
bool TakeAnswer() { return g_answer.exchange(false); }
bool TakeLeftEnter() { return g_leftEnter.exchange(false); }

void KeepNothing() {
	g_noticeAction = 0;
	g_keepListKeys = false;
	g_listEscape = g_shutList = false;
	g_keepAnswer = g_answer = g_leftEnter = false;
	SetTyping(false);
	g_leaveBox = 0;
	g_keepLetters = g_keepRepeats = g_keepBoxMoves = false;
	g_keepArrows = g_keepSideways = false;
	g_keepOrderKeys = g_keepEnds = g_tabWalks = false;
	g_otherKey = false;
}

void Idle() {
	g_pending = 0;
	for (auto& arrow : g_arrows) { arrow.press.down = Down(arrow.key); arrow.owed = false; }
	g_arrowTaps = 0;
	for (auto& key : g_watched) {
		const bool down = Down(key.key);
		if (!down && key.down && key.with == With::ClickModifiers) CameUp(key.act);
		key.down = down;
		key.waiting = false;
	}
}

void Reset() {
	g_listEscape = g_shutList = false;
	g_keepListKeys = false;
	g_keepAnswer = g_answer = g_leftEnter = false;
	g_keepLetters = g_keepRepeats = g_keepBoxMoves = false;
	g_keepArrows = g_keepSideways = false;
	g_keepOrderKeys = g_keepEnds = g_tabWalks = false;
	g_noticeKeys = false;
	g_noticeAction = 0;
	if (g_letterHook) UnhookWindowsHookEx(g_letterHook);
	g_letterHook = nullptr;
	g_letterTried = false;
	g_pending = 0;
	for (auto& arrow : g_arrows) { arrow.press = {}; arrow.owed = false; }
	for (auto& key : g_watched) { key.down = key.waiting = false; }
}

bool ArrowRepeat() { return g_arrowRepeat.load(); }
bool ArrowGuard() { return g_arrowGuard.load(); }
void SetArrowGuard(bool on) {
	g_arrowGuard = on;
	g_repeatRead = 0;
}
void SetArrowRepeat(bool on) {
	g_arrowRepeat = on;
	g_repeatRead = 0; // asked again on the next update
}
}
