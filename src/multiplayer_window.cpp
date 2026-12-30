#include "multiplayer_window.h"

#include "native_ui.h"
#include "native_widgets.h"
#include "panel_state.h"

#include <algorithm>
#include <string>
#include <utility>
#include <vector>

namespace D2RAccess::MultiplayerWindow {
namespace {
constexpr int FrontDepth = 3;      // policy: a panel in front stands no deeper than this inside the window
constexpr size_t MaxWidgets = 256; // and this many are looked at for it
}

bool Open() { return std::ranges::find(PanelState::OpenPanels(), Panel) != PanelState::OpenPanels().end(); }

Front FrontOf(uintptr_t panel) {
	Front front;
	int best = 0;
	std::vector<std::pair<uintptr_t, int>> pending{{panel, 0}};
	for (size_t i = 0; panel && i < pending.size(); ++i) {
		const auto [widget, depth] = pending[i];
		if (!NativeUi::Visible(widget)) continue;
		if (i) {
			std::string name = NativeWidgets::ReadName(widget);
			// A form's inner panel is the form.
			if (const int rank = Rank(name); rank > best) { best = rank; front = {widget, std::string(Panel) + '/' + name}; }
		}
		if (depth == FrontDepth) continue;
		for (const uintptr_t child : NativeUi::Children(widget))
			if (pending.size() < MaxWidgets) pending.push_back({child, depth + 1});
	}
	return front;
}
}
