#include "panel_audit_service.h"

#include "async_log.h"
#include "native_ui.h"
#include "native_widgets.h"
#include "panel_audit.h"
#include "panel_list.h"
#include "panel_state.h"

#include <cstdint>
#include <string>
#include <vector>

namespace D2RAccess::PanelAuditService {
namespace {
PanelAudit::Watch g_watch;
unsigned g_settledSaid = 1; // the count of settled differences is logged at 1, 2, 4 and so on

std::string Joined(const std::vector<std::string>& names) {
	std::string text;
	for (const auto& name : names) {
		if (!text.empty()) text += ", ";
		text += name;
	}
	return "[" + text + "]";
}
}

void Tick(const D2RL::PluginContext* context) {
	const auto& game = PanelList::Shown();
	if (game.empty()) return;
	const auto report = g_watch.Note(PanelState::Told(), game);
	if (g_watch.Settled() >= g_settledSaid) {
		AsyncLog::InfoF(context, "[panels] %u differences have gone by the next update so far", g_watch.Settled());
		g_settledSaid *= 2;
	}
	if (!report) return;
	if (report->onlyMessages.empty() && report->onlyGame.empty()) {
		AsyncLog::InfoF(context, "[panels] the lists agree again");
	} else {
		std::vector<std::string> ours, theirs;
		for (const auto& name : report->onlyMessages) ours.push_back(name + (NativeWidgets::FindPanel(name) ? " (hidden)" : " (not found)"));
		for (const auto& name : report->onlyGame) theirs.push_back(NativeUi::DrawsNothing(NativeWidgets::FindPanel(name)) ? name + " (draws nothing)" : name);
		AsyncLog::InfoF(context, "[panels] differ: only from messages %s, only in the game %s", Joined(ours).c_str(), Joined(theirs).c_str());
	}
	AsyncLog::InfoF(context, "[panels] from messages, oldest first: %s", Joined(PanelState::Told()).c_str());
	AsyncLog::InfoF(context, "[panels] in the game: %s; %u gone by the next update", Joined(game).c_str(), g_watch.Settled());
	AsyncLog::InfoF(context, "[panels] open: %s", Joined(PanelState::OpenPanels()).c_str());
}
}
