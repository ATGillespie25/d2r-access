#include "game_window.h"

#include "fed_keys.h"
#include "test_mode.h"

#include <windows.h>

#include <atomic>
#include <utility>

namespace D2RAccess::GameWindow {
namespace {
constexpr SHORT DownFlag = static_cast<SHORT>(0x8000); // GetAsyncKeyState's documented contract: the key is down
constexpr SHORT TappedFlag = 1;                        // and: it went down since the last such call

FedKeys g_fed;
std::atomic<HWND> g_window{nullptr};
std::atomic<unsigned> g_refusals{0};
std::atomic<const char*> g_refused{""};

bool Ours(HWND window) {
	DWORD process = 0;
	GetWindowThreadProcessId(window, &process);
	return process == GetCurrentProcessId();
}

// The largest visible window of this process: the game's. SEEN 2026-12-30: the start has a window of 1280x720 before it.
BOOL CALLBACK Largest(HWND window, LPARAM found) {
	auto& best = *reinterpret_cast<std::pair<HWND, long long>*>(found);
	RECT client{};
	if (!IsWindowVisible(window) || !Ours(window) || !GetClientRect(window, &client)) return TRUE;
	const long long area = static_cast<long long>(client.right) * client.bottom;
	if (area > best.second) best = {window, area};
	return TRUE;
}

HWND OwnWindow() {
	if (const HWND known = g_window; known && IsWindow(known) && IsWindowVisible(known)) return known;
	std::pair<HWND, long long> best{nullptr, 0};
	(void)EnumWindows(Largest, reinterpret_cast<LPARAM>(&best));
	g_window = best.first;
	return best.first;
}
}

bool ReallyInFront() { return Ours(GetForegroundWindow()); }
Front WhoIsInFront() {
	const HWND window = GetForegroundWindow();
	return !window ? Front::Nobody : Ours(window) ? Front::Ours : Front::Another;
}
bool InFront() { return TestMode::On() ? OwnWindow() != nullptr : ReallyInFront(); }
HWND__* Window() { return TestMode::On() ? OwnWindow() : GetForegroundWindow(); }

unsigned long Thread() {
	const HWND window = Window();
	return Ours(window) ? GetWindowThreadProcessId(window, nullptr) : 0;
}

bool KeyDown(int key) { return TestMode::On() ? g_fed.Down(key) : (GetAsyncKeyState(key) & DownFlag) != 0; }
bool KeyDownInMessage(int key) { return TestMode::On() ? g_fed.Down(key) : (GetKeyState(key) & DownFlag) != 0; }
KeyLook LookAtKey(int key) {
	if (TestMode::On()) return {g_fed.Down(key), g_fed.Down(key)};
	const SHORT state = GetAsyncKeyState(key);
	return {(state & DownFlag) != 0, (state & (DownFlag | TappedFlag)) != 0};
}

bool InputWithin(unsigned long ms) {
	LASTINPUTINFO last{sizeof(last)};
	return TestMode::On() || !GetLastInputInfo(&last) || GetTickCount() - last.dwTime <= ms;
}

bool PadListens() { return !TestMode::On(); }

bool Pointer(tagPOINT& at) { return !TestMode::On() && GetCursorPos(&at); }
bool MayMovePointer() { return !TestMode::On() && ReallyInFront(); }

unsigned Send(unsigned count, tagINPUT* inputs, int size, const char* what) {
	if (!TestMode::On()) return SendInput(count, inputs, size);
	Refuse(what);
	return 0;
}

void Feed(int key, bool down) { g_fed.Set(key, down); }
void LetGoOfKeys() { g_fed.Clear(); }

void Refuse(const char* what) {
	g_refused = what;
	++g_refusals;
}
unsigned Refusals() { return g_refusals; }
const char* LastRefused() { return g_refused; }
}
