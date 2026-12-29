#include "native_entities_reads.h"
#include "entity_layout.h"
#include "localization.h"
#include "native_memory.h"
#include "speech_strings.h"
#include "ui_text.h"
#include <algorithm>
#include <array>
#include <utility>

namespace D2RAccess::NativeEntities {
namespace {
using namespace EntityLayout;
using GroundItemLayout::UnitPath, GroundItemLayout::StaticX, GroundItemLayout::StaticY, GroundItemLayout::PositionScale;
using NativeMemory::Peek;
}

bool InventoryOf(uintptr_t unit, uintptr_t& inventory) {
	uintptr_t ownerRef = 0;
	if (!Peek(unit + UnitInventoryRef, ownerRef) || !Peek(unit + UnitInventory, inventory)) return false;
	if (!ownerRef) return true;
	uint32_t references = 0;
	uintptr_t owned = 0;
	if (!Peek(ownerRef + InventoryRefCount, references)) return false;
	if (references && !Peek(unit + UnitOwnedInventory, owned)) return false;
	if (references && owned) inventory = owned;
	return true;
}
std::string CString(uintptr_t address, size_t maxBytes) {
	std::string text;
	if (!address) return text;
	std::array<char, MaxNameBytes> buffer{};
	maxBytes = std::min(maxBytes, buffer.size());
	// Read byte by byte: the string may end right before an unmapped page.
	for (size_t i = 0; i < maxBytes; ++i) {
		char c = 0;
		if (!Peek(address + i, c)) return {};
		if (c == '\0') return text;
		if (static_cast<unsigned char>(c) < 0x20) return {};
		text.push_back(c);
	}
	return {}; // unterminated within the bound: not a name
}
bool DynamicPosition(uintptr_t unit, uintptr_t room, CollisionWorld::Position& position) {
	uintptr_t path = 0, pathRoom = 0;
	std::array<uint32_t, 2> packed{};
	if (!Peek(unit + UnitPath, path) || !path || !Peek(path + PathRoom, pathRoom) || pathRoom != room || !Peek(path, packed)) return false;
	position = {packed[0] / PositionScale, packed[1] / PositionScale};
	return true;
}
bool StaticPosition(uintptr_t unit, uintptr_t room, CollisionWorld::Position& position) {
	uintptr_t path = 0, pathRoom = 0;
	int x = 0, y = 0;
	if (!Peek(unit + UnitPath, path) || !path || !Peek(path, pathRoom) || pathRoom != room
		|| !Peek(path + StaticX, x) || !Peek(path + StaticY, y) || x < 0 || y < 0 || x > UINT16_MAX || y > UINT16_MAX) return false;
	position = {static_cast<double>(x), static_cast<double>(y)};
	return true;
}
const std::unordered_set<std::string>& LevelKeys(uintptr_t levels, uint64_t count) {
	static uintptr_t cachedTable = 0;
	static uint64_t cachedCount = 0;
	static std::unordered_set<std::string> keys;
	if (levels == cachedTable && count == cachedCount) return keys;
	keys.clear();
	for (uint64_t i = 0; i < count; ++i)
		for (const auto offset : {LevelNameKey, LevelWarpKey}) {
			auto key = CString(levels + i * LevelStride + offset, MaxLevelKeyBytes);
			if (!key.empty()) keys.insert(std::move(key));
		}
	cachedTable = levels; cachedCount = count;
	return keys;
}
uint32_t LevelNamed(const Tables& tables, const std::string& key) {
	for (const auto offset : {LevelNameKey, LevelWarpKey})
		for (uint64_t id = 1; id < tables.levelCount; ++id)
			if (CString(tables.levels + id * LevelStride + offset, MaxLevelKeyBytes) == key) return static_cast<uint32_t>(id);
	return 0;
}
const std::string& PlaceholderName() {
	static std::string cached;
	static Strings::Language language = Strings::Selected();
	if (cached.empty() || language != Strings::Selected()) {
		cached = UiText::Clean(Localization::Text(PlaceholderNameKey));
		language = Strings::Selected();
	}
	return cached;
}
std::string LevelKey(const Tables& tables, uint32_t levelId, size_t keyOffset) {
	if (!tables.levels || levelId >= tables.levelCount) return {};
	return CString(tables.levels + levelId * LevelStride + keyOffset, MaxLevelKeyBytes);
}
std::string LevelText(const Tables& tables, uint32_t levelId, size_t keyOffset) {
	const auto key = LevelKey(tables, levelId, keyOffset);
	return key.empty() ? std::string{} : UiText::Clean(Localization::Text(key));
}
uintptr_t RoomLevel(uintptr_t room) {
	uintptr_t extended = 0, level = 0;
	if (!Peek(room + RoomExtended, extended) || !extended || !Peek(extended + ExtendedLevel, level)) return 0;
	return level;
}
}
