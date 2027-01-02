#include "loader_console.h"

#include "async_log.h"
#include "situation_gate.h"
#include "test_mode.h"

#include <D2RLPlugin/core_exports.h>

#include <windows.h>

#include <atomic>
#include <chrono>

namespace D2RAccess::LoaderConsole {
namespace {
std::atomic<uint32_t> g_cleanups{0};
using namespace D2RL::CoreExports;

ExecuteConsoleCommandFn g_execute = nullptr;
IsDebugModeEnabledFn g_debug = nullptr;
HasActiveModFn g_mod = nullptr;

// The ordinals are the documented way in. An export that has another name there is not the one the SDK describes.
template<class Function>
Function Find(HMODULE module, const ExportInfo& info) {
	const auto byOrdinal = module ? GetProcAddress(module, MAKEINTRESOURCEA(info.ordinal)) : nullptr;
	return byOrdinal && byOrdinal == GetProcAddress(module, info.name) ? reinterpret_cast<Function>(byOrdinal) : nullptr;
}
}

void Start(const D2RL::PluginContext* context) {
	if (TestMode::On()) Start(context, GetModuleHandleA(CoreDllName));
}

void Start(const D2RL::PluginContext* context, void* module) {
	Stop();
	if (!TestMode::On()) return;
	const auto core = static_cast<HMODULE>(module);
	g_execute = Find<ExecuteConsoleCommandFn>(core, ExecuteConsoleCommandInfo);
	g_debug = Find<IsDebugModeEnabledFn>(core, IsDebugModeEnabledInfo);
	g_mod = Find<HasActiveModFn>(core, HasActiveModInfo);
	if (g_execute) AsyncLog::InfoF(context, "[test] the loader's console can be used: %s", State().c_str());
	else AsyncLog::WarnF(context, "[test] the loader's console is off: %s has no %s at ordinal %u", CoreDllName, ExecuteConsoleCommandInfo.name,
		static_cast<unsigned>(ExecuteConsoleCommandInfo.ordinal));
}

void Stop() noexcept {
	g_execute = nullptr;
	g_debug = nullptr;
	g_mod = nullptr;
}

Sent Run(const D2RL::PluginContext* context, const std::string& line) {
	if (const char* why = SituationGate::Refusal(context)) return {.refused = why};
	if (!g_execute) return {.refused = "the loader's console is off"};
	if (line.empty() || line.size() >= MaxConsoleCommandLength) return {.refused = "the line has not the length of a command"};
	const auto began = std::chrono::steady_clock::now();
	if (line.find("skillTestCleanup") != std::string::npos) ++g_cleanups; // before it: the game's thread may be faster
	const bool accepted = g_execute(line.c_str());
	return {.accepted = accepted, .ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - began).count()};
}

uint32_t Cleanups() noexcept { return g_cleanups; }

std::string State() {
	const auto word = [](bool (__cdecl* ask)() noexcept) { return ask ? ask() ? "1" : "0" : "?"; };
	return std::string("debug=") + word(g_debug) + " mod=" + word(g_mod);
}
}
