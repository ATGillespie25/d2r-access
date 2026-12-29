#pragma once
#include "ground_item_layout.h"
#include "collision_world.h"
#include <cstddef>
#include <cstdint>
#include <string>
#include <unordered_set>

// The guarded reads the parts of the entity reader share: where a unit stands, whose level a room is, what the
// game's tables call a level. Nothing here is kept but the names' own caches.
namespace D2RAccess::NativeEntities {
struct Tables {
	uintptr_t monsters = 0, objects = 0, levels = 0;
	uint64_t monsterCount = 0, objectCount = 0, levelCount = 0;
	const std::unordered_set<std::string>* levelKeys = nullptr; // every LevelName / LevelWarp key
};
// Work bound for a walk through a level's loaded rooms, the same as the collision walk (native_world.cpp).
inline constexpr size_t MaxLoadedRooms = 256;

// A unit's inventory as getter 0x34A360 returns it: +0x90, or +0x98 while the
// +0xA0 owner reference counts at +8. False when a read fails; null is no inventory.
bool InventoryOf(uintptr_t unit, uintptr_t& inventory);
// A bounded, printable C string at `address`; empty when unreadable or garbage.
std::string CString(uintptr_t address, size_t maxBytes);
// Where a unit stands, by a player's or a monster's path or by an object's; false when it is not in `room`.
bool DynamicPosition(uintptr_t unit, uintptr_t room, CollisionWorld::Position& position);
bool StaticPosition(uintptr_t unit, uintptr_t room, CollisionWorld::Position& position);
// The Level a room belongs to (Room1 -> RoomEx -> Level); null when unreadable.
uintptr_t RoomLevel(uintptr_t room);
// The Levels table is static game data: its key set is rebuilt only when the table moves.
const std::unordered_set<std::string>& LevelKeys(uintptr_t levels, uint64_t count);
// The level an object named after one leads to: the row whose LevelName, else LevelWarp, is its key.
uint32_t LevelNamed(const Tables& tables, const std::string& key);
// Localized Levels text for a level id: its plain name or its "To The ..." warp caption.
std::string LevelKey(const Tables& tables, uint32_t levelId, size_t keyOffset);
std::string LevelText(const Tables& tables, uint32_t levelId, size_t keyOffset);
// The placeholder label every unnamed MonStats row shares, in the player's
// language. The string tables load after the plugin and reload when the text
// language changes in the menus, so it is resolved again after either.
const std::string& PlaceholderName();
}
