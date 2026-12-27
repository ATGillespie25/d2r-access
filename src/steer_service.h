#pragma once

#include "direction_frame.h"
#include "play_lifecycle.h"
#include "play_requests.h"
#include "play_scene.h"
#include "radar.h"

#include <D2RLPlugin/api.h>

#include <cstdint>
#include <optional>

// The keys that move the character for as long as they are held: the arrows, W toward the current target, S away
// from the enemies (back_away.h). They know no key: Command::Toward and Command::Away are held by whatever
// device holds them. Which of them and the arrows has the character is SteerKeys' to say. UI thread only,
// unless said. docs/back-away.md
namespace D2RAccess::SteerService {
using Play::Lifecycle;

void Register(const D2RL::PluginContext* context);
void Reset() noexcept;

// ---- every update, in this order ----
// The arrows that count of those `down`. `plays`: the keys are play's, not a menu's or a text's.
DirectionFrame::Arrows Count(DirectionFrame::Arrows down, bool plays);
// Takes in the keys that are down. True when the arrows have the character: they are held, and neither W nor S
// was pressed after them. Out of play every key held is let go of, until it is pressed again,
// and a character that W or S had on its way is stopped.
bool ArrowsTurn(DirectionFrame::Arrows arrows, Play::Requests& requests, bool inPlay, uint64_t now);
// The arrows' turn: what they were pressed after ends, what was pressed after them is waited for, and else a step the
// way they point, when one is due. True when the character was sent. `casting`: as for Take.
bool Arrows(const Lifecycle& state, bool casting, uint64_t now);
// The command taken in this update, before it is carried out: an order goes before the arrows already held.
void Pressed(Play::Command command);
// Whether the character is about such an order: an arrow that comes up stops nothing then.
bool Ordered();
// After what the other keys began: W or S takes the character, gets it back once something else is done
// with it, or lets go of it.
// `casting`: a cast is under way, and an order to walk would be lost.
void Take(const Lifecycle& state, bool casting, uint64_t now);
void Look(const Lifecycle& state, uint64_t now); // in its mode, when due

// W, S or an arrow went down since the last time this was asked, in play.
bool TookPress();
// The stop key: what is held does nothing more until it is pressed again.
void Drop();
// Once after a hold ended that had cut a held fight short: that one, if its key is still held, goes on.
bool GaveBack();
// Holds a command for a moment, for the console. Any thread.
void Try(Play::Command hold);

// The way S would go now, as a unit world vector, for a Teleport while it is held: along the ground when
// there is ground, else straight over what shuts the player in. Nothing when there is nothing to back
// away from. Orders nothing, says nothing, remembers nothing; `scene` is any fresh look.
std::optional<Radar::Position> AwayWay(const Lifecycle& state, const Play::Scene& scene);
}
