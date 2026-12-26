#pragma once

#include "native_actions.h"
#include "play_lifecycle.h"
#include "skill_aim.h"

#include <D2RLPlugin/api.h>

#include <cstdint>

// One cast that needs no fight: a hop, a corpse's skill, an armour, a summons. The skill is in `hand`
// already. Each says why when nothing is cast. UI thread only. docs/skill-hotkeys.md
namespace D2RAccess::CastService {
using Play::Lifecycle;

void Register(const D2RL::PluginContext* context);
// Whether the game was given the cast. `aim` is any but Go::Fight, which is CombatService's. `first`:
// not a repeat of a held key, so its outcome is watched for.
bool Cast(const Lifecycle& state, NativeActions::Hand hand, int skill, const SkillAim::Aim& aim, bool first, uint64_t now);
// The skill at the nearest usable corpse on screen, as the pointer or the pad's aim would: the game
// casts nothing at a bare cell.
bool OnCorpse(const Lifecycle& state, NativeActions::Hand hand, int skill);
}
