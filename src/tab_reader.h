#pragma once

#include "native_ui.h"
#include <span>

namespace D2RAccess::TabReader {
// "Page 2" for a tab shown with no caption, by its index in the bar; "" for none.
std::string PageName(int index);
// A tab's words as they are said: the act for the waypoint window's bar and the quest log's, else `caption`.
std::string Caption(uintptr_t panel, int index, std::string caption);
// Observe visible tab bars, including bars outside the panel holding focus.
// Returns only changed tab labels, never their unselected siblings.
std::string Update(std::span<const uintptr_t> panels, NativeUi::Focus focus, bool suspended);
std::string Selected(uintptr_t panel);
// Bar name, index and text of the last change, for the log.
std::string Detail();
void Reset();
}
