#include "navigation_mode_service.h"

#include "async_log.h"
#include "navigation_mode.h"
#include "radar_config.h"
#include "screen_reader.h"
#include "speech_strings.h"

#include <atomic>
#include <string_view>

namespace D2RAccess::NavigationModeService {
namespace {
enum class Command { None, Exploration, Full, Status };
const D2RL::PluginContext* g_context = nullptr;
std::atomic<Command> g_command{Command::None};

auto Console(D2R::Game::Client*, const D2RL::ConsoleCommandContext* command, void*) noexcept -> D2RL::ConsoleCommandResult {
	if (!command) return D2RL::ConsoleCommandResult::Failed;
	const std::string_view arg(command->args ? command->args : "", command->args ? command->argsLength : 0);
	if (arg == "exploration") g_command = Command::Exploration;
	else if (arg == "full") g_command = Command::Full;
	else if (arg == "status") g_command = Command::Status;
	else return D2RL::ConsoleCommandResult::InvalidArguments;
	return D2RL::ConsoleCommandResult::Handled;
}
}

void Register(const D2RL::PluginContext* context) {
	g_context = context;
	NavigationMode::SetFullAssistance(RadarConfig::ReadNavigation(context).fullAssistance);
	(void)context->RegisterConsoleCommand("access-navigation", Console, "What guidance and the scanner may use: exploration|full|status.");
	AsyncLog::InfoF(context, "[navigation] full_assistance=%u", NavigationMode::FullAssistance() ? 1u : 0u);
}

void Tick() {
	const auto command = g_command.exchange(Command::None);
	if (command == Command::None) return;
	if (command != Command::Status) NavigationMode::SetFullAssistance(command == Command::Full);
	const bool full = NavigationMode::FullAssistance();
	const auto& strings = Strings::Current();
	ScreenReader::Speak(full ? strings.navigationFullAssistance : strings.navigationExploration, true);
	AsyncLog::InfoF(g_context, "[navigation] full_assistance=%u", full ? 1u : 0u);
}

void Set(bool fullAssistance) { g_command = fullAssistance ? Command::Full : Command::Exploration; }

void Unregister() {
	g_context = nullptr;
	g_command = Command::None;
	NavigationMode::SetFullAssistance(false);
}
}
