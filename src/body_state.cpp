#include "body_state.h"

#include "native_actions.h"

namespace D2RAccess::BodyState {
namespace {
Reading g_now;
}

void Sample() {
	const auto state = NativeActions::ReadMoveState();
	g_now = {};
	if (!state.read) return;
	constexpr double Scale = GroundItemLayout::PositionScale;
	g_now = {.read = true, .body = BodyOf(state.mode), .at = {state.x / Scale, state.y / Scale}, .mode = state.mode, .pathType = state.pathType,
		.rawX = state.x, .rawY = state.y};
}

const Reading& Now() { return g_now; }
}
