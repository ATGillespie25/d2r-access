#include "game_turns.h"

#include "game_session.h"

#include <windows.h>

namespace D2RAccess::GameTurns {
namespace {
// Tells a turn asked for before Forget from one asked for after it.
std::atomic<uint64_t> g_generation{0};
std::atomic<bool> g_asked{false};
uint64_t g_session = 0;

void __cdecl OnTurn(const D2RL::PluginContext*, void* generation) noexcept {
	if (reinterpret_cast<uint64_t>(generation) != g_generation.load()) return;
	++Detail::g_count;
	g_asked = false;
}
}

bool Ask(const D2RL::PluginContext* context) {
	if (const auto session = GameSession::Now().session; session != g_session) {
		g_session = session;
		Forget();
	}
	if (g_asked) return true;
	const D2RL::ThreadService* threads = nullptr;
	if (context->QueryService(&threads) != D2RL::ServiceQueryResult::Success || !D2RL::HasThreadServiceField(threads, D2RL::ThreadServiceRequiredSize)) return false;
	g_asked = true; // before the call: the other thread may be faster
	if (threads->runOnGameThread(context, OnTurn, reinterpret_cast<void*>(g_generation.load())) == D2RL::Threads::Result::Success) return true;
	g_asked = false;
	return false;
}

AnswerClock Clock(const D2RL::PluginContext* context) {
	// Asked first: a turn that comes between the two is one that was already under way.
	const bool host = Ask(context);
	return {.ms = GetTickCount64(), .host = host, .turns = Count()};
}

void Forget() {
	++g_generation;
	g_asked = false;
}
}
