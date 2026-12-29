#pragma once

#include <D2RLPlugin/api.h>

// Logs each way the open panels kept from messages differ from the game's own list (panel_audit.h). It changes
// nothing. UI thread, after the readers, so that what they open and close in an update is in it.
namespace D2RAccess::PanelAuditService {
void Tick(const D2RL::PluginContext* context);
}
