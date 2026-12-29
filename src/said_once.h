#pragma once

#include <algorithm>
#include <cstdint>
#include <string>
#include <string_view>

// Two readers can come upon one name within a few updates of each other: the cursor and the game's own message,
// the focus's reader and the cursor that lands where the focus already is. The second to come leaves the name out.
// Pure; ScreenReader::LastAnswer gives what was said last.
namespace D2RAccess::SaidOnce {
struct Answer { std::string text; uint64_t at = 0; };

// MEASURED 2026-12-27: 0 to 35 ms between two readers, 168 before the cursor landed on a menu that had opened.
// Policy: the time a place may go unnamed (MenuCursorService's SilenceMs), too short to ask twice in.
inline constexpr uint64_t WindowMs = 450;

// Whether `words` are `name`, or begin with it and go on to its role or state: "Return to Game, button". Two readers
// join the lines of one row each in their own way, "trialsorc, Level 3" and "trialsorc. Level 3", which is no difference.
constexpr bool Leads(std::string_view words, std::string_view name) {
	constexpr std::string_view Ends = ",.\r\n", Joins = ",.\r\n ";
	const auto skip = [Joins](std::string_view text, size_t at) { return std::min(text.find_first_not_of(Joins, at), text.size()); };
	size_t at = skip(words, 0);
	const size_t begin = skip(name, 0);
	if (begin == name.size()) return false;
	for (size_t i = begin; i < name.size();) {
		if (Joins.find(name[i]) == std::string_view::npos) {
			if (at == words.size() || words[at++] != name[i++]) return false;
			continue;
		}
		i = skip(name, i);
		if (i == name.size()) break;
		if (at == words.size() || Joins.find(words[at]) == std::string_view::npos) return false;
		at = skip(words, at);
	}
	return at == words.size() || Ends.find(words[at]) != std::string_view::npos;
}
// Whether `words` end with `name` as a part of its own: "Akara. talk" says "talk".
constexpr bool Closes(std::string_view words, std::string_view name) {
	if (name.empty() || words.size() <= name.size() || !words.ends_with(name)) return false;
	const std::string_view before = words.substr(0, words.size() - name.size());
	return before.ends_with(". ") || before.ends_with('\n');
}
constexpr bool Covers(std::string_view said, uint64_t at, std::string_view name, uint64_t now) {
	return at && now - at <= WindowMs && Leads(said, name);
}
inline bool Covers(const Answer& last, std::string_view name, uint64_t now) { return Covers(last.text, last.at, name, now); }

// How the cursor came to a place: by a step of the player's, as the menu it is in opened, back to it as what covered it
// closed, or by staying put while an item was laid down there. The game's focus can be there first in the last three, and
// its reader has named the place already: the Chronicle's button and the character under the exit question were said twice.
enum class Arrival : uint8_t { Step, Entered, Returned, Stayed };
// An item laid down is named by the focus's readout, which is queued and never an answer (MEASURED 2026-12-27: 100 ms
// before the cursor was placed again).
inline bool Named(Arrival arrival, const Answer& answer, const Answer& readout, std::string_view name, uint64_t now) {
	const bool answered = arrival == Arrival::Entered || arrival == Arrival::Returned;
	const bool readOut = arrival == Arrival::Stayed || arrival == Arrival::Returned;
	// A menu that opens has its title and first choice said as one phrase.
	const bool closed = arrival == Arrival::Entered && answer.at && now - answer.at <= WindowMs && Closes(answer.text, name);
	return closed || (answered && Covers(answer, name, now)) || (readOut && Covers(readout, name, now));
}

// A tooltip without the heading that only repeats the control's name: "Hardcore", then what it means.
constexpr std::string_view WithoutHeading(std::string_view tooltip, std::string_view name) {
	if (name.empty() || !tooltip.starts_with(name)) return tooltip;
	const std::string_view rest = tooltip.substr(name.size());
	if (!rest.empty() && rest.front() != '\r' && rest.front() != '\n') return tooltip;
	const size_t text = rest.find_first_not_of("\r\n ");
	return text == std::string_view::npos ? std::string_view{} : rest.substr(text);
}
}
