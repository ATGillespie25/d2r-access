#pragma once

#include <atomic>
#include <filesystem>
#include <optional>
#include <string>
#include <string_view>

// Test mode: the game runs behind the player's windows and is played by commands from a runner (tools/background_run).
// The runner switches it on with an environment variable, read once before any service starts. Without that variable
// nothing here does anything. docs/testing.md#in-the-background
namespace D2RAccess::TestMode {
inline constexpr const wchar_t* Variable = L"D2R_ACCESS_TEST";

// The variable's value, "<mod>/<token>": the folder `-mod` was given, whose saves are the only ones to be read, and
// the secret in the pipe's name.
struct Request {
	std::string mod, token;
	bool operator==(const Request&) const = default;
};
// Pure. Nothing for a value the runner would not have written.
std::optional<Request> Parse(std::string_view value);

namespace Detail {
inline std::atomic<bool> g_on{false};
inline std::optional<Request> g_request; // set once, before any service starts
}

// Before any service starts. Switched on whenever the variable is there, though its value may make no sense: a run
// meant for the background must never go on as a normal one, with the player's keys and screen reader.
void Read();

inline bool On() { return Detail::g_on.load(std::memory_order_relaxed); }
// Empty when test mode is off, and when it is on and the variable made no sense: then the plugin does not load.
inline const std::optional<Request>& Asked() { return Detail::g_request; }

// Where the mod keeps what it writes: beside the plugin, and in test mode in a folder of its own, so that the player's
// settings, explored maps and tutorial are not touched.
inline std::filesystem::path DataFolder(const wchar_t* pluginDirectory) {
	const auto folder = std::filesystem::path(pluginDirectory) / "d2r-access";
	return On() ? folder / "test" : folder;
}
}
