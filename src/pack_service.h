#pragma once

#include "combat_target.h"
#include "entity_model.h"
#include "play_command.h"
#include "play_lifecycle.h"
#include "play_scene.h"
#include "collision_world.h"

#include <D2RLPlugin/api.h>

#include <cstdint>
#include <optional>
#include <span>

// The pack chosen by B or Ctrl+B: who belongs to it, which of them is aimed at and the pass over the packs (pack.h).
// The aim is the current target, with Source::Pack, and TargetService alone holds it: the pack lasts only while the
// target is that. UI thread only. docs/current-target.md#packs
namespace D2RAccess::PackService {
void Register(const D2RL::PluginContext* context);
// Carries out B, Shift+B or Ctrl+B; false when the command is none of them.
bool Run(const Play::Lifecycle& state, Play::Command command);
// Every update in play, before KillNotice::Tick: looks at a pack held while no fight does.
void Tick(const Play::Lifecycle& state, uint64_t now);
// Brings the pack and its aim up to `scene`, before an order is given. `ranked`: the monsters on screen, nearest first.
// `mayChange`: no order is under way and the character is free. `decisive`: the player acts now. True when the pack
// ended here: all dead or lost.
bool Follow(const Play::Scene& scene, std::span<const CombatTarget::Candidate> ranked, bool mayChange,
	const CombatTarget::Reach& reach = {true, CombatTarget::RangedReach, std::nullopt}, bool decisive = false);
// The target is a pack's and members are left.
bool Active();
// A member of the pack the target is of, alive or just dead.
bool Holds(uint32_t enemy);
// A member of a pack that has had more than one: an order at it names no one, for the pack was named when it was chosen.
bool InCrowd(uint32_t enemy);
// A member is on the game's list of the dead that the pack has yet to notice; a test's settle waits for it.
bool Owes();
// Whether its death goes untold: an ordinary member, and not the boss, of a pack that has had more than one.
bool Silences(const EntityModel::Entity& enemy);
// How many packs have ended by death or loss: a held attack that sees it rise stops.
uint64_t Ends();
// Where a skill that lands on ground is cast, when it reaches round the spot; nothing: at the monster.
std::optional<CollisionWorld::Position> Spot(const Play::Scene& scene, int skill);
// Says what is left of the pack, for Home and backslash; false when the target is no pack's.
bool Say(const Play::Lifecycle& state);
void Reset() noexcept;
}
