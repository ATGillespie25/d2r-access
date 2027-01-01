#include "first_order.h"

#include "async_log.h"
#include "body_state.h"
#include "game_session.h"
#include "keyboard_service.h"
#include "native_actions.h"
#include "test_mode.h"

#include <cmath>

namespace D2RAccess::FirstOrder {
namespace { Watch g_watch; }

void Tick(const D2RL::PluginContext* context) {
	if (!TestMode::On()) return;
	const auto game = GameSession::Now();
	const auto& body = BodyState::Now();
	if (!g_watch.Due(game.ready ? game.session : 0, KeyboardService::Playing() && body.body == BodyState::Body::Standing)) return;
	// The cell itself, not the nearest one to the place in it: that could be a step away.
	if (!NativeActions::MoveTo({std::floor(body.at.x), std::floor(body.at.y)}, false, true)) return;
	g_watch.Given(game.session);
	AsyncLog::Info(context, "[test] the first order of this game: to stay where the character stands");
}
}
