#include "weapon_swap_order.h"

#include "async_log.h"
#include "game_turns.h"
#include "native_swap.h"
#include "native_weapon_set.h"
#include "news.h"
#include "screen_reader.h"
#include "skill_key_service.h"
#include "speech_strings.h"
#include "swap_answer.h"

namespace D2RAccess::WeaponSwapOrder {
namespace {
SwapAnswer::Watch g_watch;
}

void Give(const D2RL::PluginContext* context) {
	const auto set = NativeWeaponSet::SecondSet();
	const auto clock = GameTurns::Clock(context);
	// The game's own word on it can't be had by asking (docs/skill-hotkeys.md, "How a cast is known").
	const bool striking = SkillKeyService::Casting();
	const bool sent = SwapAnswer::Sends(clock.host, striking) && NativeSwap::Swap(context) == NativeSwap::Result::Asked;
	AsyncLog::InfoF(context, "[swap] %s, %s, the character %s", sent ? "sent" : "not sent", clock.host ? "as host" : "as guest", striking ? "strikes" : "is free");
	if (!sent) {
		ScreenReader::Speak(Strings::Current().refused, true);
		return;
	}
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
