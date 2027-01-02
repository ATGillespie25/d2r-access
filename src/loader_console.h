#pragma once

#include <D2RLPlugin/api.h>

#include <cstdint>
#include <string>

// The loader's console, for test mode alone: the one place that calls ExecuteConsoleCommand of D2RCore.dll. UI thread only.
// docs/background/set-ups.md#set-ups-by-the-loader
namespace D2RAccess::LoaderConsole {
// Looks the function up by its ordinal, and holds the name against it. Logs what came of it. Without test mode it does nothing.
void Start(const D2RL::PluginContext* context);
// Factored for tests: `module` stands for D2RCore.dll.
void Start(const D2RL::PluginContext* context, void* module);
void Stop() noexcept;

struct Sent {
	const char* refused = nullptr; // why the loader was never asked
	bool accepted = false;         // the loader's answer: it took the line, which does not say that anything came of it
	double ms = 0;                 // how long the UI thread was in it
};
// The caller has asked TestCommand::MayConsole.
Sent Run(const D2RL::PluginContext* context, const std::string& line);
// How many times it was given skillTestCleanup, which leaves the host's map to be mended (host_view.cpp). Any thread.
uint32_t Cleanups() noexcept;
// "debug=0 mod=1": what the loader says of itself, with ? for what can't be asked.
std::string State();
}
