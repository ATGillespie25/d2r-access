#include "item_hand_reader.h"

#include "async_log.h"
#include "belt_reader.h"
#include "equip_attempt.h"
#include "game_turns.h"
#include "ground_item_text.h"
#include "input_direction.h"
#include "inventory_cursor.h"
#include "inventory_place.h"
#include "item_hand.h"
#include "item_words.h"
#include "menu_mouse.h"
#include "native_entities.h"
#include "native_widgets.h"
#include "phrase.h"
#include "screen_reader.h"
#include "speech_strings.h"

#include <atomic>
#include <cstdio>
#include <optional>
#include <string_view>
#include <utility>

#include <windows.h>

namespace D2RAccess::ItemHandReader {
namespace {
using InventoryPlace::Destination;
using ItemWords::Refusal;
using Phrase::Append;
using Phrase::Formatted;

constexpr std::string_view HirelingPanel = "HirelingInventoryPanel";

// Whether an item was in hand at the last inventory tick, and the red
// requirement lines of the item last described and of the one in hand (taken
// as it was picked up): why the game would refuse to equip it.
std::optional<bool> g_wasHolding;
std::string g_itemUnmet, g_heldUnmet;
uint32_t g_unmetOf = 0; // the item g_itemUnmet was read of
EquipAttempt::Tracker g_equipAttempt;
Place g_pressed;               // where g_equipAttempt's press was
bool g_padPressed = false;     // the pad's A is still a recent one
uint32_t g_heldAtLastLook = 0; // in hand before the last look
InventoryCursor::ItemState g_held;
int g_heldGold = -1; // what the player carried when the item was last seen in hand
bool g_heldFiller = false;
struct Hovered { ItemHand::Under item; std::string name; bool read = false; };
Hovered g_hovered;
struct SocketRead { uint32_t id = 0; std::string state; };
SocketRead g_socketRead;
ItemHand::Names g_itemNames;
ItemHand::Settling g_settling;
InventoryCursor::ItemState g_settled; // the item g_settling follows
// "Item in hand" and "Placed in", a switch of the settings list; on unless turned off.
std::atomic<bool> g_handSpeech{true};

// A table name with its quality: what an item is called when no tooltip names it.
std::string TableName(const std::string& base, uint32_t quality) {
	return GroundItemText::WithQuality(base, quality, Strings::Current());
}

// The item the game handed back: the one just under the focus, or one of its own.
std::string HeldName(const InventoryCursor::ItemState& held) {
	if (held.id == g_hovered.item.id && !g_hovered.name.empty()) return g_hovered.name;
	return ItemName(held.id, held.classId, held.quality);
}

ItemHand::Under UnderOf(const InventoryCursor::ItemState& item) { return {item.id, item.sockets, item.filled, item.quantity}; }

// An item's sockets: the total from the SDK, the filled ones from the item's own
// inventory, because the SDK read 0 for a filled socket. docs/inventory.md#socket-contents
std::optional<ItemHand::Under> ReadUnder(const D2RL::PluginContext* context, uint32_t id, uintptr_t unit) {
	const auto state = id ? InventoryCursor::Find(context, id) : std::nullopt;
	if (!state) return std::nullopt;
	auto item = UnderOf(*state);
	item.filled = NativeEntities::FilledSockets(unit).value_or(ItemHand::UnknownFilled);
	return item;
}

// What the focus rests on while the hand is full, read once per item.
void Hover(const D2RL::PluginContext* context, uint32_t id, uintptr_t unit, const std::string& name) {
	if (id == g_hovered.item.id) {
		if (!name.empty()) g_hovered.name = name;
		return;
	}
	g_hovered = {{id}, name};
	if (const auto item = ReadUnder(context, id, unit)) {
		g_hovered.item = *item;
		g_hovered.read = true;
	}
}

// Whether an item has room for a gem, rune or jewel; only the total when the
// filled ones cannot be read.
std::string SocketState(const ItemHand::Under& item) {
	const auto& strings = Strings::Current();
	if (!item.sockets) return strings.socketsNone;
	char text[80]{};
	if (item.filled == ItemHand::UnknownFilled)
		std::snprintf(text, sizeof(text), strings.socketsCount, static_cast<int>(item.sockets));
	else if (item.filled >= item.sockets) return strings.socketsFull;
	else std::snprintf(text, sizeof(text), strings.socketsFree, static_cast<int>(item.sockets - item.filled));
	return text;
}

// What the hand did: picked up, put down, socketed, stacked, swapped or thrown.
std::string HandNotice(const D2RL::PluginContext* context, const InventoryCursor::ItemState& held, const InventoryCursor::ItemState& heldBefore,
	bool wasHolding, bool filler, uint32_t focusedId, uintptr_t focusedUnit, uint64_t now) {
	const auto& strings = Strings::Current();
	if (held.id) g_settling.Cancel();
	if (held.id && !wasHolding) {
		g_heldUnmet = g_unmetOf == held.id ? g_itemUnmet : std::string{};
		return g_handSpeech ? strings.itemInHand : std::string{};
	}
	if (!wasHolding) return {};
	ItemHand::Under after{focusedId};
	if (focusedId && focusedId == g_hovered.item.id)
		if (const auto item = ReadUnder(context, focusedId, focusedUnit)) after = *item;
	const bool dropPressed = InputDirection::LastFaceButton(EquipAttempt::DropWindowMs) == InputDirection::FaceButton::X;
	const auto outcome = ItemHand::Resolve(heldBefore.id, held.id, g_hovered.item, after, filler, dropPressed);
	if (outcome != ItemHand::Outcome::Placed && outcome != ItemHand::Outcome::None)
		AsyncLog::InfoF(context, "[item] hand outcome=%d held=%u->%u filler=%u under=%u sockets=%u/%u->%u/%u quantity=%d->%d name=\"%s\"",
			static_cast<int>(outcome), heldBefore.id, held.id, filler ? 1u : 0u, g_hovered.item.id, g_hovered.item.filled,
			g_hovered.item.sockets, after.filled, after.sockets, g_hovered.item.quantity, after.quantity, g_hovered.name.c_str());
	switch (outcome) {
	case ItemHand::Outcome::Swapped: {
		// A gem handed back for the item it was put on: the game would not socket it.
		std::string text = filler && held.id == g_hovered.item.id ? strings.socketRefused : "";
		Append(text, Formatted(strings.itemSwapped, HeldName(held)));
		return text;
	}
	case ItemHand::Outcome::Merged: return Formatted(strings.itemAddedTo, g_hovered.name);
	case ItemHand::Outcome::Socketed: {
		auto text = Formatted(strings.itemSocketedIn, g_hovered.name);
		Append(text, SocketState(after));
		return text;
	}
	// The drop button too: only an item seen on the ground was dropped.
	case ItemHand::Outcome::Thrown:
	case ItemHand::Outcome::Placed: g_settled = heldBefore; g_settling.Start(heldBefore.id, now); break;
	case ItemHand::Outcome::None: break;
	}
	return {};
}

// Where the item that left the hand turned up, empty while that is not known.
std::string SettledNotice(const D2RL::PluginContext* context, NativeUi::Focus focus, const NativeUi::Type& type, uint32_t focusedId, uint64_t now) {
	const uint32_t id = g_settling.Id();
	if (!id) return {};
	const auto& strings = Strings::Current();
	using Answer = ItemHand::Settling::Answer;
	const int gold = InventoryPlace::ShopOpen() ? NativeGroundItems::PlayerGold() : -1;
	const int brought = gold >= 0 && g_heldGold >= 0 ? gold - g_heldGold : 0;
	const auto answer = g_settling.Tick({.focused = focusedId == id, .carried = InventoryCursor::Find(context, id).has_value(),
		.grounded = NativeGroundItems::LiesOnGround(id).value_or(false), .paid = brought > 0}, now);
	if (answer == Answer::None) return {};
	AsyncLog::InfoF(context, "[item] id=%u left the hand: %s", id,
		answer == Answer::Dropped ? "on the ground" : answer == Answer::Sold ? "gone, and paid for" : answer == Answer::Placed ? "under the focus" : "not seen where");
	const auto name = [&] { return ItemName(id, g_settled.classId, g_settled.quality); };
	if (answer == Answer::Dropped) return Formatted(strings.itemDropped, ItemWords::Departed(name()));
	if (answer == Answer::Sold) return ItemWords::Sold(ItemWords::Departed(name()), brought);
	if (!g_handSpeech) return {};
	if (answer == Answer::Released) return strings.itemReleased;
	// Said first and held: the cell's own reading follows it.
	if (const auto warning = type.name == "BeltWidget" ? BeltReader::OutOfReach(focus.widget) : std::string{}; !warning.empty()) {
		AsyncLog::InfoF(context, "[belt] put out of reach -> \"%s\"", warning.c_str());
		ScreenReader::Urge(warning);
	}
	const auto destination = Destination(context, focus, type);
	return destination.empty() ? std::string(strings.itemReleased) : Formatted(strings.itemPlacedIn, destination);
}
}

std::string SocketsUnder(const D2RL::PluginContext* context, uint32_t id, uintptr_t unit) {
	if (id != g_socketRead.id) {
		g_socketRead = {id, {}};
		if (const auto item = ReadUnder(context, id, unit)) g_socketRead.state = SocketState(*item);
	}
	return g_socketRead.state;
}

std::string CursorNotice(const D2RL::PluginContext* context, uint64_t now, bool inventory, NativeUi::Focus focus, const NativeUi::Type& type,
	uint32_t focusedId, uintptr_t focusedUnit, const std::string& focusedName) {
	// Focus may pass through another control while the same item remains held.
	if (!inventory && !g_wasHolding.value_or(false)) return {};
	const auto held = InventoryCursor::Held(context);
	if (!held) return {};
	const bool wasHolding = g_wasHolding.value_or(false), wasFiller = g_heldFiller;
	const auto heldBefore = std::exchange(g_held, *held);
	g_heldAtLastLook = heldBefore.id;
	if (held->id) g_heldGold = NativeGroundItems::PlayerGold();
	g_wasHolding = held->id != 0;
	if (held->id != heldBefore.id) {
		g_heldFiller = held->id && NativeGroundItems::SocketFiller(held->classId);
		g_socketRead = {};
	}
	auto notice = inventory ? HandNotice(context, *held, heldBefore, wasHolding, wasFiller, focusedId, focusedUnit, now) : std::string{};
	// Recorded after the notice, which judges the hand against what lay under it before.
	if (held->id) Hover(context, focusedId, focusedUnit, focusedName);
	else g_hovered = {};
	if (inventory && notice.empty()) notice = SettledNotice(context, focus, type, focusedId, now);
	return notice;
}
void PadPress(NativeUi::Focus focus, const NativeUi::Type& type, NativeUi::ItemPresence equipmentPresence) {
	const bool recent = type.kind == UiText::Kind::InventorySlot
		&& InputDirection::LastFaceButton(EquipAttempt::PressWindowMs) == InputDirection::FaceButton::A;
	// The game may have answered it by now, so it is judged by what was in hand before.
	if (recent && !g_padPressed) {
		g_pressed = {.slot = true, .own = NativeWidgets::ReadName(focus.panel) != HirelingPanel, .occupied = equipmentPresence == NativeUi::ItemPresence::Occupied};
		g_equipAttempt.Press(g_heldAtLastLook);
	}
	g_padPressed = recent;
}

void Tick(const D2RL::PluginContext* context) {
	if (!g_equipAttempt.Waits()) return;
	const auto clock = GameTurns::Clock(context);
	// Its red lines say that the game takes no such order. They are the player's: the mercenary may be able to wear it.
	const bool known = g_pressed.slot && g_pressed.own && !g_heldFiller && !g_heldUnmet.empty();
	if (!g_equipAttempt.Update(InventoryCursor::HeldItemId(context), MenuMouse::Busy(), clock, known)) return;
	const auto refusal = !g_pressed.slot ? Formatted(Strings::Current().outcomeRefused, HeldName(g_held))
		: g_heldFiller && g_pressed.occupied ? std::string(Strings::Current().socketRefused) : Refusal(g_heldUnmet);
	D2RAccess::AsyncLog::InfoF(context, "[equip] refused, %s -> \"%s\"", known ? "by its requirements" : clock.host ? "by the game's turn" : "by time", refusal.c_str());
	ScreenReader::Speak(refusal, true);
}

std::string ItemName(uint32_t id, uint32_t classId, uint32_t quality) {
	const auto label = NativeGroundItems::ClassLabel(classId, quality);
	auto name = g_itemNames.Recall(id, label.baseName, quality);
	return !name.empty() ? name : !label.graded.empty() ? label.graded : TableName(label.baseName, quality);
}

void Pressed(const D2RL::PluginContext* context, const Place& place) {
	g_pressed = place;
	g_equipAttempt.Press(InventoryCursor::HeldItemId(context).value_or(0));
}
bool Holding() { return g_wasHolding.value_or(false); }
bool HoldsFiller() { return g_heldFiller; }
void NoteUnmet(uint32_t id, const std::string& unmet) { g_unmetOf = id; g_itemUnmet = unmet; }
void RememberName(const NativeGroundItems::UnitLabel& item, const std::string& name) {
	if (item.id) g_itemNames.Remember(item.id, item.baseName, item.quality, name);
}
std::string RecallName(const NativeGroundItems::UnitLabel& item) { return g_itemNames.Recall(item.id, item.baseName, item.quality); }
void NoteItem(const NativeGroundItems::UnitLabel& item) { g_itemNames.Offer(item.id, item.baseName, item.quality, item.graded); }
bool HandSpeech() { return g_handSpeech; }
void SetHandSpeech(bool enabled) { g_handSpeech = enabled; }

void Reset() {
	g_wasHolding.reset();
	g_settling.Cancel();
	g_held = {}; g_heldGold = -1; g_heldFiller = false; g_hovered = {}; g_socketRead = {}; g_itemNames.Clear();
	g_itemUnmet.clear();
	g_heldUnmet.clear();
	g_equipAttempt.Reset();
	g_padPressed = false;
	g_heldAtLastLook = g_unmetOf = 0;
}
bool Settles() { return g_settling.Waits(GetTickCount64()); }
bool Equips() { return g_equipAttempt.Waits(); }
}
