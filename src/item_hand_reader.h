#pragma once

#include "native_ground_items.h"
#include "native_ui.h"

#include <D2RLPlugin/api.h>

#include <cstdint>
#include <string>

// The item in hand: what the hand did with it (item_hand.h decides), whether the game
// refused to equip it (equip_attempt.h), and the names its tooltips gave, which are all there is
// to call an item by while the game draws none. docs/inventory.md#socketing. UI thread.
namespace D2RAccess::ItemHandReader {
// What the hand did since the last tick, empty for nothing. `focusedName` is what the thing
// under the focus is called, kept for when it changes hands.
std::string CursorNotice(const D2RL::PluginContext* context, uint64_t now, bool inventory, NativeUi::Focus focus, const NativeUi::Type& type,
	uint32_t focusedId, uintptr_t focusedUnit, const std::string& focusedName);
// After CursorNotice, on an item panel: the pad's A on an equipment slot is a press like the cursor's.
void PadPress(NativeUi::Focus focus, const NativeUi::Type& type, NativeUi::ItemPresence equipmentPresence);
// Where a press was: an equipment slot, whose refusal has its reasons, or a cell or belt key; the player's own or the
// mercenary's; with an item in it.
struct Place { bool slot = false, own = true, occupied = false; };
// The cursor is about to click on a slot, a belt key or, with the right button, on any place for items: what is in hand now
// and still is once the game has answered was refused.
void Pressed(const D2RL::PluginContext* context, const Place& place);
// Every update: says that an item was refused.
void Tick(const D2RL::PluginContext* context);
// Whether an item was in hand at the last tick on an item panel, and whether it fits a socket.
bool Holding();
bool HoldsFiller();
// The sockets of the item under a gem in hand, read once per item and hand.
std::string SocketsUnder(const D2RL::PluginContext* context, uint32_t id, uintptr_t unit);

// The item last described: the requirements it lacks, and the name its tooltip gave it.
void NoteUnmet(uint32_t id, const std::string& unmet);
void RememberName(const NativeGroundItems::UnitLabel& item, const std::string& name);
std::string RecallName(const NativeGroundItems::UnitLabel& item);
// An item of the open menu, whether the cursor was on it or not: a low-quality one is known by the game's name for it.
void NoteItem(const NativeGroundItems::UnitLabel& item);

// See interaction_reader.h.
std::string ItemName(uint32_t id, uint32_t classId, uint32_t quality);
bool HandSpeech();
void SetHandSpeech(bool enabled);
void Reset();
// Where the item that left the hand went, and whether the game took an equip, may still be said.
bool Settles();
bool Equips();
}
