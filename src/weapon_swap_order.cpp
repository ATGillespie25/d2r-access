#include "weapon_swap_order.h"

#include "async_log.h"
#include "body_state.h"
#include "game_turns.h"
#include "native_swap.h"
#include "native_weapon_set.h"
#include "news.h"
#include "screen_reader.h"
#include "speech_strings.h"
#include "swap_answer.h"

namespace D2RAccess::WeaponSwapOrder {
namespace {
SwapAnswer::Watch g_watch;
}

void Give(const D2RL::PluginContext* context) {
	const auto set = NativeWeaponSet::SecondSet();
	const auto clock = GameTurns::Clock(context);
	const auto body = BodyState::Now().body;
	// The server refuses it in the middle of a blow. A host is told so by the game's next turn; a guest would only find out
	// by waiting, so there it isn't sent at all, and "Refused" is true at once.
	const bool striking = body == BodyState::Body::Acting;
	if ((striking && !clock.host) || NativeSwap::Swap(context) != NativeSwap::Result::Asked) {
		if (striking && !clock.host) AsyncLog::Info(context, "[swap] not sent: the character strikes, and the host would refuse it");
		ScreenReader::Speak(Strings::Current().refused, true);
		return;
	}
	AsyncLog::InfoF(context, "[swap] sent with the body %u, %s", static_cast<unsigned>(body), clock.host ? "as host" : "as guest");
	if (set) g_watch.Ordered(*set, clock);
}

void Tick(const D2RL::PluginContext* context) {
	if (!g_watch.Owes()) return;
	const auto clock = GameTurns::Clock(context);
	if (g_watch.Look(NativeWeaponSet::SecondSet(), clock) != SwapAnswer::Answer::Refused) return;
	AsyncLog::InfoF(context, "[swap] the set in use did not change: refused, %s", clock.host ? "by the game's turn" : "by time");
	News::Note(News::Kind::Outcome, Strings::Current().refused);
}

bool Owes() { return g_watch.Owes(); }
void Reset() { g_watch.Reset(); }
}
