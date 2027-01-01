#include "native_object_use.h"

#include "async_log.h"
#include "entity_layout.h"
#include "ground_item_layout.h"
#include "layout_check.h"
#include "native_ground_items.h"
#include "native_memory.h"

#include <windows.h>

namespace D2RAccess::NativeObjectUse {
namespace {
using NativeMemory::Peek;
// READ in the image of 3.4.95041. What a click on an object asks before it sends the use (0x101B45): InReach(player,
// object) != 0 and Barred(player, object, mask) == 0. Gap is the distance between the two footprints (melee_rule.h).
constexpr uintptr_t InReachRva = 0x34BC90, BarredRva = 0x350550, GapRva = 0x325140, UnitById = 0x9A5D0;
constexpr uint32_t ClickMask = 0x804; // the click's own: MISSILE_BARRIER | DOOR (docs/collision-semantics.md)
struct Evidence { uintptr_t rva; size_t size; uint64_t hash; };
constexpr Evidence Checks[] = {
	{InReachRva, 324, 0x2CDF3E2D5B9784BBULL},
	{0x34BDE0, 377, 0x34395A9EFAEB71E5ULL}, // its rectangle
	{GapRva, 185, 0xD786F6C28FEFFF45ULL},
	{0x325200, 353, 0xE5509FE4AD5F9F70ULL}, // the gap itself
	{BarredRva, 536, 0x9FF25B5961F44604ULL},
	{0x351720, 219, 0x521057A02C3898BCULL}, // moves the line's ends out of the two footprints
	{0x363F20, 2001, 0xBD7EE23D7445150DULL}, // the line over the cells
	{0x342240, 634, 0x3603585367248B8CULL}, // takes a footprint off the floor while the line is drawn
	{0x3412F0, 552, 0xAE198DC76F7D5165ULL}, // and puts it back
	{UnitById, 33, 0x673F574CCEEDB47EULL},
};
// ObjectData +0 points at the objects.txt row (0x3481E0); the sign of the byte at +8 makes a chest's label "Locked Chest".
constexpr size_t ObjectRow = 0, ObjectLock = 8, RowLockable = 0x12F; // docs/entity-units-re.md
constexpr uint8_t LockedBit = 0x80;

const D2RL::PluginContext* g_context = nullptr;
uintptr_t g_base = 0; // 0: the two tests can't be asked

struct Tests { int reach = -1, barred = -1, gap = -1; };
uintptr_t Find(uint32_t id) noexcept {
	__try { return reinterpret_cast<uintptr_t(*)(uint32_t, uint32_t)>(g_base + UnitById)(id, EntityLayout::ObjectType); }
	__except (EXCEPTION_EXECUTE_HANDLER) { return 0; }
}
Tests Test(uintptr_t player, uintptr_t object) noexcept {
	Tests tests;
	__try {
		tests.gap = reinterpret_cast<int(*)(uintptr_t, uintptr_t)>(g_base + GapRva)(player, object);
		tests.reach = reinterpret_cast<int(*)(uintptr_t, uintptr_t)>(g_base + InReachRva)(player, object);
		tests.barred = reinterpret_cast<int(*)(uintptr_t, uintptr_t, uint32_t)>(g_base + BarredRva)(player, object, ClickMask);
	} __except (EXCEPTION_EXECUTE_HANDLER) { g_base = 0; }
	return tests;
}
}

void Initialize(const D2RL::PluginContext* context) {
	g_context = context;
	g_base = LayoutCheck::Verify(context, context->exeBase, Checks, "object-use", "whether the game takes a use is judged by our own copy of its reach alone") ? context->exeBase : 0;
}

Answer Ask(uint32_t id) noexcept {
	uintptr_t player = 0, tables = 0;
	const uintptr_t object = g_base && NativeGroundItems::RuntimeRoots(player, tables) && player ? Find(id) : 0;
	if (!object) return Answer::Unknown;
	const auto tests = Test(player, object);
	if (tests.reach < 0 || tests.barred < 0) return Answer::Unknown;
	return !tests.reach ? Answer::TooFar : tests.barred ? Answer::Barred : Answer::Takes;
}

bool Locked(uint32_t id) noexcept {
	const NativeMemory::ReadScope scope;
	const uintptr_t object = g_base ? Find(id) : 0;
	uintptr_t data = 0, row = 0;
	uint8_t lock = 0, lockable = 0;
	return object && Peek(object + GroundItemLayout::UnitData, data) && Peek(data + ObjectRow, row) && Peek(row + RowLockable, lockable)
		&& Peek(data + ObjectLock, lock) && lockable && (lock & LockedBit);
}

void Note(const char* when, uint32_t id) noexcept {
	using namespace GroundItemLayout;
	uintptr_t player = 0, tables = 0;
	if (!g_context || !g_base || !NativeGroundItems::RuntimeRoots(player, tables) || !player) return;
	const NativeMemory::ReadScope scope;
	const uintptr_t object = Find(id);
	uintptr_t path = 0, place = 0, data = 0, row = 0;
	uint32_t at[2]{}, mode = 0, x = 0, y = 0, objectClass = 0, objectMode = 0, width = 0, height = 0;
	uint8_t lock = 0, operate = 0;
	if (!object || !Peek(player + UnitPath, path) || !Peek(path, at) || !Peek(player + UnitMode, mode)
		|| !Peek(object + UnitPath, place) || !Peek(place + StaticX, x) || !Peek(place + StaticY, y)
		|| !Peek(object + UnitClass, objectClass) || !Peek(object + UnitMode, objectMode) || !Peek(object + UnitData, data)
		|| !Peek(data + ObjectRow, row) || !Peek(row + EntityLayout::ObjSizeX, width) || !Peek(row + EntityLayout::ObjSizeY, height)
		|| !Peek(row + EntityLayout::ObjOperateFn, operate) || !Peek(data + ObjectLock, lock)) {
		AsyncLog::InfoF(g_context, "[object-use] %s: id=%u could not be read", when, id);
		return;
	}
	const auto tests = Test(player, object);
	AsyncLog::InfoF(g_context, "[object-use] %s: id=%u class=%u operate=%u mode=%u at=%u,%u size=%ux%u lock=%02X player=%.2f,%.2f mode=%u gap=%d reach=%d barred=%d",
		when, id, objectClass, operate, objectMode, x, y, width, height, lock, at[0] / PositionScale, at[1] / PositionScale, mode,
		tests.gap, tests.reach, tests.barred);
}
}
