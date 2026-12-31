#include "boss_life_service.h"
#include "async_log.h"
#include "boss_life.h"
#include "game_session.h"
#include "kill_notice.h"
#include "native_actions.h"
#include "native_entities.h"
#include "native_status.h"
#include "news.h"
#include "mod_config.h"
#include "play_scene.h"
#include "play_screen.h"
#include "screen_reader.h"
#include "speech_strings.h"

#include <windows.h>
#include <algorithm>
#include <atomic>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace D2RAccess::BossLifeService {
namespace {
enum class Command { None, On, Off, Status };
// A blow lands in a fraction of a second; a step is spoken within one more poll.
constexpr uint64_t PollMs = 200;

const D2RL::PluginContext* g_context = nullptr;
std::atomic<Command> g_command{Command::None};
BossLife::Tracker g_tracker;
bool g_enabled = true;
int g_turns = 0;
uint64_t g_lastPoll = 0;

auto Console(D2R::Game::Client*, const D2RL::ConsoleCommandContext* command, void*) noexcept -> D2RL::ConsoleCommandResult {
	if (!command) return D2RL::ConsoleCommandResult::Failed;
	const std::string_view arg(command->args ? command->args : "", command->args ? command->argsLength : 0);
	if (arg == "status") g_command = Command::Status;
	else return D2RL::ConsoleCommandResult::InvalidArguments;
	return D2RL::ConsoleCommandResult::Handled;
}

// Nothing when the units cannot be read, so a failed read never drops a baseline.
std::optional<std::vector<BossLife::Reading>> Read(const Play::Lifecycle& state) {
	std::vector<EntityModel::Entity> entities;
	if (!NativeEntities::Read(state.player, state.session, entities)) return std::nullopt;
	std::vector<BossLife::Reading> readings;
	for (const auto& entity : entities) {
		if (entity.kind != EntityModel::Kind::Enemy || !entity.enemy.boss) continue;
		if (const auto life = NativeStatus::MonsterLife(entity.id)) readings.push_back({entity.id, entity.name, *life});
	}
	// The living units no longer list a boss that has just died; its own unit says so.
	for (const auto& followed : g_tracker.Followed()) {
		if (std::any_of(readings.begin(), readings.end(), [&](const auto& reading) { return reading.id == followed.id; })) continue;
		if (const auto life = NativeStatus::MonsterLife(followed.id); life && *life == 0)
			readings.push_back({followed.id, followed.name, 0});
	}
	return readings;
}

// "Andariel, 48 percent", if it is still under the step it fell through.
std::string LifeNow(const BossLife::Alert& alert) {
	const auto life = NativeStatus::MonsterLife(alert.id);
	if (!life || *life == 0 || !Vitals::StillUnder(Vitals::BossSteps, alert.percent, *life)) return {}; // a death is told apart
	return Play::Format(Strings::Current().bossLife, alert.name.c_str(), *life);
}

void Announce(const D2RL::PluginContext* context, const std::vector<BossLife::Alert>& alerts) {
	for (const auto& alert : alerts) {
		AsyncLog::InfoF(context, "[boss-life] %s, %d", alert.name.c_str(), alert.percent);
		if (alert.percent != 0) {
			News::Note({.kind = News::Kind::BossLife, .words = [alert] { return LifeNow(alert); }, .about = alert.id});
			continue;
		}
		EntityModel::Entity boss{.id = alert.id, .kind = EntityModel::Kind::Enemy, .name = alert.name};
		boss.enemy.boss = true;
		boss.unit = static_cast<uint8_t>(NativeActions::Unit::Monster);
		KillNotice::Died(boss, false);
	}
}
}

bool Register(const D2RL::PluginContext* context) {
	if (!context) return false;
	g_context = context;
	if (!GameSession::Available()) { Unregister(); return false; }
	g_enabled = ModConfig::ReadBossLife(context).enabled.value_or(true);
	(void)context->RegisterConsoleCommand("access-boss-life", Console, "Boss life announcements: status.");
	AsyncLog::InfoF(context, "[boss-life] registered enabled=%u", g_enabled);
	return true;
}

void Tick(const D2RL::PluginContext* context) {
	const auto command = g_command.exchange(Command::None);
	if (command == Command::On || command == Command::Off) { g_enabled = command == Command::On; g_tracker.Reset(); }
	if (command != Command::None) ScreenReader::Speak(g_enabled ? Strings::Current().bossLifeEnabled : Strings::Current().bossLifeDisabled, true);
	const auto state = GameSession::Now();
	if (state.Turns() != g_turns) { g_turns = state.Turns(); g_tracker.Reset(); }
	// A paused game deals no damage; menus keep the last baseline, so nothing repeats on return.
	if (!g_enabled || !state.ready || !PlayScreen::InPlay()) return;
	const uint64_t now = GetTickCount64();
	if (now - g_lastPoll < PollMs) return;
	g_lastPoll = now;
	if (const auto readings = Read(state)) Announce(context, g_tracker.Update(*readings));
}

bool Enabled() { return g_enabled; }
void SetEnabled(bool on) { g_command = on ? Command::On : Command::Off; }

void Unregister() {
	g_tracker.Reset();
	g_context = nullptr;
	g_command = Command::None;
	g_enabled = true;
	g_turns = 0;
	g_lastPoll = 0;
}
}
