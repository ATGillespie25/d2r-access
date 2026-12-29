#pragma once

#include "input_direction.h"

#include <optional>
#include <string_view>

// The popup shows a window of rows: once the highlight reaches the last
// visible row the list scrolls under a still indicator, so the option index is
// the visible row plus how far the list has scrolled.
// Pure.
namespace D2RAccess::PopupScroll {
// The visible slot a popup row stands in, from its name: the game clones one row per visible slot, "ListItem0" up.
std::optional<int> SlotOf(std::string_view name);

struct Tracker {
	std::optional<int> visibleRow; // row under the indicator when it was read
	int scrollOffset = 0;

	// Fallback option index, tracking the list's scroll from the presses: the
	// popup is taken as unscrolled when it opens; afterwards every scroll input
	// the game reported either moved the highlight one row or, when the
	// highlight was already at the edge, scrolled the list by one. So the inputs
	// not accounted for by the highlight's movement are the rows scrolled. A
	// highlight that moved against the pressed direction wrapped around.
	// `count` is the number of options, when known; `inputs` the scroll inputs since the last call.
	int Option(int row, std::optional<int> count, InputDirection::Vertical direction, int inputs);
};
}
