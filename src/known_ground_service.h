#pragma once

#include "native_rooms.h"
#include "radar.h"

#include <D2RLPlugin/api.h>

#include <vector>

// The ground walks may cross (known_ground.h), kept from the game: which rooms have been on the
// player's own screen, and where the party's other members stood (party_trail.h). UI thread only.
// docs/exploration.md#known-ground
namespace D2RAccess::KnownGroundService {
void Register(const D2RL::PluginContext* context);
void Reset();
// Follows the player and their friends, four times a second in play.
void Tick();
// The player forgot a level's exploration (Shift+O): their screens' rooms and their friends' go too.
void Forget(int level);

// The rooms of `level`, whose rooms are `rooms`, that friends have had on their screens this game.
std::vector<NativeRooms::Room> FriendRooms(int level, const std::vector<NativeRooms::Room>& rooms);
// Those of them the player, standing at `player`, has not explored too.
std::vector<NativeRooms::Room> FriendsOnly(int level, const std::vector<NativeRooms::Room>& rooms, Radar::Position player);
}
