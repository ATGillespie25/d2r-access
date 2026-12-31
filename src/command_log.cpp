#include "command_log.h"

#include "async_log.h"
#include "stopwatch.h"
#include "test_mode.h"

#include <array>
#include <atomic>
#include <cstddef>
#include <cstdio>
#include <string>

namespace D2RAccess::CommandLog {
namespace {
using namespace D2RL::Network;

constexpr uint8_t Heartbeat = 0x8F; // network.h, ServerCommandEvent
constexpr size_t Room = 256;        // policy: more than comes between two updates; what doesn't fit is counted

struct Seen {
	uint32_t opcode = 0, size = 0, client = 0, owner = 0, flags = 0;
	int64_t result = 0;
	Stopwatch::Moment at;
};
// One thread puts in and the UI thread takes out: the callbacks must not wait for a lock.
class Ring {
public:
	void Put(const Seen& seen) noexcept {
		const size_t end = end_.load(std::memory_order_relaxed);
		if (end - begin_.load(std::memory_order_acquire) == Room) { ++lost_; return; }
		items_[end % Room] = seen;
		end_.store(end + 1, std::memory_order_release);
	}
	bool Take(Seen& seen) noexcept {
		const size_t begin = begin_.load(std::memory_order_relaxed);
		if (begin == end_.load(std::memory_order_acquire)) return false;
		seen = items_[begin % Room];
		begin_.store(begin + 1, std::memory_order_release);
		return true;
	}
	unsigned Lost() noexcept { return lost_.exchange(0); }
private:
	std::array<Seen, Room> items_{};
	std::atomic<size_t> begin_{0}, end_{0};
	std::atomic<unsigned> lost_{0};
};
Ring g_commands, g_heartbeats;

const D2RL::PluginContext* g_context = nullptr;
const D2RL::NetworkService* g_network = nullptr;
ClientCommandObserverHandle g_client = InvalidClientCommandObserverHandle;
ServerCommandObserverHandle g_server = InvalidServerCommandObserverHandle;

void __cdecl OnCommand(const D2RL::PluginContext*, const ClientCommandEvent* event, void*) noexcept {
	if (!HasClientCommandEventField(event, ClientCommandEventRequiredSize)) return;
	g_commands.Put({event->opcode, event->size, event->clientId, static_cast<uint32_t>(event->owner), static_cast<uint32_t>(event->flags), event->result, Stopwatch::Now()});
}
void __cdecl OnHeartbeat(const D2RL::PluginContext*, const ServerCommandEvent* event, void*) noexcept {
	if (!HasServerCommandEventField(event, ServerCommandEventRequiredSize)) return;
	g_heartbeats.Put({.opcode = event->opcode, .size = event->size, .owner = static_cast<uint32_t>(event->owner), .flags = static_cast<uint32_t>(event->flags), .at = Stopwatch::Now()});
}

// The host tries a command again in its next turn when the handler returns this (network.h, WrapClientCommandFn). It can
// go on for as long as a blow takes, so the tries are counted and written down as one.
constexpr int64_t TryAgain = 4;
Seen g_tried;
unsigned g_tries = 0;

const char* Handled(uint32_t flags) {
	const auto all = static_cast<ClientCommandFlags>(flags);
	return HasClientCommandFlag(all, ClientCommandFlags::Handled) ? "handled" : HasClientCommandFlag(all, ClientCommandFlags::Dropped) ? "dropped"
		: HasClientCommandFlag(all, ClientCommandFlags::Ignored) ? "ignored" : "unknown";
}
}

bool Register(const D2RL::PluginContext* context) {
	if (!TestMode::On()) return true;
	const D2RL::NetworkService* network = nullptr;
	if (context->QueryService(&network) != D2RL::ServiceQueryResult::Success || !network) {
		AsyncLog::Info(context, "[measure] the loader has no network service: commands are not seen");
		return true;
	}
	g_context = context;
	g_network = network;
	if (D2RL::HasNetworkServiceField(network, D2RL::NetworkServiceUnobserveClientCommandsFieldEnd)) {
		const ClientCommandObserverRegistration all{.structSize = ClientCommandObserverRegistrationSize, .flags = 0,
			.opcodes = {{~0ULL, ~0ULL, ~0ULL, ~0ULL}}, .callback = OnCommand, .userData = nullptr};
		const auto result = network->observeClientCommands(context, &all, &g_client);
		AsyncLog::InfoF(context, "[measure] watching the player's commands: result %u", static_cast<unsigned>(result));
	} else AsyncLog::Info(context, "[measure] this loader does not tell of the player's commands");
	if (D2RL::HasNetworkServiceField(network, D2RL::NetworkServiceUnobserveServerCommandsFieldEnd)) {
		const ServerCommandObserverRegistration beat{.structSize = ServerCommandObserverRegistrationSize, .flags = 0,
			.opcodes = D2RL::ClientCommands::MakeOpcodeMask(Heartbeat), .callback = OnHeartbeat, .userData = nullptr};
		const auto result = network->observeServerCommands(context, &beat, &g_server);
		AsyncLog::InfoF(context, "[measure] watching the heartbeat: result %u", static_cast<unsigned>(result));
	} else AsyncLog::Info(context, "[measure] this loader does not tell of the server's messages");
	return true;
}

namespace {
void Tell(const D2RL::PluginContext* context, const Seen& seen, unsigned tries) {
	char text[160]{};
	std::snprintf(text, sizeof(text), "command 0x%02X size=%u client=%u owner=%u %s result=%lld%s%s", seen.opcode, seen.size, seen.client, seen.owner,
		Handled(seen.flags), static_cast<long long>(seen.result), tries ? " tries=" : "", tries ? std::to_string(tries).c_str() : "");
	Stopwatch::Mark(context, text, seen.at);
}
}

void Tick(const D2RL::PluginContext* context) {
	if (!TestMode::On()) return;
	for (Seen seen; g_commands.Take(seen);) {
		const bool again = g_tries && seen.opcode == g_tried.opcode;
		if (seen.result == TryAgain) {
			if (!again) Tell(context, seen, 0); // the first, for when it reached the server
			g_tried = seen;
			g_tries = again ? g_tries + 1 : 1;
			continue;
		}
		Tell(context, seen, again ? g_tries + 1 : 0);
		if (again) g_tries = 0;
	}
	char text[64]{};
	for (Seen seen; g_heartbeats.Take(seen);) {
		std::snprintf(text, sizeof(text), "heartbeat size=%u", seen.size);
		Stopwatch::Mark(context, text, seen.at);
	}
	if (const unsigned lost = g_commands.Lost() + g_heartbeats.Lost()) AsyncLog::WarnF(context, "[measure] lost %u commands: too many between two updates", lost);
}

void Unregister() {
	if (g_client != InvalidClientCommandObserverHandle) (void)g_network->unobserveClientCommands(g_context, g_client);
	if (g_server != InvalidServerCommandObserverHandle) (void)g_network->unobserveServerCommands(g_context, g_server);
	g_context = nullptr;
	g_network = nullptr;
	g_client = InvalidClientCommandObserverHandle;
	g_server = InvalidServerCommandObserverHandle;
}
}
