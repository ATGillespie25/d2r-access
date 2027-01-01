#include "belt_fill.h"

#include "async_log.h"
#include "belt_fill_watch.h"
#include "game_session.h"
#include "game_turns.h"
#include "inventory_arrival_service.h"
#include "inventory_cursor.h"
#include "item_hand_reader.h"
#include "native_belt_fill.h"
#include "phrase.h"
#include "screen_reader.h"
#include "speech_strings.h"

#include <string>
#include <utility>
#include <vector>

namespace D2RAccess::BeltFill {
namespace {
BeltFillWatch::Watch g_watch;

// An item in hand stops the game from filling: "Refused, Bolts", as a key that a cell won't take.
std::string Refused(const D2RL::PluginContext* context) {
	const auto held = InventoryCursor::Held(context);
	if (!held || !held->id) return Strings::Current().refused;
	return Phrase::Formatted(Strings::Current().outcomeRefused, ItemHandReader::ItemName(held->id, held->classId, held->quality));
}
}

bool Press(const D2RL::PluginContext* context, uintptr_t belt) {
	InventoryArrivalService::KeyAnswering();
	// The server refuses a plan made before it has carried out the last one.
	if (g_watch.Waits()) {
		InventoryArrivalService::KeptBack();
		ScreenReader::Speak(Strings::Current().notYet, true);
		return true;
	}
	std::vector<uint32_t> asked;
	switch (NativeBeltFill::Fill(context, belt, &asked)) {
	case NativeBeltFill::Result::Sent: g_watch.Start(std::move(asked), GameTurns::Clock(context)); return true;
	case NativeBeltFill::Result::Nothing: ScreenReader::Speak(Strings::Current().beltNothing, true); return true;
	case NativeBeltFill::Result::Refused: ScreenReader::Speak(Refused(context), true); return true;
	case NativeBeltFill::Result::Unavailable: break;
	}
	return false;
}

void Tick(const D2RL::PluginContext* context) {
	if (!g_watch.Waits()) return;
	if (!GameSession::Now().ready) { g_watch.Reset(); return; }
	const auto belt = InventoryCursor::Ids(context, D2RL::Items::ItemContainer::Belt);
	if (!belt) return;
	const auto in = g_watch.Look(*belt, GameTurns::Clock(context));
	if (!in) return;
	const auto words = *in ? Phrase::Formatted(Strings::Current().beltFilled, std::to_string(*in)) : std::string(Strings::Current().refused);
	AsyncLog::InfoF(context, "[belt-fill] %d went in -> \"%s\"", *in, words.c_str());
	// It leads what the cursor is on, which waits for it (InventoryArrivalService::Owes).
	ScreenReader::Urge(words);
}

bool Owes() { return g_watch.Waits(); }
void Reset() { g_watch.Reset(); }
}
