#pragma once

#include "tutorial_watch.h"

#include <D2RLPlugin/api.h>

// The tutorial's lesson on what a level brings: the character sheet, its points, the skill tree and its point.
// UI thread only.
namespace D2RAccess::TutorialService {
// A tutorial begins for the character in play.
void ResetLevelUp();
void WatchLevelUp(const Poll& poll);
// It waits for a calm moment to be told.
bool LevelUpWaits();
// It is being followed through its menus.
bool LevelUpUnderWay();
void TellLevelUp(const D2RL::PluginContext* context);
}
