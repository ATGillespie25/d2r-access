#pragma once

#include "control_phrase.h"

#include <string>
#include <string_view>
#include <utility>
#include <vector>

// The bars of tabs that stand for the acts, in the waypoint window and the quest log. The game keeps all its acts on
// the bar and switches off those not reached (docs/waypoints.md), so what a key can't open there has a name. Pure.
namespace D2RAccess::ActTabs {
// QuestLogPanelExpansion or ...Original, and not QuestLogSpeechPanel, which is a dialogue.
constexpr bool QuestLog(std::string_view panel) { return panel.starts_with("QuestLogPanel"); }
constexpr bool On(std::string_view panel) { return QuestLog(panel) || panel.starts_with("WaypointsPanel"); }

enum class Outcome { Turn, End, Locked };
struct Step { Outcome outcome = Outcome::End; int tab = 0; }; // the act turned to, stayed on, or not reached

// `reached`: every act of the bar, whether the game lets it be opened. `open` is -1 when none is.
inline Step To(const std::vector<bool>& reached, int open, int delta) {
	if (open < 0) open = 0;
	const int next = open + delta;
	if (next < 0 || next >= static_cast<int>(reached.size())) return {Outcome::End, open};
	return {reached[static_cast<size_t>(next)] ? Outcome::Turn : Outcome::Locked, next};
}

// What the key is answered with, for the act called `name`.
inline std::string Answer(const Step& step, std::string name) {
	return ControlPhrase::Say({.name = std::move(name), .enabled = step.outcome != Outcome::Locked});
}
}
