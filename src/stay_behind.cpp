#include "stay_behind.h"

#include "async_log.h"
#include "image_slots.h"
#include "test_mode.h"

#include <D2RLPlugin/api.h>

#include <windows.h>

#include <atomic>
#include <vector>

namespace D2RAccess::StayBehind {
namespace {
using GameWindow::Front;
using SetFrontFn = BOOL(WINAPI*)(HWND);

struct Tally { std::atomic<unsigned> count{0}; std::atomic<Front> front{Front::Nobody}; unsigned told = 0; };
Tally g_refused, g_called, g_let; // written where Windows or the game asks, told by Tick
Front (*g_who)() = nullptr;       // also says whether it is started
HHOOK g_hook = nullptr;
std::atomic<HWND> g_known{nullptr}; // the window as of the last update
DWORD g_thread = 0, g_error = 0;
SetFrontFn g_setFront = nullptr;
std::vector<void**> g_slots;

void Count(Tally& tally, Front front) {
	tally.front = front;
	++tally.count;
}
const char* Name(Front front) { return front == Front::Ours ? "the game" : front == Front::Another ? "another program" : "nobody"; }

// Whether it had to be.
bool Mark(HWND window) {
	const LONG_PTR style = GetWindowLongPtrW(window, GWL_EXSTYLE);
	if (style & WS_EX_NOACTIVATE) return false;
	SetWindowLongPtrW(window, GWL_EXSTYLE, style | WS_EX_NOACTIVATE | (style & WS_EX_TOOLWINDOW ? 0 : WS_EX_APPWINDOW));
	return true;
}

LRESULT CALLBACK Asked(int code, WPARAM window, LPARAM more) {
	if (code == HCBT_ACTIVATE && g_who) {
		const Front front = g_who();
		const HWND asked = reinterpret_cast<HWND>(window);
		Mark(asked);
		if (Refuses(front, asked == g_known)) {
			Count(g_refused, front);
			return 1; // documented: this prevents it
		}
		if (front != Front::Ours) Count(g_let, front);
	}
	return CallNextHookEx(nullptr, code, window, more);
}

// In the place of the game's own SetForegroundWindow.
BOOL WINAPI SetFront(HWND window) {
	if (const Front front = g_who ? g_who() : Front::Ours; front != Front::Ours) {
		Count(g_called, front);
		return FALSE;
	}
	return g_setFront(window);
}

void Hook(DWORD thread) {
	if (g_hook) UnhookWindowsHookEx(g_hook);
	g_hook = SetWindowsHookExW(WH_CBT, Asked, nullptr, thread);
	g_error = g_hook ? ERROR_SUCCESS : GetLastError();
	g_thread = thread;
}

void Tell(const D2RL::PluginContext* context, Tally& tally, const char* what) {
	const unsigned count = tally.count;
	if (count == tally.told) return;
	tally.told = count;
	AsyncLog::InfoF(context, "[test] %s, with %s in front (%u so far)", what, Name(tally.front), count);
}
}

void Start(const D2RL::PluginContext* context, Front (*who)()) {
	if (!TestMode::On() || g_who || !context) return;
	g_who = who;
	Hook(GetCurrentThreadId());
	const HMODULE user = GetModuleHandleW(L"user32.dll");
	const auto original = user ? reinterpret_cast<SetFrontFn>(GetProcAddress(user, "SetForegroundWindow")) : nullptr;
	const auto slots = original && context->exeBase ? ImageSlots::Find(context->exeBase, reinterpret_cast<const void*>(original)) : std::vector<void**>{};
	g_setFront = original; // not before the search, which would find it where a test has the mod and the game in one image
	for (void** slot : slots) if (ImageSlots::Write(slot, reinterpret_cast<void*>(&SetFront))) g_slots.push_back(slot);
	if (g_hook) AsyncLog::InfoF(context, "[test] the window stays behind: thread %lu is watched, and %zu of the game's pointers to SetForegroundWindow", g_thread, g_slots.size());
	else AsyncLog::WarnF(context, "[test] nothing keeps the window behind: no hook on thread %lu, error %lu", g_thread, g_error);
}

void Tick(const D2RL::PluginContext* context) {
	if (!g_who) return;
	if (const HWND window = GameWindow::Window()) {
		if (const DWORD thread = GetWindowThreadProcessId(window, nullptr); thread != g_thread) {
			AsyncLog::WarnF(context, "[test] the window is of thread %lu and not %lu, so until now nothing kept it behind", thread, g_thread);
			Hook(thread);
		}
		// From another thread this would wait for the window's own.
		if (g_thread == GetCurrentThreadId() && Mark(window)) AsyncLog::Info(context, "[test] the window is marked: Windows does not choose it by itself");
		g_known = window;
	}
	Tell(context, g_refused, "the window was kept from being activated");
	Tell(context, g_called, "the game asked for the front and did not get it");
	Tell(context, g_let, "the window was activated from outside");
}

void Stop() {
	if (g_hook) UnhookWindowsHookEx(g_hook);
	g_hook = nullptr;
	for (void** slot : g_slots) (void)ImageSlots::Write(slot, reinterpret_cast<void*>(g_setFront));
	g_slots.clear();
	g_who = nullptr;
	g_known = nullptr;
}
}
