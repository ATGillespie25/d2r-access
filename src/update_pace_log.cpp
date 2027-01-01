#include "update_pace_log.h"

#include "async_log.h"
#include "game_session.h"
#include "update_pace.h"

namespace D2RAccess::UpdatePaceLog {
namespace {
UpdatePace g_pace;

const char* Words(UpdatePace::Why why) {
	switch (why) {
	case UpdatePace::Why::First: return "at the start";
	case UpdatePace::Why::Area: return "in a new area";
	case UpdatePace::Why::Changed: return "another pace than before";
	}
	return "";
}
}

void Tick(const D2RL::PluginContext* context, uint64_t now) {
	const auto state = GameSession::Now();
	// A level's number has three digits at most.
	const uint64_t place = state.ready && state.level > 0 ? state.session * 1000 + static_cast<uint64_t>(state.level) : 0;
	if (const auto line = g_pace.Next(place, now))
		AsyncLog::InfoF(context, "[pace] %.1f updates a second, longest gap %llu ms, %s (area %d)", static_cast<double>(line->tenths) / 10.0,
			static_cast<unsigned long long>(line->longest), Words(line->why), state.level);
}
}
