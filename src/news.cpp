#include "news.h"

#include "async_log.h"
#include "body_state.h"
#include "enemies_about.h"
#include "game_session.h"
#include "kill_notice.h"
#include "play_screen.h"
#include "screen_reader.h"
#include "stopwatch.h"
#include "tutorial.h"

#include <windows.h>

#include <array>
#include <atomic>
#include <string>

namespace D2RAccess::News {
namespace {
const D2RL::PluginContext* g_context = nullptr;
Board g_board;
uint64_t g_fought = 0;
std::array<std::atomic<bool>, TopicCount> g_off{};

void LogKind(const char* what, Kind kind, uint32_t about) {
	const auto name = RowOf(kind).name;
	AsyncLog::InfoF(g_context, "%s %.*s %u", what, static_cast<int>(name.size()), name.data(), about);
}

void OnSession(const D2RL::PluginContext*, const GameSession::Event& event) {
	if (event.kind == GameSession::Kind::Left) g_board.LeaveGame();
	else if (event.now.level && event.now.level != event.before.level) g_board.EnterArea();
}
}

void Note(Fact fact) {
	const auto topic = RowOf(fact.kind).topic;
	if (topic && !On(*topic)) return LogKind("[speech] silent, switched off,", fact.kind, fact.about);
	LogKind("[news] noted", fact.kind, fact.about);
	// It is said at the next silence, which in test mode is a pretended one: this is when the mod knew.
	Stopwatch::Mark(g_context, (std::string("noted ") + std::string(RowOf(fact.kind).name)).c_str());
	g_board.Note(std::move(fact), GetTickCount64());
}

bool Told(Kind kind, std::optional<uint32_t> about) { return g_board.Told(kind, about); }
bool Waits(Kind kind) { return g_board.Waits(kind); }
bool Calm() {
	if (!GameSession::Now().ready) return true;
	// In this order: whether the last one's death has been told of is asked of the look that found nobody alive.
	return PlayScreen::InPlay() && !EnemiesAbout::Any().value_or(false) && !KillNotice::Unnoted();
}
void Fought() { g_fought = GetTickCount64(); }
uint64_t LastFought() { return g_fought; }

bool On(Topic topic) { return !g_off[static_cast<size_t>(topic)]; }
void SetOn(Topic topic, bool on) { g_off[static_cast<size_t>(topic)] = !on; }

bool Register(const D2RL::PluginContext* context) {
	g_context = context;
	return GameSession::Subscribe("news", GameSession::Kind::Left | GameSession::Kind::Level, OnSession);
}

void Unregister() {
	GameSession::Unsubscribe(OnSession);
	g_board = {};
	g_context = nullptr;
}

void Tick() {
	if (GameSession::Now().ready && BodyState::Now().body == BodyState::Body::Down) g_board.LieDead();
	if (ScreenReader::Quiet())
		// The world is looked at for enemies only while there is something for a calm to say.
		if (const bool calm = g_board.Waits(Question::New) && !Tutorial::Busy() && Calm();
			const auto line = g_board.Next(GetTickCount64(), calm, Strings::Current())) {
			const auto name = RowOf(line->kind).name;
			AsyncLog::InfoF(g_context, "[news] %.*s after %llu ms", static_cast<int>(name.size()), name.data(), static_cast<unsigned long long>(line->waited));
			ScreenReader::Speak(line->text, false);
		}
	for (const auto& event : g_board.TakeEvents())
		LogKind((std::string("[speech] silent, ") + std::string(Text(event.reason)) + ",").c_str(), event.kind, event.about);
}
bool WaitsForGap() { return g_board.WaitsForGap(); }
}
