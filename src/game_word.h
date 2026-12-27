#pragma once

#include <cstdint>
#include <string>
#include <string_view>

// What the game wrote over the world that is no unit's name, "You feel healthy." as a shrine is used, and
// whether it already tells what came of an order. Pure; WorldLabelReader keeps the one of the live game.
namespace D2RAccess {
class GameWord {
public:
	void Said(std::string_view text, uint64_t now) { text_ = text; at_ = now; }
	void Reset() { text_.clear(); at_ = 0; }
	// Said since the order at `ordered` to use `name`. A line that holds the name is only its label.
	bool Tells(std::string_view name, uint64_t ordered) const {
		return at_ && at_ >= ordered && !text_.empty() && (name.empty() || text_.find(name) == std::string::npos);
	}
private:
	std::string text_;
	uint64_t at_ = 0;
};
}
