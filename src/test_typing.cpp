#include "test_typing.h"

#include "game_window.h"
#include "test_mode.h"

#include <windows.h>

#include <atomic>

namespace D2RAccess::TestTyping {
namespace {
// The game makes the character as it takes the key from its queue, before the next update. Nothing tells of one it never
// makes, so that is given up after this many. Policy.
constexpr int MostUpdates = 30;
// Marks a key of ours in bits of the message that Windows leaves unused and hands on to the character it makes of the
// key. menu_keys.cpp has another mark of this kind.
constexpr LPARAM Mark = LPARAM{0x3} << 25, MarkBits = LPARAM{0xF} << 25;
constexpr int ShiftBit = 1; // of VkKeyScan's state; the others are Ctrl and Alt

std::string g_text;
size_t g_at = 0;     // the letter under way
int g_updates = 0;   // since its key went down, 0 before
int g_key = 0;       // the one that is down, 0 for none
bool g_shift = false;
bool g_runs = false;
HHOOK g_hook = nullptr;
std::atomic<wchar_t> g_wanted{0}; // the character the next one is to be; 0 once it came

LRESULT CALLBACK OnMessage(int code, WPARAM removed, LPARAM at) {
	if (auto* message = reinterpret_cast<MSG*>(at); code == HC_ACTION && removed == PM_REMOVE && message->message == WM_CHAR
		&& (message->lParam & MarkBits) == Mark) {
		message->lParam &= ~MarkBits;
		if (const wchar_t wanted = g_wanted.exchange(0)) message->wParam = wanted;
		else message->message = WM_NULL; // one key, one character
	}
	return CallNextHookEx(nullptr, code, removed, at);
}

void Post(HWND window, int key, bool down) {
	const LPARAM scan = static_cast<LPARAM>(MapVirtualKeyW(static_cast<UINT>(key), MAPVK_VK_TO_VSC)) << 16;
	constexpr LPARAM Up = LPARAM{0x3} << 30;
	(void)PostMessageW(window, down ? WM_KEYDOWN : WM_KEYUP, static_cast<WPARAM>(key), 1 | scan | (down ? Mark : Up));
}
void LetGo() {
	if (!g_key) return;
	if (const HWND window = GameWindow::Window()) Post(window, g_key, false);
	GameWindow::Feed(g_key, false);
	if (g_shift) GameWindow::Feed(VK_SHIFT, false);
	g_key = 0;
	g_shift = false;
}
State Over(State state) { Stop(); return state; }
}

bool Begin(const std::string& text) {
	if (!TestMode::On() || g_runs) return false;
	g_text = text;
	g_at = 0;
	g_updates = 0;
	g_runs = true;
	return true;
}

State Next() {
	if (!g_runs) return State::Done;
	const HWND window = GameWindow::Window();
	if (!window) return Over(State::NoWindow);
	if (!g_hook) g_hook = SetWindowsHookExW(WH_GETMESSAGE, OnMessage, nullptr, GameWindow::Thread());
	if (g_updates) {
		++g_updates;
		if (g_key) return State::Typing;
		if (g_wanted) return g_updates > MostUpdates ? Over(State::Swallowed) : State::Typing;
		g_updates = 0;
		++g_at;
	}
	if (g_at == g_text.size()) return Over(State::Done);
	const wchar_t letter = static_cast<wchar_t>(static_cast<unsigned char>(g_text[g_at]));
	const SHORT key = VkKeyScanW(letter);
	if (key == -1 || (HIBYTE(key) & ~ShiftBit) != 0 || !g_hook) return Over(State::NoKey);
	g_key = LOBYTE(key);
	g_shift = (HIBYTE(key) & ShiftBit) != 0;
	g_wanted = letter;
	if (g_shift) GameWindow::Feed(VK_SHIFT, true);
	GameWindow::Feed(g_key, true);
	Post(window, g_key, true);
	g_updates = 1;
	return State::Typing;
}

void AfterUpdate() { if (g_updates == 2) LetGo(); }

size_t Typed() { return g_at + (g_updates && !g_wanted ? 1 : 0); }

void Stop() {
	LetGo();
	g_wanted = 0;
	if (g_hook) UnhookWindowsHookEx(g_hook);
	g_hook = nullptr;
	// It may be a password.
	SecureZeroMemory(g_text.data(), g_text.size());
	g_text.clear();
	g_updates = 0;
	g_runs = false;
}
}
