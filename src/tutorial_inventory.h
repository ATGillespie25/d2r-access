#pragma once

#include "tutorial_watch.h"

#include <D2RLPlugin/api.h>

// The tutorial's lesson on the inventory, once something to wear is picked up: finding it there and putting it on.
// UI thread only.
namespace D2RAccess::TutorialService {
// A tutorial begins for the character in play.
void ResetKit();
void WatchKit(const Poll& poll);
// It waits for a calm moment to be told.
bool KitWaits();
// It is being followed through its menus.
bool KitUnderWay();
void TellKit(const D2RL::PluginContext* context);
}
