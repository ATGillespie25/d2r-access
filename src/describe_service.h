#pragma once

#include "play_command.h"
#include "play_lifecycle.h"

#include <D2RLPlugin/api.h>

// What the describe key says (the owner, 2027-01-01): of the current target, and with a skill key of that slot's skill.
// UI thread only.
namespace D2RAccess::DescribeService {
// Ctrl+S `describe-key`, on: the describe key works in play. In a menu it reads as J does, whatever this says.
void Register(const D2RL::PluginContext* context);
bool Enabled();
void SetEnabled(bool on);
// Answers Describe and DescribeSkill1..8; false for any other command.
bool Handle(const Play::Lifecycle& state, bool inPlay, Play::Command command);
}
