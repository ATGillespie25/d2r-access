#pragma once

#include "situation_command.h"

#include <D2RLPlugin/api.h>

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

// Makes one set-up (situation_command.h) at a time and waits until the game shows it. It knows nobody who asks and has
// no words: a test's driver makes an answer of the outcome. UI thread only. docs/background/set-ups.md#set-ups
namespace D2RAccess::SituationService {
enum class Result : uint8_t {
	Made,
	Refused,  // nothing was done
	NotTaken, // another is under way
	NotSeen,  // done as asked, and the game never showed it
	Unknown,  // the game ended first
};
enum class Why : uint8_t {
	None,
	Gate,        // no test, or another mod; `said` is the gate's reason
	NotPlaying,  // a menu, a loading screen or no game
	Dead,
	Town,        // monsters and clearing
	Guest,       // the game does not run on this computer
	Others,      // other players, or the roster can't be read
	NoWorld,     // what is needed can't be read
	NoSpot,      // no open ground there
	UnknownItem,
	UnknownLevel,
	SharedName,  // of several levels, in `levels`
	Console,     // the loader's console; `said` is its reason
	Item,        // the loader made no item; `said` is its reason
};
struct Outcome {
	SituationCommand::Setup setup;
	Result result = Result::Unknown;
	Why why = Why::None;
	std::string said;
	SituationCommand::Verdict verdict;
	std::vector<int> levels;
};

// False while another is under way, and then nothing changes. Else Take has an outcome, at once or in a later update.
bool Ask(const D2RL::PluginContext* context, const SituationCommand::Setup& setup);
bool Underway();
std::optional<Outcome> Take();
// Each update.
void Tick(const D2RL::PluginContext* context);
// Once every service has had its turn: does what is due. What it changes is another world than the one they began with.
void Act(const D2RL::PluginContext* context);
// Drops what is under way. What still runs on the game's thread finds it gone.
void Forget();

// How long a set-up may take to show, counted in turns of the game's own thread and updates of the mod, never in seconds.
// Life, points, monsters and warps showed 1 or 2 updates after the call, items on the ground after 6, at about 7 updates a
// second (docs/engine-facts.md#the-loaders-cheats). It is judged no sooner than twice the longest of these, so that what
// was so before the call does not pass for it.
inline constexpr unsigned LeastTurns = 2, LeastUpdates = 12;
// And given up once both have passed: several times that, for 60 updates a second, where none of it was measured.
inline constexpr unsigned MostTurns = 50, MostUpdates = 120;
}
