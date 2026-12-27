#pragma once

#include <cstdint>
#include <string_view>

// What is said as the game goes from one of its screens to another (its message FrontEndNavigation, "To<Screen>").
// The screens have only internal names, and each the player lands on names itself at once, but for a game being
// joined: its area is named when it has loaded, seconds later. Pure.
namespace D2RAccess::ScreenChange {
enum class Word : uint8_t { None, Loading };
inline constexpr std::string_view ToGame = "ToGame";
// MEASURED 2026-12-27: the message came three times in 10 ms, and the area's name 3.9 seconds after it.
inline constexpr uint64_t RepeatMs = 3000;

class Watch {
public:
	Word Note(std::string_view command, uint64_t now) {
		if (command != ToGame) { at_ = 0; return Word::None; }
		const bool again = at_ && now - at_ < RepeatMs;
		at_ = now;
		return again ? Word::None : Word::Loading;
	}
private:
	uint64_t at_ = 0; // when the last message for the game came
};
}
