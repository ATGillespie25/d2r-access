#pragma once

#include <functional>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

// When the HUD's monster plate may speak. The game's auto-target hops between
// the monsters of a pack several times a second, naming each one far beyond
// the player's reach (log, 2026-09-29). Pure; docs/entity-cues.md.
namespace D2RAccess::MonsterNames {
// Whether a living enemy of the label's name is on screen; none when the world can't tell.
using OnScreen = std::function<std::optional<bool>(std::string_view label)>;

// Called on every reader poll: Look, then Admit while a monster label is on screen, Absent otherwise.
// A name is said once, and again when all who bore it have left the screen or died and another comes.
class Gate {
public:
	// `distance` and `important` describe the nearest bearer in sight, absent when
	// no unit carries the name; `reach` is absent when the attack reach is unknown.
	// Either absence drops the reach rule and keeps the repeat rule.
	bool Admit(std::string_view label, std::optional<double> distance, bool important, std::optional<double> reach);
	// Forgets the names nobody bears any more. One the world does not know lasts until the plate is empty.
	void Look(const OnScreen& onScreen);
	void Absent() { current_.clear(); empty_ = true; }
	void Reset() { shown_.clear(); Absent(); }
private:
	struct Shown { std::string label; bool borne = false; }; // borne: somebody of that name was seen
	std::vector<Shown> shown_;
	bool empty_ = true; // the plate, at the last poll
	std::string current_; // admitted, and on screen on every poll since
};

// The plate's affix separator dots spoken as a pause: "Demonio • Invoca" -> "Demonio, Invoca".
std::string Speakable(std::string_view label);
}
