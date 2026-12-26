#include "popup_scroll.h"

#include <algorithm>
#include <cstdlib>

namespace D2RAccess::PopupScroll {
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
