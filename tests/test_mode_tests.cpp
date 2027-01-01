// Test mode and the seam it answers through (game_window.h), in a process of its own for each: "off" is every player's
// game, "on" has the variable a runner sets.
#include "fed_keys.h"
#include "first_order.h"
#include "game_window.h"
#include "settings_file.h"
#include "stay_behind.h"
#include "test_mode.h"
#include "test_support.h"

#include <windows.h>

#include <string>

using namespace D2RAccess;

namespace {
constexpr const wchar_t* Value = L"d2ra-test/0123456789abcdef0123456789abcdef";

void Keys() {
	FedKeys keys;
	Check(!keys.Down(VK_SPACE), "no key is down at first");
	keys.Set(VK_SPACE, true);
	Check(keys.Down(VK_SPACE) && !keys.Down(VK_RETURN), "one that was put down is, and no other");
	keys.Set(0, true);
	keys.Set(-1, true);
	keys.Set(256, true);
	Check(!keys.Down(0) && !keys.Down(-1) && !keys.Down(256), "what is no key is never down");
	keys.Clear();
	Check(!keys.Down(VK_SPACE), "all come up together");
}

void OneFirstOrder() {
	FirstOrder::Watch watch;
	Check(!watch.Due(0, true), "no order without a game");
	Check(!watch.Due(7, false), "nor while the character is not standing in play");
	Check(watch.Due(7, true) && watch.Due(7, true), "one is due until it was given");
	watch.Given(7);
	Check(!watch.Due(7, true), "then no other in this game");
	Check(!watch.Due(0, true) && watch.Due(9, true), "and one in the next");
}

// Who has the front when Windows asks whether the game's window may be activated.
void WhoMayActivate() {
	using enum GameWindow::Front;
	using StayBehind::Refuses;
	Check(Refuses(Another, true) && Refuses(Another, false), "never while another program is in front: that is the game's own doing");
	Check(Refuses(Nobody, false), "nor while the game starts, in the moment between two others");
	Check(!Refuses(Nobody, true), "Alt+Tab has cleared the front before Windows asks");
	Check(!Refuses(Ours, true) && !Refuses(Ours, false), "the player is at the game");
}

void Values() {
	const auto asked = TestMode::Parse("d2ra-test/0123456789abcdef0123456789abcdef");
	Check(asked && asked->mod == "d2ra-test" && asked->token == "0123456789abcdef0123456789abcdef", "the runner's value is taken apart");
	for (const char* wrong : {"", "1", "d2ra-test", "/0123456789abcdef0123456789abcdef", "d2ra-test/", "d2ra-test/0123", "../x/0123456789abcdef0123456789abcdef",
		"..\\x/0123456789abcdef0123456789abcdef", "d2ra-test/0123456789ABCDEF0123456789abcdef", "d2ra-test/0123456789abcdef0123456789abcdef0", "a b/0123456789abcdef0123456789abcdef"})
		Check(!TestMode::Parse(wrong), std::string("not taken: ") + wrong);
}

void Off() {
	SetEnvironmentVariableW(TestMode::Variable, nullptr);
	TestMode::Read();
	Check(!TestMode::On() && !TestMode::Asked(), "without the variable there is no test mode");
	Check(TestMode::DataFolder(L"C:\\plugins") == std::filesystem::path(L"C:\\plugins\\d2r-access"), "the mod's files are where they were");
	Check(SettingsFile::SavedGamesDirectory().ends_with(L"\\Diablo II Resurrected"), "and so are the characters");
	Check(GameWindow::Window() == GetForegroundWindow(), "the window asked about is the one in front");
	Check(GameWindow::InFront() == GameWindow::ReallyInFront(), "in front is what Windows says");
	Check(GameWindow::MayMovePointer() == GameWindow::ReallyInFront(), "the pointer is left alone while another window is in front");
	Check(GameWindow::PadListens(), "the pad is the player's");
	POINT at{};
	Check(GameWindow::Pointer(at), "the pointer is Windows'");
	GameWindow::Feed(VK_F24, true);
	Check(!GameWindow::KeyDown(VK_F24) && !GameWindow::KeyDownInMessage(VK_F24) && !GameWindow::LookAtKey(VK_F24).tapped, "a fed key means nothing");
	GameWindow::LetGoOfKeys();
	Check(GameWindow::Refusals() == 0, "nothing is refused");
}

void Wrong() {
	for (const wchar_t* value : {L"1", L"d2ra-test/short"}) {
		SetEnvironmentVariableW(TestMode::Variable, value);
		TestMode::Read();
		Check(TestMode::On() && !TestMode::Asked(), "a value that makes no sense is test mode all the same, and the plugin refuses to start");
	}
	SetEnvironmentVariableW(TestMode::Variable, std::wstring(1000, L'a').c_str());
	TestMode::Read();
	Check(TestMode::On() && !TestMode::Asked(), "and so is one that is too long");
}

void On() {
	SetEnvironmentVariableW(TestMode::Variable, Value);
	TestMode::Read();
	Check(TestMode::On() && TestMode::Asked()->mod == "d2ra-test", "the variable switches it on");
	Check(TestMode::DataFolder(L"C:\\plugins") == std::filesystem::path(L"C:\\plugins\\d2r-access\\test"), "the mod writes to a folder of its own");
	Check(SettingsFile::SavedGamesDirectory().ends_with(L"\\Diablo II Resurrected\\mods\\d2ra-test"), "the characters are the test's");

	Check(!GameWindow::InFront() && !GameWindow::Window() && !GameWindow::Thread(), "no window yet");
	// Off every screen, and never activated.
	const HWND window = CreateWindowExW(WS_EX_NOACTIVATE | WS_EX_TOOLWINDOW, L"Static", L"", WS_POPUP, -32000, -32000, 64, 48, nullptr, nullptr, nullptr, nullptr);
	ShowWindow(window, SW_SHOWNOACTIVATE);
	Check(GameWindow::InFront() && GameWindow::Window() == window && GameWindow::Thread() == GetCurrentThreadId(), "the game counts as in front as soon as it has a window");
	Check(!GameWindow::ReallyInFront(), "which it is not");

	Check(!GameWindow::KeyDown(VK_SPACE), "no key is down");
	GameWindow::Feed(VK_SPACE, true);
	Check(GameWindow::KeyDown(VK_SPACE) && GameWindow::KeyDownInMessage(VK_SPACE) && GameWindow::LookAtKey(VK_SPACE).tapped, "a test's key is, whoever asks");
	Check(GameWindow::InputWithin(0), "and is looked for however long the player has been still");
	GameWindow::LetGoOfKeys();
	Check(!GameWindow::KeyDown(VK_SPACE), "until it is let go");

	POINT at{};
	Check(!GameWindow::Pointer(at) && !GameWindow::MayMovePointer() && !GameWindow::PadListens(), "the pointer and the pad are somebody else's");
	INPUT nothing{}; // a mouse event that does nothing, should it ever get out
	nothing.type = INPUT_MOUSE;
	Check(GameWindow::Send(1, &nothing, sizeof(nothing), "a test's event") == 0, "no real input goes out");
	Check(GameWindow::Refusals() == 1 && std::string(GameWindow::LastRefused()) == "a test's event", "and it is known what was left out");
	DestroyWindow(window);
	Check(!GameWindow::InFront(), "without its window the game is not in front");
}
}

int main(int argc, char** argv) {
	Keys();
	WhoMayActivate();
	OneFirstOrder();
	Values();
	if (argc == 2 && std::string(argv[1]) == "on") { Wrong(); On(); }
	else Off();
	Passed();
	return 0;
}
