#include "popup_scroll.h"

#include <algorithm>
#include <charconv>
#include <cstdlib>

namespace D2RAccess::PopupScroll {
std::optional<int> SlotOf(std::string_view name) {
	constexpr std::string_view Row = "ListItem";
	if (!name.starts_with(Row)) return std::nullopt;
	name.remove_prefix(Row.size());
	int slot = 0;
	const auto [end, error] = std::from_chars(name.data(), name.data() + name.size(), slot);
	if (error != std::errc{} || end != name.data() + name.size() || slot < 0) return std::nullopt;
	return slot;
}

int Tracker::Option(int row, std::optional<int> count, InputDirection::Vertical direction, int inputs) {
	if (!visibleRow) {
		scrollOffset = 0;
	} else if (direction == InputDirection::Vertical::Down && row < *visibleRow) {
		scrollOffset = 0; // wrapped to the top
	} else if (direction == InputDirection::Vertical::Up && row > *visibleRow && count) {
		scrollOffset = *count - 1 - row; // wrapped to the bottom
	} else {
		const int moved    = std::abs(row - *visibleRow);
		const int scrolled = std::max(0, inputs - moved);
		if (direction == InputDirection::Vertical::Down) {
			scrollOffset += scrolled;
		} else if (direction == InputDirection::Vertical::Up) {
			scrollOffset -= scrolled;
		}
	}
	scrollOffset = std::max(0, scrollOffset);
	if (count) {
		scrollOffset = std::min(scrollOffset, std::max(0, *count - 1 - row));
	}
	visibleRow = row;
	return row + scrollOffset;
}
}
