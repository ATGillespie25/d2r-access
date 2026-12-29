#pragma once

#include "current_target.h"

#include <D2RLPlugin/api.h>

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

// The game's one current target (current_target.h): the instance, its log lines, what is said when
// it is lost, and the two fighting settings. UI thread only.
namespace D2RAccess::TargetService {
void Register(const D2RL::PluginContext* context);
CurrentTarget::Holder& Held();
// Makes `entity` the target. One the player pointed at is also handed to the beacon.
void Choose(const EntityRadar::Entity& entity, CurrentTarget::Source source, int level);
void Observe(const CurrentTarget::Reading& reading);
void Clear(const char* why);
// What was to be done with `entity` is done: it is the target no longer, if it was.
void Finish(const EntityRadar::Entity& entity, const char* why);
// Logs the target when it changed since the last line; for what changes it by way of Held().
void Log(const char* why);
void Reset() noexcept;
// "Dead, Fallen", "Gone, Small Charm".
std::string LossText(CurrentTarget::Loss loss, const std::string& name);
// An order that sets out for `entity` says its name alone, unless the key that chose it has just said it.
void SayStart(const EntityRadar::Entity& entity);
// The order about to begin takes the place of a skill key that is not to cast any more: SayStart names what it is for
// though it was named before, so that nobody waits for the cast.
void NameNext();
// The order about to begin waited for a skill key: SayStart's name is said behind an unheard death, not over it.
void NameAfterFight();
// The items on the ground, near the player or on the whole level; nothing when they could not be read.
std::optional<std::vector<EntityRadar::Entity>> Items(uint32_t player, uint64_t session, bool wholeLevel);

// Ctrl+S after-kill-nearest: a held attack whose target died goes on to the nearest enemy, or stops.
bool NearestAfterKill();
void SetNearestAfterKill(bool on);
// Ctrl+S keep-distance: a held ranged attack backs away from enemies that come close.
bool KeepsDistance();
void SetKeepsDistance(bool on);
}
