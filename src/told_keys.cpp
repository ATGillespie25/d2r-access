#include "told_keys.h"

#include "async_log.h"
#include "game_window.h"
#include "image_slots.h"
#include "test_mode.h"

#include <windows.h>

#include <vector>

namespace D2RAccess::ToldKeys {
namespace {
using KeyStateFn = SHORT(WINAPI*)(int);
constexpr SHORT Down = static_cast<SHORT>(0x8000); // the documented bit of both functions

struct Place { void** slot = nullptr; void* was = nullptr; };
std::vector<Place> g_places;
KeyStateFn g_now = nullptr, g_inMessage = nullptr; // Windows' own, for a player who has come to the game

SHORT Tell(int key, KeyStateFn windows) {
	if (GameWindow::KeyDown(key)) return Down;
	return windows && GameWindow::ReallyInFront() ? windows(key) : SHORT{0};
}
SHORT WINAPI NowDown(int key) { return Tell(key, g_now); }
SHORT WINAPI DownInMessage(int key) { return Tell(key, g_inMessage); }

// Where the game keeps its pointer to a function of Windows, ours instead.
size_t Replace(uintptr_t image, KeyStateFn windows, KeyStateFn ours) {
	size_t count = 0;
	for (void** slot : ImageSlots::Find(image, reinterpret_cast<const void*>(windows))) {
		if (!ImageSlots::Write(slot, reinterpret_cast<void*>(ours))) continue;
		g_places.push_back({slot, reinterpret_cast<void*>(windows)});
		++count;
	}
	return count;
}
}

void Start(const D2RL::PluginContext* context) {
	if (!TestMode::On() || !g_places.empty() || !context || !context->exeBase) return;
	const HMODULE user = GetModuleHandleW(L"user32.dll");
	if (!user) return;
	const auto now = reinterpret_cast<KeyStateFn>(GetProcAddress(user, "GetAsyncKeyState"));
	const auto inMessage = reinterpret_cast<KeyStateFn>(GetProcAddress(user, "GetKeyState"));
	const size_t ofNow = now ? Replace(context->exeBase, now, NowDown) : 0;
	const size_t ofMessage = inMessage ? Replace(context->exeBase, inMessage, DownInMessage) : 0;
	// Not before the search, which would find them where a test has the mod and the game in one image.
	g_now = now;
	g_inMessage = inMessage;
	if (Works()) AsyncLog::InfoF(context, "[test] the game is told which keys are down by us: %zu pointers to GetAsyncKeyState and %zu to GetKeyState", ofNow, ofMessage);
	else AsyncLog::Warn(context, "[test] the game's way to ask for keys was not found: no click with Shift, Ctrl or Alt");
}

bool Works() { return !g_places.empty(); }

void Stop() {
	for (const auto& place : g_places) (void)ImageSlots::Write(place.slot, place.was);
	g_places.clear();
}
}
