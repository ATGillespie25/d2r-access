#pragma once

#include "entity_model.h"
#include "known_ground.h"
#include "level_route.h"
#include "native_rooms.h"
#include "play_lifecycle.h"
#include "collision_world.h"

#include <D2RLPlugin/api.h>

#include <functional>
#include <optional>
#include <vector>

// The ground walks may cross (known_ground.h), kept from the game: which rooms have been on the
// player's own screen, and where the party's other members stood (party_trail.h). UI thread only.
// docs/exploration.md#known-ground
namespace D2RAccess::Play { struct Errand; }
namespace D2RAccess::KnownGroundService {
void Register(const D2RL::PluginContext* context);
void Reset();
// Follows the player and their friends, four times a second in play.
void Tick();
// The player forgot a level's exploration (Shift+O): their screens' rooms and their friends' go too.
void Forget(int level);

// The setting `walk-unseen`: walks cross unexplored ground as well, as they did before there was a limit.
bool WalksUnseen();
void SetWalksUnseen(bool on);
// Takes the ground the player does not know out of a walk's world, read and learnt whole (LevelMemory::Limit),
// so nothing on it leads the walk or turns it. Towards a player the walk may still head into it, and towards
// an unknown room into that room: what closes it is met once it is on screen. The world
// stays as it is when the walk is not limited, or when what is known could not be read, which is logged. A walk
// that begins so stays free until it ends.
void Limit(const Play::Lifecycle& state, CollisionWorld::World& world, const Play::Errand& errand);
// The rooms a walk begun now could enter, explored ones among them, where `world`, as read, has the player.
// Rooms a walk was refused are left out until another room is known.
// Nothing when walks are not limited: then every room is as good as another.
std::optional<KnownGround::Ids> Enterable(const Play::Lifecycle& state, const CollisionWorld::World& world);
// Says that a walk in `world` gets no way to `target`, or to anywhere on `border`. "No known way" is for one
// cut off in that world; where unknown ground may be all that is in the way, the unexplored place to enter
// nearest the target follows, and the next H names it (JumpService::Suggest). Else a door or a thing on
// known ground is in the way: "Blocked", and what it is and where, when it can be told.
void SayNoWay(const Play::Lifecycle& state, const CollisionWorld::World& world, const EntityModel::Entity& target,
	const std::optional<LevelRoute::Area>& border, bool asked = true); // `asked`: to answer a key, not on the way

// Whether ground near a player at `player` has been seen: on their own screen this game (seen_ground.h), in a room
// a friend has had on theirs, or in one the player stood in during an earlier game. S prefers it, and nothing is
// closed by it (back_away.h). Empty when the level's rooms can't be read.
std::function<bool(CollisionWorld::Position)> SeenBefore(const Play::Lifecycle& state, CollisionWorld::Position player);

// The rooms of `level`, whose rooms are `rooms`, that friends have had on their screens this game.
std::vector<NativeRooms::Room> FriendRooms(int level, const std::vector<NativeRooms::Room>& rooms);
// Those of them the player, standing at `player`, has not explored too.
std::vector<NativeRooms::Room> FriendsOnly(int level, const std::vector<NativeRooms::Room>& rooms, CollisionWorld::Position player);
}
