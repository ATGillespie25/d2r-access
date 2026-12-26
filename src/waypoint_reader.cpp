#include "waypoint_reader.h"

#include "async_log.h"
#include "controller_text.h"
#include "native_waypoints.h"
#include "native_widgets.h"
#include "panel_state.h"
#include "speech_strings.h"

#include <algorithm>
#include <cstdio>
#include <string_view>

namespace D2RAccess::WaypointReader {
namespace {
constexpr std::string_view WaypointsPanelPrefix = "WaypointsPanel";
uintptr_t g_loggedRow = 0;
}

std::string WaypointActsHint() {
	const auto& open = PanelState::OpenPanels();
	if (std::ranges::none_of(open, [](const std::string& panel) { return panel.starts_with(WaypointsPanelPrefix); })) return {};
	const std::string right(ControllerText::Button(ControllerText::TabRightGlyph)), left(ControllerText::Button(ControllerText::TabLeftGlyph));
	char hint[200]{};
	std::snprintf(hint, sizeof hint, Strings::Current().hintWaypointActs, right.c_str(), left.c_str());
	return hint;
}

void LogWaypointRow(const D2RL::PluginContext* context, NativeUi::Focus focus) {
	if (!focus.widget || focus.widget == g_loggedRow || !NativeWidgets::ReadName(focus.panel).starts_with(WaypointsPanelPrefix)) return;
	g_loggedRow = focus.widget;
	const auto name = NativeWidgets::ReadName(focus.widget);
	const auto row = NativeWaypoints::Read(focus.panel, name);
	D2RAccess::AsyncLog::InfoF(context, "[waypoint] row %s -> %s (tab=%d rows=%d level=%d open=%u player=%d)", name.c_str(),
		NativeWaypoints::Name(row.state), row.tab, row.count, row.level, static_cast<unsigned>(row.open), row.player);
}
}
