#include "keyboard_console.h"

#include "async_log.h"
#include "keyboard_service.h"
#include "movement_service.h"
#include "native_actions.h"
#include "native_world.h"
#include "screen_reader.h"
#include "skill_key_service.h"
#include "speech_strings.h"
#include "steer_service.h"
#include "teleport_probe.h"
#include "trial_switches.h"

#include <atomic>
#include <sstream>
#include <string>

namespace D2RAccess::KeyboardConsole {
namespace {
using NativeActions::Hand;
using Play::Command;
using Play::Lifecycle;
using Radar::Position;

const D2RL::PluginContext* g_context = nullptr;
std::atomic<int> g_testX{0}, g_testY{0};

auto Console(D2R::Game::Client*, const D2RL::ConsoleCommandContext* command, void*) noexcept -> D2RL::ConsoleCommandResult {
	if (!command) return D2RL::ConsoleCommandResult::Failed;
	const std::string args(command->args ? command->args : "", command->args ? command->argsLength : 0);
	std::istringstream words(args);
	std::string word;
	int x = 0, y = 0, read = 0;
	if (args.starts_with("teleport ")) {
		words >> word;
		return TeleportProbe::Queue(words) ? D2RL::ConsoleCommandResult::Handled : D2RL::ConsoleCommandResult::InvalidArguments;
	}
	if (words >> word) ++read;
	if (read && (words >> x)) ++read;
	if (read == 2 && (words >> y)) ++read;
	if (read >= 1 && (word == "run" || word == "plain")) {
		if (read != 3) return D2RL::ConsoleCommandResult::InvalidArguments;
		g_testX = x;
		g_testY = y;
		KeyboardService::PostInPlay(word == "run" ? Command::TestRun : Command::TestPlain);
	} else if (word == "halt") KeyboardService::PostInPlay(Command::TestHalt);
	else if (word == "status") KeyboardService::Post(Command::TestStatus);
	else if (args == "log on") KeyboardService::Post(Command::LogOn);
	else if (args == "log off") KeyboardService::Post(Command::LogOff);
	// The answer is the command said back: the console itself is not read out.
	else if (args == "quick on" || args == "quick off") TrialSwitches::SetQuick(args == "quick on");
	else if (args == "click on" || args == "click off") TrialSwitches::SetClick(args == "click on");
	else if (args == "lockout on" || args == "lockout off") TrialSwitches::SetLockout(args == "lockout on");
	else if (word == "cast" && read == 2 && x >= 1 && x <= Play::SkillSlots) SkillKeyService::Try(x - 1);
	else if (word == "explore") KeyboardService::PostInPlay(Command::Explore);
	else if (word == "retreat") KeyboardService::PostInPlay(Command::Retreat);
	else if (word == "toward" || word == "away") SteerService::Try(word == "toward" ? Command::Toward : Command::Away);
	else if (word == "stop") KeyboardService::PostInPlay(Command::Stop);
	else return D2RL::ConsoleCommandResult::InvalidArguments;
	return D2RL::ConsoleCommandResult::Handled;
}
}

void Run(const Lifecycle& state, Command command) {
	if (command == Command::LogOn || command == Command::LogOff) {
		NativeActions::SetLogging(command == Command::LogOn);
		return;
	}
	if (command == Command::TestStatus) {
		AsyncLog::InfoF(g_context, "[keyboard] status: actions=%u left_skill=%d right_skill=%d mode=%d level=%d came_from=%d",
			NativeActions::Available() ? 1u : 0u, NativeActions::SelectedSkill(Hand::Left),
			NativeActions::SelectedSkill(Hand::Right), static_cast<int>(MovementService::CurrentMode()), state.level, state.cameFrom);
		return;
	}
	if (command == Command::TestHalt) { (void)NativeActions::Halt(); return; }
	Radar::World world;
	if (!NativeWorld::Read(state.player, state.session, state.level, world)) {
		AsyncLog::Info(g_context, "[keyboard] test: the world could not be read");
		return;
	}
	const Position aim{world.player.x + g_testX.load(), world.player.y + g_testY.load()};
	AsyncLog::InfoF(g_context, "[keyboard] test: from %.0f,%.0f to %.0f,%.0f %s", world.player.x, world.player.y, aim.x, aim.y,
		command == Command::TestPlain ? "plain" : "as a click");
	(void)NativeActions::MoveTo(aim, true, command == Command::TestPlain);
}

void Register(const D2RL::PluginContext* context) {
	g_context = context;
	(void)context->RegisterConsoleCommand("access-actions", Console,
		"Keyboard actions: run|plain <dx> <dy>, teleport <dx> <dy>|up|down|left|right|range <n>...|clear, halt, status, log on|off, quick on|off (trial: skill keys by the game's own quick cast), click on|off (trial: F by the game's own click), lockout on|off (that trial's wait before a second way out), cast <slot>, explore, retreat, stop, toward, away (held for 2 seconds).");
}

void Reset() { g_context = nullptr; }
}
