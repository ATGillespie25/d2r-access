#pragma once

#include "native_ui.h"
#include "ui_text.h"

#include <cstdint>
#include <string>
#include <vector>

// The mercenary's panel. A skill icon has no text of its own: it is named from
// the tooltip text the panel keeps on it, and the rest is its detail, for J or
// autodetail. Ctrl with the arrows reads the mercenary's statistics there,
// which nothing else reaches from the keyboard; on the controller they are
// Advanced Stats' (the user, 2026-09-28: "skill0, skill1, skill2").
namespace D2RAccess::MercenaryReader {
bool MercenaryPanel(uintptr_t panel);
UiText::Readout MercenarySkill(NativeUi::Focus focus);
std::vector<std::string> MercenaryLines(uintptr_t panel);
}
