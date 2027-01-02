// Searches the sources for calls that reach the player's keyboard, mouse, pad, pointer or front window. Each belongs in
// game_window.cpp, which answers for test mode; a call beside it would let a test in the background touch whatever the
// player is doing. Searches as well for what changes the game for a test, which only test mode may do.
#include "test_support.h"

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <regex>
#include <string>
#include <vector>

namespace {
constexpr std::string_view Seam = "game_window.cpp";
// Real clicks and keys, whatever Windows calls them.
constexpr std::string_view Sends[] = {"SendInput", "mouse_event", "keybd_event", "InjectTouchInput", "InjectMouseInput", "InjectKeyboardInput",
	"InjectSyntheticPointerInput", "SetKeyboardState", "BlockInput", "NtUserSendInput"};
// The real keys, pointer and front window: asking, moving, taking, confining.
constexpr std::string_view Asks[] = {"GetAsyncKeyState", "GetKeyState", "GetKeyboardState", "GetLastInputInfo", "GetCursorPos", "GetPhysicalCursorPos",
	"GetCursorInfo", "SetCursorPos", "SetPhysicalCursorPos", "ClipCursor", "SetCapture", "GetForegroundWindow", "SetForegroundWindow",
	"AllowSetForegroundWindow", "LockSetForegroundWindow", "SwitchToThisWindow", "BringWindowToTop", "SetActiveWindow", "SetWindowPos", "ShowWindow",
	"ShowWindowAsync", "AttachThreadInput", "RegisterRawInputDevices", "GetRawInputData", "GetRawInputBuffer"};

std::string Code(const std::filesystem::path& file) {
	std::ifstream in(file, std::ios::binary);
	std::string text{std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>()};
	std::erase(text, '\r'); // a checkout may have either kind of line end
	// What a comment names is no call. A name in a string stays: GetProcAddress takes one.
	return std::regex_replace(text, std::regex(R"(//[^\n]*)"), "");
}
bool Has(const std::string& code, std::string_view name) {
	for (size_t at = code.find(name); at != std::string::npos; at = code.find(name, at + 1)) {
		const auto letter = [](char c) { return std::isalnum(static_cast<unsigned char>(c)) || c == '_'; };
		const size_t end = at + name.size();
		if ((at == 0 || !letter(code[at - 1])) && (end == code.size() || !letter(code[end]))) return true;
	}
	return false;
}
size_t Count(const std::string& code, std::string_view part) {
	size_t count = 0;
	for (size_t at = code.find(part); at != std::string::npos; at = code.find(part, at + 1)) ++count;
	return count;
}
}

int main(int argc, char** argv) {
	Check(argc == 2, "the test is given the sources");
	size_t files = 0;
	for (const auto& entry : std::filesystem::recursive_directory_iterator(argv[1])) {
		const auto name = entry.path().filename().string();
		if (!entry.is_regular_file() || (entry.path().extension() != ".cpp" && entry.path().extension() != ".h")) continue;
		++files;
		const auto code = Code(entry.path());
		// Test mode's refusal of the game's own calls stands in the place of one of these, and passes it on when the game is in front.
		if (name == "stay_behind.cpp") {
			Check(Count(code, "SetForegroundWindow") == 2 && code.find("GetProcAddress(user, \"SetForegroundWindow\")") != std::string::npos, "it is looked up, named in the log, and not called");
			Check(Count(code, "g_setFront(") == 1 && code.find("front != Front::Ours) {\n") < code.find("return g_setFront(window);"), "the game's call goes on only while the game is in front");
			Check(code.find("if (!TestMode::On() || g_who || !context) return;") != std::string::npos, "and nothing of it happens outside test mode");
			for (const auto call : Sends) Check(!Has(code, call), std::string("it sends no input: ") + std::string(call));
			for (const auto call : Asks) Check(call == "SetForegroundWindow" || !Has(code, call), std::string("it asks nothing else: ") + std::string(call));
			continue;
		}
		// What the game is told of the keys in test mode: it stands in the place of these two, and asks them only for a player
		// who has come to the game's window.
		if (name == "told_keys.cpp") {
			Check(Count(code, "windows(key)") == 1 && code.find("GameWindow::ReallyInFront() ? windows(key)") != std::string::npos, "the real keys are the game's only while it is in front");
			Check(Count(code, "GetProcAddress(") == 2 && Count(code, "g_now(") == 0 && Count(code, "g_inMessage(") == 0, "and nothing else asks for them");
			Check(code.find("if (!TestMode::On() || !g_places.empty()") != std::string::npos, "nothing of it happens outside test mode");
			for (const auto call : Sends) Check(!Has(code, call), std::string("it sends no input: ") + std::string(call));
			for (const auto call : Asks) Check(call == "GetAsyncKeyState" || call == "GetKeyState" || !Has(code, call), std::string("it knows no others: ") + std::string(call));
			continue;
		}
		// Keys as messages go to the game's own window.
		if (name == "test_typing.cpp") {
			Check(Count(code, "PostMessageW(") == 1 && Count(code, "Post(window, ") == 2 && Count(code, "GameWindow::Window()") == 2, "a typed text goes to the game's window alone");
			Check(code.find("if (!TestMode::On() || g_runs) return false;") != std::string::npos, "and only in test mode");
		}
		if (name == Seam) {
			Check(Count(code, "SendInput(") == 1 && code.find("if (!TestMode::On()) return SendInput(") != std::string::npos, "the seam sends real input in one place, and not in test mode");
			for (const auto call : Sends) Check(call == "SendInput" || !Has(code, call), std::string("the seam knows no other way to send: ") + std::string(call));
			for (const std::string_view call : {"SetForegroundWindow", "ClipCursor", "SetCursorPos"}) Check(!Has(code, call), std::string("nor does it use ") + std::string(call));
			continue;
		}
		for (const auto call : Sends) Check(!Has(code, call), name + " sends real input beside the seam: " + std::string(call));
		for (const auto call : Asks) Check(!Has(code, call), name + " goes to Windows beside the seam: " + std::string(call));
		// The pad has two readers: the mod's own, and the filter on what the game reads.
		if (Has(code, "XInputGetState")) Check(Has(code, "PadListens"), name + " reads the pad without asking whose it is");
		// The loader's console and items out of nothing.
		if (Has(code, "ExecuteConsoleCommandInfo") || code.find("\"ExecuteConsoleCommand\"") != std::string::npos) Check(name == "loader_console.cpp", name + " knows the loader's console");
		if (Has(code, "createItem")) Check(name == "situation_items.cpp", name + " makes items");
		// The view of the host asks how often the console removed monsters, and can't send it anything.
		if (name == "host_view.cpp") Check(Count(code, "LoaderConsole::") == Count(code, "LoaderConsole::Cleanups()") && Has(code, "TestMode"), "the view of the host only counts, in test mode");
		else if (Has(code, "LoaderConsole")) Check(name.starts_with("loader_console.") || name == "test_driver.cpp" || name == "situation_service.cpp", name + " uses the loader's console beside test mode");
		if (Has(code, "SituationItems")) Check(name.starts_with("situation_items.") || name == "test_driver.cpp" || name == "situation_service.cpp", name + " makes items beside test mode");
		// A set-up is asked for by test mode alone, and is shut twice: when it is asked for and right before it acts.
		if (Has(code, "SituationService")) Check(name.starts_with("situation_service.") || name == "test_driver.cpp", name + " asks for set-ups beside test mode");
		if (name == "situation_service.cpp") Check(code.find("SituationGate::Refusal(context)") != std::string::npos && Count(code, "Shut(context, facts)") == 2, "the service asks the gate twice");
		if (name == "loader_console.cpp" || name == "situation_items.cpp") {
			const size_t guard = code.find("SituationGate::Refusal(context)"), call = code.find(name == "loader_console.cpp" ? "g_execute(" : "items->createItem(");
			Check(guard != std::string::npos && call != std::string::npos && guard < call, name + " asks the gate before it acts");
			Check(Count(code, name == "loader_console.cpp" ? "g_execute(" : "items->createItem(") == 1, name + " acts in one place");
		}
		// The game's own function that moves the real pointer, and the one it stands on.
		if (code.find("0x14F690") != std::string::npos || code.find("0x120A280") != std::string::npos) Check(name == "native_pointer.cpp", name + " knows the game's pointer function");
		if (name == "native_pointer.cpp") {
			const size_t guard = code.find("if (!GameWindow::MayMovePointer()) return false;"), call = code.find("g_base + CursorPositionRva");
			Check(Count(code, "+ CursorPositionRva") == 1 && guard != std::string::npos && guard < call && call - guard < 120, "the game's pointer function is called in one place, right behind the question whether it may be");
		}
	}
	Check(files > 400, "the sources were searched");
	Passed();
	return 0;
}
