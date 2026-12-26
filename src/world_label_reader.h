#pragma once

#include "native_ui.h"
#include "ui_text.h"

#include <D2RLPlugin/api.h>

#include <cstdint>

// The game's names for what is aimed at in the world, its target's label and the monster health
// plate: which of them is said. A summon by who it is, nothing behind a wall, a monster once it is
// in reach. docs/target-sight.md, docs/attack-reach.md. UI thread.
namespace D2RAccess::WorldLabelReader {
// Every tick, `focus` in a panel included, which ends what was on the plate. `readout` is the label
// found so far, and becomes what is to be said, or empty. `reader` is reset when the same label
// names another unit. True when the readout is a monster's name.
bool Read(const D2RL::PluginContext* context, uint64_t now, NativeUi::Focus focus, UiText::Readout& readout,
	bool& renderedDescription, UiText::Reader& reader);
void Reset();
}
