#pragma once

#include "entity_model.h"
#include "play_lifecycle.h"
#include "collision_world.h"
#include "tutorial.h"

#include <D2RLPlugin/api.h>

#include <string_view>
#include <vector>

// What the tutorial sees of the game: the states and signals its steps wait for, and the lessons the world
// brings by itself (a waypoint's menu, a shop, gold). Keeps what it has told until ResetWorld. UI thread only.
namespace D2RAccess::TutorialService {
// One look at the game for all watchers. The units are read at most once, for the first watcher that asks.
struct Poll {
	const D2RL::PluginContext* context = nullptr;
	Play::Lifecycle state;
	Tutorial::Step step = Tutorial::Step::Finished; // the current one
	Tutorial::Signals states = 0;
	bool looked = false, seen = false;
	CollisionWorld::World world{};
	std::vector<EntityModel::Entity> entities{};
};

// What holds now: where the player is and how far the Den of Evil's quest has come.
Tutorial::Signals States(const D2RL::PluginContext* context, const Play::Lifecycle& state);
void WatchWorld(Poll& poll);
// Unread counts as not calm: the lesson never starts on a guess.
bool EnemyNear(Poll& poll);
bool PanelOpen(std::string_view prefix);

// Gold was taken, and its lesson waits for calm.
bool GoldWaits();
void TellGold(const D2RL::PluginContext* context);
// The shop's step says the shop's lesson in the next shop, even if a shop had it before.
void ShopAgain();

// A tutorial begins for the character in play.
void ResetWorld();
void ForgetQuestLog();
}
