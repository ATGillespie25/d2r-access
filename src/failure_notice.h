#pragma once

#include <cstdint>
#include <string>
#include <string_view>
#include <utility>

// The game's full-screen failure, "Failed to join game": told once, though the game takes the panel down and opens it
// anew in every frame while it shows. Pure; failure_reader.* reads the panel. docs/multiplayer.md
namespace D2RAccess::FailureNotice {
inline constexpr std::string_view Panel = "FatalErrorPanel";
// Waits for the panel's own words, as nothing signals that it will have none.
inline constexpr uint64_t WordsMs = 500;
// The game's own lines (ui.json), for a panel whose words could not be read.
constexpr std::string_view Key(bool played) { return played ? "strgamefailunknown" : "strgamefailjoin"; }

class Watch {
public:
	// A game is asked for; and it was played.
	void Asked() { played_ = false; }
	void Played() { played_ = true; }
	bool Joined() const { return played_; }

	void Opened(uint64_t now) { if (!since_) since_ = now ? now : 1; }
	bool Open() const { return since_ != 0; }
	// Whether to look for its words still.
	bool Looks() const { return Open() && !read_; }
	// What a look found, when that is to be said.
	std::string Found(std::string words) {
		if (!Looks() || words.empty()) return {};
		read_ = true;
		return words == std::exchange(said_, words) ? std::string{} : words;
	}
	// Whether the game's own line is to stand in now. `gone`: the panel shut.
	bool Owes(uint64_t now, bool gone) const { return Looks() && said_.empty() && (gone || now - since_ >= WordsMs); }
	void Said(std::string line) { said_ = std::move(line); }
	bool Waits(uint64_t now) const { return Looks() && said_.empty() && now < since_ + WordsMs; }
	void Shut() {
		since_ = 0;
		read_ = false;
		said_.clear();
	}

private:
	bool played_ = false, read_ = false;
	uint64_t since_ = 0;
	std::string said_;
};
}
