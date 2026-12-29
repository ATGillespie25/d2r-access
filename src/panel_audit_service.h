#pragma once

#include <D2RLPlugin/api.h>

// Logs each way the panels open by the messages differ from those the game shows (panel_audit.h): what PanelState has
// to settle, and windows no live run has seen yet. It changes nothing. UI thread, right after PanelList.
namespace D2RAccess::PanelAuditService {
void Tick(const D2RL::PluginContext* context);
}
