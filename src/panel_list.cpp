#include "panel_list.h"

#include "async_log.h"
#include "focus_tracker.h"
#include "loader_notifications.h"
#include "native_ui.h"
#include "native_widgets.h"
#include "panel_state.h"

#include <windows.h>

#include <algorithm>
#include <cstdint>
#include <utility>

namespace D2RAccess::PanelList {
namespace {
std::vector<std::string> g_shown;

// The manager's list also holds loaded panels that are hidden.
bool IsShown(std::string_view name, uintptr_t panel) {
	return name == LoaderNotifications::Panel ? LoaderNotifications::Shown(panel) : NativeUi::Visible(panel);
}

void Read() {
	g_shown.clear();
	if (!NativeWidgets::SupportsTree()) return;
	for (const uintptr_t panel : NativeUi::Panels()) {
		std::string name = NativeWidgets::ReadName(panel);
		if (!name.empty() && IsShown(name, panel)) g_shown.push_back(std::move(name));
	}
	if (g_shown.empty()) return; // unreadable for now: the game always shows some panel
	// The game finds by name a panel that stands elsewhere, such as one of the loader's.
	for (const auto& name : PanelState::Told())
		if (std::ranges::find(g_shown, name) == g_shown.end())
			if (const uintptr_t panel = NativeWidgets::FindPanel(name); panel && IsShown(name, panel)) g_shown.push_back(name);
}
}

const std::vector<std::string>& Shown() { return g_shown; }

void Tick(const D2RL::PluginContext* context) {
	Read();
	if (g_shown.empty()) return;
	const auto overruled = PanelState::Sync(g_shown, GetTickCount64());
	for (const auto& name : overruled.closed) AsyncLog::InfoF(context, "[panels] %s is not shown and no message closed it: closed", name.c_str());
	for (const auto& name : overruled.opened) AsyncLog::InfoF(context, "[panels] %s is shown and no message opened it: open", name.c_str());
	if (!overruled.closed.empty() || !overruled.opened.empty()) FocusTracker::PanelsChanged();
}
}
