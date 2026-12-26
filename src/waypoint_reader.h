#pragma once

#include "native_ui.h"

#include <D2RLPlugin/api.h>

#include <string>

// What the waypoint window says beyond its rows: how its acts are reached, and in the log what
// each row's state was read from. docs/waypoints.md
namespace D2RAccess::WaypointReader {
// The waypoint window's acts are its tabs, which its legends never mention (a tester, 2026-10-20).
// Empty while the window is not open.
std::string WaypointActsHint();
// Each waypoint row focused is logged once with what its state was read from, the
// game's row table (docs/waypoints.md), until the reading is measured live.
void LogWaypointRow(const D2RL::PluginContext* context, NativeUi::Focus focus);
}
