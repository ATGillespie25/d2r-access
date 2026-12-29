#include "panel_audit_service.h"

#include "async_log.h"
#include "native_ui.h"
#include "native_widgets.h"
#include "panel_audit.h"
#include "panel_state.h"

#include <windows.h>

#include <algorithm>
#include <string>
#include <utility>
#include <vector>

namespace D2RAccess::PanelAuditService {
namespace {
PanelAudit::Watch g_watch;
double g_mostMs = 0;
unsigned g_settledSaid = 1; // the count of settled differences is logged at 1, 2, 4 and so on

double Now() {
	LARGE_INTEGER frequency{}, count{};
	QueryPerformanceFrequency(&frequency);
	QueryPerformanceCounter(&count);
	return 1000.0 * static_cast<double>(count.QuadPart) / static_cast<double>(frequency.QuadPart);
}

std::string Joined(const std::vector<std::string>& names) {
	std::string text;
	for (const auto& name : names) {
		if (!text.empty()) text += ", ";
		text += name;
	}
	return "[" + text + "]";
}

// Why the game's list does not have a panel the messages do.
std::string Missing(const std::string& name) {
	const uintptr_t panel = NativeWidgets::FindPanel(name);
	return name + (!panel ? " (not found)" : !NativeUi::Visible(panel) ? " (hidden)" : " (not listed)");
}
}

void Tick(const D2RL::PluginContext* context) {
	if (!NativeWidgets::SupportsTree()) return;
	const double start = Now();
	// The game's list: every panel its manager holds that is shown. It holds loaded ones that are hidden as well.
	std::vector<std::pair<std::string, uintptr_t>> shown;
	std::vector<std::string> game;
	for (const uintptr_t panel : NativeUi::Panels()) {
		if (!NativeUi::Visible(panel)) continue;
		std::string name = NativeWidgets::ReadName(panel);
		if (name.empty()) continue;
		game.push_back(name);
		shown.emplace_back(std::move(name), panel);
	}
	const auto& messages = PanelState::OpenPanels();
	const auto report = g_watch.Note(messages, game);
	const double took = Now() - start;
	g_mostMs = std::max(g_mostMs, took);
	if (g_watch.Settled() >= g_settledSaid) {
		AsyncLog::InfoF(context, "[panels] %u differences have gone by the next update so far", g_watch.Settled());
		g_settledSaid *= 2;
	}
	if (!report) return;
	if (report->onlyMessages.empty() && report->onlyGame.empty()) {
		AsyncLog::InfoF(context, "[panels] the lists agree again");
	} else {
		std::vector<std::string> ours, theirs;
		for (const auto& name : report->onlyMessages) ours.push_back(Missing(name));
		for (const auto& name : report->onlyGame) {
			const auto found = std::ranges::find(shown, name, &std::pair<std::string, uintptr_t>::first);
			theirs.push_back(found != shown.end() && NativeUi::DrawsNothing(found->second) ? name + " (draws nothing)" : name);
		}
		AsyncLog::InfoF(context, "[panels] differ: only from messages %s, only in the game %s", Joined(ours).c_str(), Joined(theirs).c_str());
	}
	AsyncLog::InfoF(context, "[panels] from messages, oldest first: %s", Joined(messages).c_str());
	AsyncLog::InfoF(context, "[panels] in the game: %s; %u gone by the next update; this check %.2f ms, most %.2f ms",
		Joined(game).c_str(), g_watch.Settled(), took, g_mostMs);
}
}
