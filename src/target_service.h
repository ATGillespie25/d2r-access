#pragma once

#include "current_target.h"
#include "news.h"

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
// Makes `entity` the target.
void Choose(const EntityModel::Entity& entity, CurrentTarget::Source source);
void Observe(const CurrentTarget::Reading& reading);
void Clear(const char* why);
// What was to be done with `entity` is done: it is the target no longer, if it was. A member of a living pack is left.
void Finish(const EntityModel::Entity& entity, const char* why);
// Logs the target when it changed since the last line; for what changes it by way of Held().
void Log(const char* why);
void Reset() noexcept;
// "Dead, Fallen", "Gone, Small Charm".
std::string LossText(CurrentTarget::Loss loss, const std::string& name);
// It has just been named, by whatever line.
void Named(const EntityModel::Entity& entity);
// Whether its name begins the last line said, a moment ago: what is said of it now goes without.
bool JustNamed(const EntityModel::Entity& entity);
// An order that sets out for `entity` says its name alone, unless it was just named.
void SayStart(const EntityModel::Entity& entity);
// The same as a fact, if the player has not turned to another by the time it can be told.
void NoteStart(const EntityModel::Entity& entity);
// What came of an order for it, in a format such as "Picked up, %s": "Picked up" when it was just named.
std::string OutcomeText(const EntityModel::Entity& entity, const char* format);
// The same as a fact, worded when it is told.
void NoteOutcome(const EntityModel::Entity& entity, const char* format, News::Kind kind = News::Kind::Outcome);
// The order about to begin takes the place of a skill key that is not to cast any more: SayStart names what it is for
// though it was named before, so that nobody waits for the cast.
void NameNext();
// The items on the ground, near the player or on the whole level; nothing when they could not be read.
std::optional<std::vector<EntityModel::Entity>> Items(uint32_t player, uint64_t session, bool wholeLevel);

// Ctrl+S after-kill-nearest: a held attack whose target died goes on to the nearest enemy, or stops.
bool NearestAfterKill();
void SetNearestAfterKill(bool on);
// Ctrl+S keep-distance: a held ranged attack backs away from enemies that come close.
bool KeepsDistance();
void SetKeepsDistance(bool on);
}
