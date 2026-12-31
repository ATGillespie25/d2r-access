#pragma once

#include <cstddef>
#include <optional>
#include <span>

// Which scroll bar is a list's, where a panel draws several lists and only one too long for its frame shows a bar. Pure.
namespace D2RAccess::ListBars {
// From side to side, as drawn.
struct Span { int left = 0, right = 0; };

constexpr int Gap(const Span& list, int bar) { return bar < list.left ? list.left - bar : bar > list.right ? bar - list.right : 0; }

// Of `bars`, each by its left edge, the one nearest the right edge of `lists[list]`, but none that is nearer to a list
// beside it: the games of the multiplayer window were measured through the frame of the players' list, and were
// "unavailable" (2026-12-30). Lists one inside the other share a bar.
inline std::optional<size_t> BarOf(std::span<const Span> lists, size_t list, std::span<const int> bars) {
	const Span& mine = lists[list];
	std::optional<size_t> found;
	for (size_t i = 0; i < bars.size(); ++i) {
		bool another = false;
		for (const Span& other : lists)
			another = another || ((other.right <= mine.left || other.left >= mine.right) && Gap(other, bars[i]) < Gap(mine, bars[i]));
		const auto apart = [&](size_t bar) { return bars[bar] < mine.right ? mine.right - bars[bar] : bars[bar] - mine.right; };
		if (!another && (!found || apart(i) < apart(*found))) found = i;
	}
	return found;
}
}
