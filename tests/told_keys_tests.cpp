// What the game is told of the keys (told_keys.h). This test's own image stands for the game's: it has a pointer to each
// of Windows' functions, as the game has. "off" is every player's game.
#include "async_log.h"
#include "game_window.h"
#include "test_mode.h"
#include "test_support.h"
#include "test_typing.h"
#include "told_keys.h"

#include <windows.h>

#include <string>

using namespace D2RAccess;

namespace D2RAccess::AsyncLog {
void InfoF(const D2RL::PluginContext*, const char*, ...) noexcept {}
void Warn(const D2RL::PluginContext*, const char*) noexcept {}
}

namespace {
using KeyStateFn = SHORT(WINAPI*)(int);
// As the game's, which its loader fills in as it starts.
KeyStateFn volatile g_now = nullptr, g_inMessage = nullptr;
bool Down(int key) { return (g_now(key) & 0x8000) != 0 && (g_inMessage(key) & 0x8000) != 0; }
}

int main(int argc, char** argv) {
	const bool on = argc == 2 && std::string(argv[1]) == "on";
	SetEnvironmentVariableW(TestMode::Variable, on ? L"d2ra-test/0123456789abcdef0123456789abcdef" : nullptr);
	TestMode::Read();
	const HMODULE user = LoadLibraryW(L"user32.dll");
	const auto now = reinterpret_cast<KeyStateFn>(GetProcAddress(user, "GetAsyncKeyState")), inMessage = reinterpret_cast<KeyStateFn>(GetProcAddress(user, "GetKeyState"));
	g_now = now;
	g_inMessage = inMessage;
	D2RL::PluginContext context{.contextSize = sizeof(D2RL::PluginContext)};
	context.exeBase = reinterpret_cast<uintptr_t>(GetModuleHandleW(nullptr));

	ToldKeys::Start(&context);
	GameWindow::Feed(VK_F24, true);
	if (!on) {
		Check(!ToldKeys::Works() && g_now == now && g_inMessage == inMessage, "outside test mode the game's pointers are Windows'");
		Check(!Down(VK_F24), "and a fed key is down for nobody");
		Check(!TestTyping::Begin("a") && TestTyping::Next() == TestTyping::State::Done, "nor is a text typed");
		ToldKeys::Stop();
		Passed();
		return 0;
	}
	Check(ToldKeys::Works() && g_now != now && g_inMessage != inMessage, "in test mode the game asks us");
	Check(Down(VK_F24) && !Down(VK_F23), "the keys a test holds are down, and no others");
	Check(!(now(VK_F24) & 0x8000) && !(inMessage(VK_F24) & 0x8000), "for the game alone: Windows knows nothing of them");
	GameWindow::LetGoOfKeys();
	Check(!Down(VK_F24), "and all come up together");
	ToldKeys::Stop();
	Check(!ToldKeys::Works() && g_now == now && g_inMessage == inMessage, "at the end the pointers are as they were");
	Passed();
	return 0;
}
