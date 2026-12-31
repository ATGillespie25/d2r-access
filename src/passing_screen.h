#pragma once

#include <cstdint>
#include <string_view>

// The game's own "please wait" box, BlockingPanel, which holds whatever it waits for. On the way to the main
// menu it says "Connecting to Battle.net" for a moment, though the loader keeps the game offline. It is
// read only once it has stayed, as a wait the player sits through does. Pure.
namespace D2RAccess::PassingScreen {
inline constexpr std::string_view Panel = "BlockingPanel";
// MEASURED 2026-12-27: 18 ms at each of three starts. Policy: as long as a silence begins to ask what is wrong.
inline constexpr uint64_t StaysMs = 1000;

class Watch {
public:
	enum class Word : uint8_t { Read, Wait, Passed }; // Passed: another panel now, and the box went unread
	Word Note(std::string_view active, uint64_t now) {
		if (active != Panel) {
			const bool passed = since_ && !read_;
			since_ = 0;
			read_ = false;
			return passed ? Word::Passed : Word::Read;
		}
		if (!since_) since_ = now ? now : 1;
		read_ = read_ || now - since_ >= StaysMs;
		return read_ ? Word::Read : Word::Wait;
	}
	bool Waits(uint64_t now) const { return since_ && !read_ && now < since_ + StaysMs; }
private:
	uint64_t since_ = 0;
	bool read_ = false;
};
}
