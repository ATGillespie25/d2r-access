#include "loader_notifications.h"

#include "async_log.h"
#include "native_ui.h"
#include "native_widgets.h"
#include "panel_state.h"
#include "panel_text.h"
#include "screen_reader.h"
#include "ui_text.h"

#include <windows.h>

#include <algorithm>
#include <cstdint>
#include <string>

namespace D2RAccess::LoaderNotifications {
namespace {
constexpr uint64_t PollMs = 250; // policy: how often the open pane is read again
std::string g_notice;
uint64_t g_poll = 0;
}

bool Shown(uintptr_t panel) { return panel && NativeUi::Visible(panel) && NativeUi::Enabled(panel).value_or(false); }

bool Sync(const D2RL::PluginContext* context) {
	// D2RCore 1.4.1-beta RVA 0x3C4A80 handles Toggle without a PanelManager
	// message, so nothing but this look opens it here at once.
	const auto& open = PanelState::OpenPanels();
	const bool tracked = std::ranges::find(open, Panel) != open.end();
	if (!tracked && std::ranges::find(open, "MainMenuPanel") == open.end()) return false;
	const bool shown = Shown(NativeWidgets::FindPanel(Panel));
	if (shown == tracked) return false;
	if (shown) PanelState::Opened(Panel);
	else PanelState::Closed(Panel);
	AsyncLog::InfoF(context, "[modal] loader notification center %s", shown ? "opened" : "closed");
	return true;
}

void Opened() {
	g_notice.clear();
	g_poll = GetTickCount64(); // queue details after the cursor names its first control
}

// The loader reuses the detail pane when a row is selected. Its visible labels
// are informative even when disabled, and the Close button keeps its own focus.
void Tick() {
	const uint64_t now = GetTickCount64();
	if (now - g_poll < PollMs) return;
	g_poll = now;
	const uintptr_t panel = NativeWidgets::FindPanel(Panel);
	if (!panel) return;
	const auto snapshot = NativeUi::Snapshot(panel, 0);
	const auto read = [&](std::string_view name) {
		const auto node = std::ranges::find(snapshot.nodes, name, &UiText::Node::name);
		return node == snapshot.nodes.end() ? std::string{} : UiText::Clean(node->text);
	};
	std::string text;
	for (const auto box : Detail) PanelText::Append(text, read(box));
	if (text.empty()) text = read(Empty);
	if (text.empty() || text == g_notice) return;
	g_notice = text;
	ScreenReader::Speak(text, false);
}
}
