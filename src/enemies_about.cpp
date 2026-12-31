#include "enemies_about.h"

#include "game_session.h"
#include "play_scene.h"

#include <windows.h>

#include <cstdint>

namespace D2RAccess::EnemiesAbout {
namespace {
constexpr uint64_t LookMs = 200; // GUESS: how often the world is read for it; it decides nothing but the cost
struct Answer {
	uint64_t at = 0, session = 0;
	int level = 0;
	std::optional<bool> any;
} g_answer;
}

std::optional<bool> Any() {
	const auto state = GameSession::Now();
	const uint64_t now = GetTickCount64();
	if (g_answer.at && now - g_answer.at < LookMs && g_answer.session == state.session && g_answer.level == state.level) return g_answer.any;
	Play::Scene scene;
	const bool read = state.ready && Play::Look(state, scene, false) && scene.read;
	g_answer = {now, state.session, state.level, read ? std::optional(!Play::Monsters(scene).empty()) : std::nullopt};
	return g_answer.any;
}

void Reset() noexcept { g_answer = {}; }
}
