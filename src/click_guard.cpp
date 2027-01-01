#include "click_guard.h"

#include "async_log.h"
#include "inventory_arrival_service.h"
#include "item_hand_reader.h"
#include "menu_cursor_service.h"
#include "menu_cursor_words.h"
#include "menu_mouse.h"
#include "native_ground_items.h"
#include "place_speech.h"
#include "press_gate.h"
#include "screen_reader.h"
#include "speech_strings.h"

namespace D2RAccess::ClickGuard {
namespace {
struct Last { MenuCursor::Place place; uint32_t item = 0; uint32_t moves = 0; };
Last g_last;

uint32_t ItemHere(const MenuModel::Entry& entry) {
	return NativeGroundItems::ItemUnitLabel(MenuModel::ItemAt(entry, MenuCursorService::At())).id;
}
bool ForItems(const MenuModel::Entry& entry) {
	return entry.kind == UiText::Kind::InventoryGrid || entry.kind == UiText::Kind::InventorySlot || entry.belt;
}
}

bool HeldBack(const D2RL::PluginContext* context, uint64_t now, const MenuModel::Entry& entry) {
	const bool followUp = g_last.place.widget && g_last.moves == MenuCursorService::KeyMoves();
	// What the last press moved can have left another item where the cursor is: the menu is looked at again first, which
	// has the new one named. `entry` is not read after it.
	const bool forItems = ForItems(entry);
	if (followUp) MenuCursorService::Refresh(context, now);
	const auto* here = MenuModel::EntryOf(MenuCursorService::At().widget);
	if (!here) return false;
	const uint32_t item = ItemHere(*here);
	const PressGate::Before before{
		.underWay = MenuMouse::Busy() && g_last.place == MenuCursorService::At(),
		.onItem = forItems || item != 0 || MenuCursorService::Holding(),
		.owed = InventoryArrivalService::Asking() || ItemHandReader::Equips() || ItemHandReader::Settles(),
		.followUp = followUp,
		.another = item != 0 && item != g_last.item,
		.named = PlaceSpeech::Shared().Named(MenuCursorWords::Here()),
	};
	if (!PressGate::NotYet(before)) return false;
	AsyncLog::InfoF(context, "[cursor] no click on %s yet: under_way=%d owed=%d another=%d named=%d", here->name.c_str(),
		before.underWay ? 1 : 0, before.owed ? 1 : 0, before.another ? 1 : 0, before.named ? 1 : 0);
	InventoryArrivalService::KeptBack();
	ScreenReader::Speak(Strings::Current().notYet, true);
	return true;
}

void Sent(const MenuModel::Entry& entry) {
	g_last = {MenuCursorService::At(), ItemHere(entry), MenuCursorService::KeyMoves()};
}

void Reset() { g_last = {}; }
}
