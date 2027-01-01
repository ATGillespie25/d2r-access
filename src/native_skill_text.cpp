#include "native_skill_text.h"

#include "async_log.h"
#include "ground_item_layout.h"
#include "layout_check.h"
#include "native_ground_items.h"
#include "native_memory.h"

#include <windows.h>

namespace D2RAccess::NativeSkillText {
namespace {
// D2R 3.4.95041, READ in the running image; docs/native-skill-text.md says how each was found.
constexpr uintptr_t TreeText = 0x28A6B0, TreeLockedText = 0x28ADE0, BarText = 0x28B950;
constexpr uintptr_t FindSkill = 0x33DCD0, SkillLevel = 0x33D1E0, MostLevel = 0x214220;
constexpr uintptr_t HasNeededSkills = 0x339330, HasNeededLevel = 0x339C00, PointCost = 0x3B5160;
constexpr uintptr_t GetStat = GroundItemLayout::GetStat, Allocator = 0x12063C0;
constexpr int NoItem = -1;        // the owner of a skill that no item's charges give
constexpr int PointsToSpend = 5;  // ItemStatCost "newskills", as the tree asks (0x14C78FC)
// The player's tables, and a row of skills: what 0x97790 and 0x88850 index (docs/skill-bar.md).
constexpr size_t Skills = 0x11B0, SkillCount = 0x11B8, SkillStride = 0x2EC, SkillDescription = 0x23C, DescriptionCount = 0x1198;
constexpr size_t PointCostCalc = 0x210; // -1 is a cost of one point (0x14C7F62)
constexpr size_t FreeSlot = 0x20; // of the allocator's vtable, as every caller of a builder frees its text (0x14C438C)
constexpr uint64_t InlineFlag = 0x8000000000000000ULL;
struct EngineString { char* data; uint64_t size; uint64_t capacity; char inlined[16]; };
static_assert(sizeof(EngineString) == 0x28);

struct Evidence { uintptr_t rva; size_t size; uint64_t hash; bool mayBeDetoured = false; };
constexpr Evidence Checks[] = {
	{TreeText, 1832, 0x664672C224502184ULL},
	{TreeLockedText, 1734, 0x61B15BFBAC4D549BULL},
	{BarText, 925, 0xC0EEE21615905ADCULL},
	{0x287A50, 9892, 0x2F5AC71DCA026FFAULL}, // one line of a description, with its jump table
	{0x14C7720, 2895, 0xD4668882CEEB9F4DULL}, // the tree: when a skill takes a point
	{FindSkill, 102, 0x77FB9EA4A7A46A49ULL},
	// The loader has a jump over the first 6 bytes. INFERRED from the rest of the body: push rdi; sub rsp, 20h.
	{SkillLevel, 148, 0x0E0B73F7EA615E6DULL, true},
	{MostLevel, 168, 0xA2204D931270A95EULL},
	{HasNeededSkills, 388, 0x3F2F4C524DDE58D1ULL},
	{HasNeededLevel, 247, 0x92694EEAC6D51DEBULL},
	{PointCost, 344, 0xC3D174372E11C399ULL},
	{0x97790, 169, 0x44E02BF073C32627ULL}, // a skill's row
	{0x88850, 308, 0x446510F5B6E36CE0ULL}, // and its description's
	{Allocator, 110, 0x5E29724DA34B440AULL},
};
uintptr_t g_base = 0;

struct Player { uintptr_t unit = 0, row = 0; uint8_t bank = 0; };
// The player and the skill's row. An id or a description outside its table stops the game in the builders, which
// assert it (0x977C4), so none gets that far.
std::optional<Player> Current(int skill) {
	Player player;
	uintptr_t tables = 0, rows = 0;
	uint32_t count = 0, descriptions = 0;
	int16_t description = -1;
	if (!g_base || skill < 0 || !NativeGroundItems::RuntimeRoots(player.unit, tables)
		|| !NativeMemory::Peek(player.unit + GroundItemLayout::UnitBank, player.bank)
		|| !NativeMemory::Peek(tables + Skills, rows) || !rows || !NativeMemory::Peek(tables + SkillCount, count)
		|| static_cast<uint32_t>(skill) >= count || !NativeMemory::Peek(tables + DescriptionCount, descriptions)) return std::nullopt;
	player.row = rows + static_cast<uintptr_t>(skill) * SkillStride;
	if (!NativeMemory::Peek(player.row + SkillDescription, description) || description < 0
		|| static_cast<uint32_t>(description) >= descriptions) return std::nullopt;
	return player;
}

template<class Function> Function At(uintptr_t rva) { return reinterpret_cast<Function>(g_base + rva); }

bool ReadLevel(const Player& player, int skill, Level& level) noexcept {
	__try {
		const auto node = At<uintptr_t (*)(uintptr_t, int, int)>(FindSkill)(player.unit, skill, NoItem);
		if (!node) return true;
		const auto of = At<int (*)(uintptr_t, uintptr_t, int, int)>(SkillLevel);
		level.points = of(player.unit, node, 0, 0);
		level.total = of(player.unit, node, 1, 0);
		return true;
	} __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
}

// As the tree enables a skill's button: 0x14C7E93 to 0x14C7F99.
bool ReadTakesPoint(const Player& player, int skill, int points, bool& takes) noexcept {
	__try {
		takes = false;
		const int left = At<int (*)(uintptr_t, int, uint32_t)>(GetStat)(player.unit, PointsToSpend, 0);
		if (left <= 0 || !At<int (*)(uintptr_t, int)>(HasNeededSkills)(player.unit, skill)
			|| points >= At<int (*)(uint8_t, int)>(MostLevel)(player.bank, skill)
			|| !At<int (*)(uintptr_t, int)>(HasNeededLevel)(player.unit, skill)) return true;
		int32_t calc = -1;
		if (!NativeMemory::Peek(player.row + PointCostCalc, calc)) return false;
		const int cost = calc == -1 ? 1
			: At<int (*)(uint8_t, uintptr_t, int, int, int)>(PointCost)(player.bank, player.unit, calc, skill, points);
		takes = left >= cost;
		return true;
	} __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
}

bool Call(const Player& player, int skill, int level, Form form, EngineString& built) noexcept {
	__try {
		if (form == Form::Bar) At<EngineString* (*)(EngineString*, uintptr_t, int, int, int, int)>(BarText)(&built, player.unit, skill, level, 0, 0);
		else At<EngineString* (*)(EngineString*, uintptr_t, int, int, int)>(form == Form::Tree ? TreeText : TreeLockedText)(&built, player.unit, skill, level, 0);
		return true;
	} __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
}

void Release(const EngineString& built) noexcept {
	if (!built.data || (built.capacity & InlineFlag)) return;
	__try {
		const auto allocator = At<uintptr_t (*)()>(Allocator)();
		uintptr_t vtable = 0, release = 0;
		if (!allocator || !NativeMemory::Peek(allocator, vtable) || !NativeMemory::Peek(vtable + FreeSlot, release) || !release) return;
		reinterpret_cast<void (*)(uintptr_t, char*)>(release)(allocator, built.data);
	} __except (EXCEPTION_EXECUTE_HANDLER) {}
}
struct Owned {
	EngineString text{};
	~Owned() { Release(text); }
};
}

bool Initialize(const D2RL::PluginContext* context) {
	g_base = 0;
	if (!context || !LayoutCheck::Verify(context, context->exeBase, Checks, "skill-text", "a skill's numbers are read in the skill tree only")) return false;
	g_base = context->exeBase;
	AsyncLog::Info(context, "[skill-text] Verified.");
	return true;
}

bool Ready() { return g_base != 0; }

std::optional<Level> LevelOf(int skill) {
	const auto player = Current(skill);
	Level level;
	if (!player || !ReadLevel(*player, skill, level)) return std::nullopt;
	return level;
}

std::optional<Form> TreeForm(int skill) {
	const auto player = Current(skill);
	Level level;
	bool takes = false;
	if (!player || !ReadLevel(*player, skill, level) || !ReadTakesPoint(*player, skill, level.points, takes)) return std::nullopt;
	// One that only worn things give is shown as if it took a point (0x14C431C).
	return takes || (level.total > 0 && level.points == 0) ? Form::Tree : Form::TreeLocked;
}

std::string Build(int skill, Form form) {
	const auto player = Current(skill);
	Level level;
	if (!player || !ReadLevel(*player, skill, level)) return {};
	Owned built;
	std::string text;
	if (!Call(*player, skill, level.total, form, built.text)
		|| !NativeMemory::ReadEngineString(reinterpret_cast<uintptr_t>(&built.text), text)) return {};
	return text;
}
}
