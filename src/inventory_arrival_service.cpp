#include "inventory_arrival_service.h"
#include "async_log.h"
#include "belt_fill.h"
#include "cube_notice.h"
#include "cube_state.h"
#include "game_turns.h"
#include "generated/item_sizes.h"
#include "input_direction.h"
#include "interaction_reader.h"
#include "inventory_arrivals.h"
#include "inventory_cursor.h"
#include "inventory_moves.h"
#include "inventory_place.h"
#include "item_words.h"
#include "menu_mouse.h"
#include "native_ground_items.h"
#include "news.h"
#include "panel_state.h"
#include "phrase.h"
#include "mod_config.h"
#include "screen_reader.h"
#include "speech_strings.h"
#include "stash_count.h"
#include <D2RLPlugin/context.h>
#include <D2RLPlugin/inventory.h>
#include <D2RLPlugin/item.h>
#include <windows.h>
#include <algorithm>
#include <atomic>
#include <cstdio>
#include <optional>
#include <utility>
#include <string>
#include <string_view>
#include <vector>

namespace D2RAccess::InventoryArrivalService {
namespace {
using InventoryArrivals::Item;
using InventoryArrivals::Place;
using Container = D2RL::Items::ItemContainer;
constexpr uint64_t SampleMs = 100; // policy: how often anything new is looked for. What a key was pressed for is looked at in each update
constexpr std::string_view InventoryPanel = "PlayerInventoryExpansionLayout";
std::atomic<bool> g_enabled = true;
std::atomic<bool> g_stashNotice = true;
uint64_t g_nextSample = 0;
std::optional<std::vector<Item>> g_baseline; // what the player held at the last sample, while the inventory is open
bool g_baselineStash = false;                // the baseline holds the stashes too
bool g_baselineCube = false;                 // ... and was taken with a cube on screen
uint32_t g_heldBefore = 0;
InventoryMoves::Watch g_moves;
bool g_justAsked = false; // in this update
bool g_keySince = false;  // a key was pressed after the one that is still to be answered
bool g_keptBack = false;  // one was answered "Not yet", which the outcome doesn't cut off
bool g_shift = false;     // the item was to be used by the mercenary
std::string g_answer;     // what came of a key, put together before it is said

bool WasAsked(uint32_t id) { return g_moves.AskedOf(id) != InventoryMoves::Ask::Nothing; }

// An item that went somewhere. What a key brought about is its answer; the rest is news about the backpack.
void Tell(bool asked, const std::string& text) {
	if (asked || !g_answer.empty()) Phrase::Append(g_answer, text);
	else News::Note(News::Kind::ItemMoved, text);
}
// One line for one key. The place the cursor goes to by itself is read after it. If another key has been pressed by now it
// is not cut off, and the answer still comes.
void Answer() {
	if (g_answer.empty()) return;
	if (std::exchange(g_keptBack, false) || g_keySince) ScreenReader::Lead(g_answer);
	else ScreenReader::Urge(g_answer);
	g_answer.clear();
}

Place PlaceOf(Container container) {
	switch (container) {
	case Container::Inventory: return Place::Backpack;
	case Container::Belt: return Place::Belt;
	case Container::Equipment: return Place::Worn;
	case Container::PersonalStash: return Place::PersonalStash;
	case Container::SharedStash: return Place::SharedStash;
	case Container::Cube: return Place::Cube;
	default: return Place::Other;
	}
}
auto __cdecl Collect(const D2RL::PluginContext*, const D2RL::Items::ItemInfo* info, void* userData) noexcept
	-> D2RL::Inventory::IterationAction {
	auto* items = static_cast<std::vector<Item>*>(userData);
	if (items && info && info->structSize >= D2RL::Items::ItemInfoRequiredSize)
		items->push_back({info->runtimeId, info->classId, static_cast<uint32_t>(info->quality), PlaceOf(info->container), info->x, info->y, info->code});
	return D2RL::Inventory::IterationAction::Continue;
}
// The stashes are read only while the stash is open, the one time their items can move.
std::optional<std::vector<Item>> Read(const D2RL::PluginContext* context, bool stash) {
	using D2RL::Items::ContainerBit;
	const D2RL::InventoryService* inventory = nullptr;
	if (!context || context->QueryService(&inventory) != D2RL::ServiceQueryResult::Success
		|| !D2RL::HasInventoryServiceField(inventory, D2RL::InventoryServiceRequiredSize)
		|| !inventory->getLocalPlayer || !inventory->forEachInventoryItem) return std::nullopt;
	D2RL::PlayerHandle player = D2RL::InvalidPlayerHandle;
	if (inventory->getLocalPlayer(context, &player) != D2RL::Inventory::Result::Success
		|| player == D2RL::InvalidPlayerHandle) return std::nullopt;
	const D2RL::Inventory::ItemFilter filter{
		.structSize = static_cast<uint32_t>(sizeof(D2RL::Inventory::ItemFilter)),
		.flags = 0,
		.containerMask = ContainerBit(Container::Inventory) | ContainerBit(Container::Belt) | ContainerBit(Container::Equipment)
			| ContainerBit(Container::Cube)
			| (stash ? ContainerBit(Container::PersonalStash) | ContainerBit(Container::SharedStash) : 0U),
		.reserved = 0};
	std::vector<Item> items;
	if (inventory->forEachInventoryItem(context, player, &filter, Collect, &items) != D2RL::Inventory::Result::Success)
		return std::nullopt;
	return items;
}
// Where a taken-off item landed, by the list it is in; its cell is asked for.
std::string Location(const Item& item) {
	const auto& strings = Strings::Current();
	return item.place == Place::Belt ? strings.belt : strings.inventory;
}
InventoryArrivals::Size SizeOf(uint32_t code) {
	const auto size = Generated::ItemSizeFor(code);
	return {size.width, size.height};
}
bool InventoryOpen() {
	const auto& open = PanelState::OpenPanels();
	return std::find(open.begin(), open.end(), InventoryPanel) != open.end();
}
// The expansion stash has the gem, rune and materials tabs Y sorts into (BankExpansionLayoutHD.json).
constexpr std::string_view ExpansionStash = "BankExpansionLayout";
// A Y press this recent explains an item leaving the backpack: the poll is SampleMs.
constexpr unsigned SortPressMs = 4 * SampleMs;
bool StashOpen() {
	const auto& open = PanelState::OpenPanels();
	return std::find(open.begin(), open.end(), ExpansionStash) != open.end();
}
// The tab the game sorts an item into: gems and runes their own, the rest materials.
const char* StashTab(uint32_t classId) {
	using D2RL::Items::MakeItemCode;
	const auto& strings = Strings::Current();
	if (NativeGroundItems::ClassIsType(classId, MakeItemCode("gem"))) return strings.stashGems;
	if (NativeGroundItems::ClassIsType(classId, MakeItemCode("rune"))) return strings.stashRunes;
	return strings.stashMaterials;
}
void AnnounceSorted(const D2RL::PluginContext* context, const std::vector<Item>& before, const std::vector<Item>& now, uint32_t held) {
	if (!StashOpen()) return;
	const bool pressed = g_enabled && InputDirection::LastFaceButton(SortPressMs) == InputDirection::FaceButton::Y;
	// What a transmute used up left the cube too, for its result: CubeNotice says that one.
	const bool transmuted = !InventoryArrivals::NewInCube(before, now, held).empty();
	for (const auto& item : InventoryArrivals::Departures(before, now, held)) {
		// One that was to be used up is not anywhere.
		const bool asked = g_moves.AskedOf(item.id) == InventoryMoves::Ask::Move;
		if ((!pressed && !asked) || (transmuted && item.place == Place::Cube)) continue;
		g_moves.Forget(item.id);
		const auto name = InteractionReader::ItemName(item.id, item.classId, item.quality);
		char text[300]{};
		std::snprintf(text, sizeof(text), Strings::Current().itemMovedToStash, name.c_str(), StashTab(item.classId));
		AsyncLog::InfoF(context, "[items] sorted into the stash id=%u class=%u -> \"%s\"", item.id, item.classId, text);
		Tell(asked, text);
	}
}
// An item sent from the backpack straight into a stash, named with the stash as gold is,
// and leading for the same reason: the focus re-reads the cell it left.
void AnnounceStashed(const D2RL::PluginContext* context, const std::vector<Item>& before, const std::vector<Item>& now, uint32_t held) {
	if (!g_stashNotice.load()) return;
	for (const auto& item : InventoryArrivals::Stashed(before, now, held)) {
		const auto name = InteractionReader::ItemName(item.id, item.classId, item.quality);
		const auto& strings = Strings::Current();
		char text[300]{};
		std::snprintf(text, sizeof(text), item.place == Place::SharedStash ? strings.itemMovedToSharedStash
			: strings.itemMovedToPersonalStash, name.c_str());
		AsyncLog::InfoF(context, "[items] stashed id=%u place=%d -> \"%s\"", item.id, static_cast<int>(item.place), text);
		if (WasAsked(item.id)) Tell(true, text);
		else ScreenReader::Lead(text);
	}
}
bool IsPotion(const Item& item) { return NativeGroundItems::ClassIsType(item.classId, D2RL::Items::MakeItemCode("poti")); }
// An item that lies where it lay may have been used all the same: a scroll that asks what to identify, a tome, the cube, a
// quest's. Things to wear and to put in sockets no right click uses. Any other kind may be used up like a potion.
InventoryMoves::Kind KindOf(const Item& item) {
	using D2RL::Items::MakeItemCode;
	for (const uint32_t type : {MakeItemCode("scro"), MakeItemCode("book"), MakeItemCode("ques")})
		if (NativeGroundItems::ClassIsType(item.classId, type)) return InventoryMoves::Kind::Stays;
	if (item.code == MakeItemCode("box")) return InventoryMoves::Kind::Stays;
	for (const uint32_t type : {MakeItemCode("weap"), MakeItemCode("armo"), MakeItemCode("ring"), MakeItemCode("amul"), MakeItemCode("char"), MakeItemCode("sock")})
		if (NativeGroundItems::ClassIsType(item.classId, type)) return InventoryMoves::Kind::Useless;
	return InventoryMoves::Kind::Plain;
}
// What a right click came to.
std::string UseWords(const Item& item, bool gone, bool shift, const std::string& name) {
	const auto& strings = Strings::Current();
	const bool potion = IsPotion(item);
	// With Shift the mercenary has it.
	if (gone) return Phrase::Formatted(potion && !shift ? strings.itemDrunk : strings.outcomeUsed, name);
	if (potion) return Phrase::Formatted(strings.outcomeRefused, name);
	return KindOf(item) == InventoryMoves::Kind::Stays ? std::string{} : std::string(strings.unavailable);
}
bool OnGround(uint32_t id) { return NativeGroundItems::LiesOnGround(id).value_or(false); }
// What was sold, dropped, used or refused, told from the world. The focus re-reads the emptied cell, so what nobody asked
// for leads too. docs/inventory.md#sold-and-dropped
void AnnounceMoves(const D2RL::PluginContext* context, const std::vector<Item>& now, uint32_t held, uint64_t at) {
	using InventoryMoves::Outcome;
	const auto& strings = Strings::Current();
	const bool shop = InventoryPlace::ShopOpen();
	const auto results = g_moves.Tick({.before = g_baseline ? &*g_baseline : nullptr, .items = &now, .held = held,
		.gold = shop ? NativeGroundItems::PlayerGold() : -1, .shop = shop,
		.grounded = OnGround,
		.carried = [context](uint32_t id) { return InventoryCursor::Find(context, id).has_value(); }}, at);
	for (const auto& result : results) {
		static constexpr const char* Words[] = {"on the ground", "gone, and paid for", "still where it was", "used", "not seen where", "told elsewhere"};
		const auto& item = result.item;
		const auto name = InteractionReader::ItemName(item.id, item.classId, item.quality);
		const bool asked = result.asked != InventoryMoves::Ask::Nothing;
		std::string text;
		switch (result.outcome) {
		case Outcome::Dropped: text = Phrase::Formatted(strings.itemDropped, ItemWords::Departed(name)); break;
		case Outcome::Sold:    text = ItemWords::Sold(ItemWords::Departed(name), result.gold); break;
		case Outcome::Used:    text = UseWords(item, true, g_shift, name); break;
		case Outcome::Refused:
			if (result.asked == InventoryMoves::Ask::Use) { text = UseWords(item, false, g_shift, name); break; }
			text = Phrase::Formatted(strings.outcomeRefused, name);
			// The game shows nothing when what is taken off or out has nowhere to go.
			if (item.place != Place::Backpack && InventoryArrivals::NoRoom(now, item, SizeOf)) Phrase::Append(text, strings.noRoom);
			break;
		// Nobody asked: a potion a pad drank or a scroll read, whose effect is the answer.
		case Outcome::Gone:    if (asked) text = Phrase::Formatted(strings.targetGone, name); break;
		case Outcome::Quiet:   break;
		}
		AsyncLog::InfoF(context, "[items] moved id=%u asked=%u gold=%d: %s -> \"%s\"", item.id, asked ? 1u : 0u, result.gold,
			Words[static_cast<size_t>(result.outcome)], text.c_str());
		if (text.empty()) continue;
		if (asked) Tell(true, text);
		else ScreenReader::Lead(text);
	}
}
// Gold that leaves the backpack while the stash is open went into it. The notice leads, so the gold row's
// re-read of what is left (the focus is still on it) waits behind it instead of cutting it off.
int g_gold = -1;
void AnnounceGoldDeposit(const D2RL::PluginContext* context) {
	if (!StashOpen()) { g_gold = -1; return; }
	const int gold = NativeGroundItems::PlayerGold();
	if (gold < 0) return;
	const int before = std::exchange(g_gold, gold);
	if (before < 0 || gold >= before) return;
	const auto& strings = Strings::Current();
	const auto tab = InteractionReader::OpenStashTab(context);
	const char* format = tab == StashCount::GoldTab::Personal ? strings.goldMovedPersonal
		: tab == StashCount::GoldTab::Shared ? strings.goldMovedShared : strings.goldMovedStash;
	char text[160]{};
	std::snprintf(text, sizeof(text), format, std::to_string(before - gold).c_str());
	AsyncLog::InfoF(context, "[items] gold deposited %d -> %d tab=%d -> \"%s\"", before, gold, static_cast<int>(tab), text);
	ScreenReader::Lead(text);
}
}

namespace {
void Ask(const Item& item, InventoryMoves::Ask ask, InventoryMoves::Kind kind = InventoryMoves::Kind::Plain) {
	g_moves.Asked(item, GetTickCount64(), ask, kind);
	g_justAsked = true;
	g_keySince = g_keptBack = false;
}
}

bool Register(const D2RL::PluginContext* context) {
	if (!context) return false;
	g_enabled = ModConfig::ReadEnabled(context, "[inventory_arrivals]").value_or(true);
	return true;
}

void Tick(const D2RL::PluginContext* context) {
	if (const bool just = std::exchange(g_justAsked, false); InputDirection::Pressed() && !just) g_keySince = true;
	CubeNotice::Tick(context);
	const bool open = InventoryOpen() || CubeState::PanelOpen();
	// A press answered after the window is shut is still answered.
	if (!open) { g_baseline.reset(); g_gold = -1; }
	if (!open && !g_moves.Busy()) { g_moves.Reset(); return; }
	const uint64_t now = GetTickCount64();
	const bool due = now >= g_nextSample, asks = g_moves.Asks();
	if (!due && !asks) return;
	// A baseline read with the stash closed has no stash items to compare, and the other way round.
	const bool stash = StashOpen();
	// The cube's items are read as the cube is shown; first sight of them is not news.
	const bool cube = CubeState::Up();
	auto items = Read(context, stash);
	const auto held = InventoryCursor::HeldItemId(context);
	if (!items || !held) return;
	const bool answered = asks && g_moves.Look({.items = &*items, .held = *held, .grounded = OnGround}, MenuMouse::Busy(), GameTurns::Clock(context));
	if (!due && !answered) return;
	g_nextSample = now + SampleMs;
	if (stash != g_baselineStash || cube != g_baselineCube) g_baseline.reset();
	g_baselineStash = stash;
	g_baselineCube = cube;
	if (!open) { AnnounceMoves(context, *items, *held, now); Answer(); return; }
	// The switch is for arrivals and what is told along with them. A sale, a drop or a key's outcome is told regardless.
	if (g_enabled && g_baseline) for (const auto& item : InventoryArrivals::Equipped(*g_baseline, *items, g_heldBefore)) {
		const auto name = InteractionReader::ItemName(item.id, item.classId, item.quality);
		const auto text = Phrase::Formatted(Strings::Current().itemEquipped, name);
		AsyncLog::InfoF(context, "[items] equipped id=%u -> \"%s\"", item.id, text.c_str());
		Tell(WasAsked(item.id), text);
	}
	if (g_enabled && g_baseline) for (const auto& arrival : InventoryArrivals::Diff(*g_baseline, *items, g_heldBefore)) {
		const auto& item = arrival.item;
		const auto name = InteractionReader::ItemName(item.id, item.classId, item.quality);
		const auto& strings = Strings::Current();
		char text[300]{};
		if (arrival.unequipped) std::snprintf(text, sizeof(text), strings.itemUnequippedTo, name.c_str(), Location(item).c_str());
		else std::snprintf(text, sizeof(text), strings.itemArrived, name.c_str());
		AsyncLog::InfoF(context, "[items] arrived id=%u place=%d at=%d,%d unequipped=%u -> \"%s\"",
			item.id, static_cast<int>(item.place), item.x, item.y, arrival.unequipped ? 1u : 0u, text);
		Tell(WasAsked(item.id), text);
	}
	if (g_enabled && g_baseline && cube) CubeNotice::Announce(context, *g_baseline, *items, g_heldBefore, *held);
	if (g_baseline) AnnounceSorted(context, *g_baseline, *items, *held);
	if (g_enabled && g_baseline) AnnounceStashed(context, *g_baseline, *items, g_heldBefore);
	AnnounceMoves(context, *items, *held, now);
	Answer();
	if (g_enabled) AnnounceGoldDeposit(context);
	else g_gold = -1;
	g_baseline = std::move(*items);
	g_heldBefore = *held;
}

void Asked(const D2RL::PluginContext* context, uint32_t id, bool equipOnly) {
	if (!id || !g_baseline || InventoryCursor::HeldItemId(context).value_or(id)) return;
	const auto item = std::ranges::find(*g_baseline, id, &Item::id);
	// Shift also splits a stack where it lies, which is no refusal.
	if (item != g_baseline->end() && (!equipOnly || item->place == Place::Backpack || item->place == Place::Worn))
		Ask(*item, InventoryMoves::Ask::Move);
}

void Used(const D2RL::PluginContext* context, uint32_t id, bool shift) {
	if (!id || !g_baseline || InventoryCursor::HeldItemId(context).value_or(id)) return;
	const auto item = std::ranges::find(*g_baseline, id, &Item::id);
	if (item == g_baseline->end()) return;
	Ask(*item, InventoryMoves::Ask::Use, KindOf(*item));
	g_shift = shift;
}

bool Owes() { return !g_keySince && (g_moves.Asks() || BeltFill::Owes()); }
bool Asking() { return g_moves.Asks(); }
void KeptBack() { g_justAsked = g_keptBack = true; }
void KeyAnswering() {
	g_justAsked = true;
	g_keySince = g_keptBack = false;
}
void TellGold(const D2RL::PluginContext* context) { if (g_enabled) AnnounceGoldDeposit(context); }

bool StashNotice() { return g_stashNotice.load(); }
void SetStashNotice(bool on) { g_stashNotice = on; }

void Unregister() {
	g_baseline.reset();
	g_baselineStash = g_baselineCube = false;
	g_heldBefore = 0;
	g_moves.Reset();
	g_answer.clear();
	g_justAsked = g_keySince = g_keptBack = false;
	g_gold = -1;
	g_nextSample = 0;
}
bool Waits() { return g_moves.Busy(); }
}
