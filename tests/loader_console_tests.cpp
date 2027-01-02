// The loader's console (loader_console.h) behind its gate, with this program's own exports in the place of D2RCore.dll's:
// the ordinals below are those of the SDK's core_exports.h.
#include "async_log.h"
#include "loader_console.h"
#include "test_mode.h"
#include "test_support.h"

#include <windows.h>

#include <cstdarg>
#include <cstdio>
#include <string>
#include <vector>

namespace {
std::vector<std::string> g_lines, g_log;
bool g_accepts = true;
void Log(const char* format, va_list args) {
	char text[512]{};
	std::vsnprintf(text, sizeof(text), format, args);
	g_log.emplace_back(text);
}
}
#pragma comment(linker, "/EXPORT:ExecuteConsoleCommand,@14 /EXPORT:HasActiveMod,@2 /EXPORT:SomethingElse,@3")
extern "C" {
bool ExecuteConsoleCommand(const char* line) { g_lines.emplace_back(line); return g_accepts; }
bool HasActiveMod() { return true; }
bool SomethingElse() { return true; }
}

namespace D2RAccess::AsyncLog {
void InfoF(const D2RL::PluginContext*, const char* format, ...) noexcept { va_list args; va_start(args, format); Log(format, args); va_end(args); }
void WarnF(const D2RL::PluginContext*, const char* format, ...) noexcept { va_list args; va_start(args, format); Log(format, args); va_end(args); }
}

using namespace D2RAccess;

int main() {
	const HMODULE self = GetModuleHandleW(nullptr);
	D2RL::PluginContext context{.contextSize = D2RL::PluginContextSize, .activeMod = "d2ra-test"};
	const auto refused = [&](const std::string& line) { return LoaderConsole::Run(&context, line).refused != nullptr; };

	SetEnvironmentVariableW(TestMode::Variable, nullptr);
	TestMode::Read();
	LoaderConsole::Start(&context);
	LoaderConsole::Start(&context, self);
	Check(refused("help") && g_lines.empty() && g_log.empty(), "outside test mode nothing is looked up, sent or said");

	SetEnvironmentVariableW(TestMode::Variable, L"d2ra-test/0123456789abcdef0123456789abcdef");
	TestMode::Read();
	LoaderConsole::Start(&context, self);
	Check(g_log.size() == 1 && g_log[0].find("can be used") != std::string::npos, "in test mode it says that it is there");
	Check(LoaderConsole::State() == "debug=? mod=1", "an ordinal under another name is not the function");
	auto sent = LoaderConsole::Run(&context, "cheat sethealth 20");
	Check(!sent.refused && sent.accepted && g_lines == std::vector<std::string>{"cheat sethealth 20"}, "a line is sent as it is");
	Check(LoaderConsole::Cleanups() == 0, "and is no cleanup");
	sent = LoaderConsole::Run(&context, "cheat skillTestCleanup");
	Check(sent.accepted && LoaderConsole::Cleanups() == 1, "a cleanup is counted, for the host's map is to be mended after it");
	g_lines.pop_back();
	g_accepts = false;
	sent = LoaderConsole::Run(&context, "help");
	Check(!sent.refused && !sent.accepted && g_lines.size() == 2, "the loader's no is told from ours");
	Check(refused("") && refused(std::string(512, 'a')) && g_lines.size() == 2, "nothing longer than the loader takes");
	for (const char* mod : {static_cast<const char*>(nullptr), "", "another", "d2ra-test2"}) {
		context.activeMod = mod;
		Check(refused("help") && g_lines.size() == 2, "with any other mod the characters would be the player's");
	}
	context.activeMod = "d2ra-test";
	// Test mode ends while the function is still known.
	SetEnvironmentVariableW(TestMode::Variable, nullptr);
	TestMode::Read();
	Check(refused("help") && g_lines.size() == 2, "it is asked again at each line");
	SetEnvironmentVariableW(TestMode::Variable, L"no sense");
	TestMode::Read();
	Check(refused("help") && g_lines.size() == 2, "and a variable that makes no sense is no test");

	SetEnvironmentVariableW(TestMode::Variable, L"d2ra-test/0123456789abcdef0123456789abcdef");
	TestMode::Read();
	for (void* module : {static_cast<void*>(nullptr), static_cast<void*>(GetModuleHandleW(L"kernel32.dll"))}) {
		g_log.clear();
		LoaderConsole::Start(&context, module);
		Check(refused("help") && g_log.size() == 1 && g_log[0].find("console is off: D2RCore.dll has no ExecuteConsoleCommand at ordinal 14") != std::string::npos,
			"where it can't be found it is off, and says so");
	}
	Passed();
	return 0;
}
