#pragma once

#include "native_ui.h"
#include "news.h"
#include "ui_text.h"

#include <D2RLPlugin/api.h>

#include <cstdint>
#include <string>
#include <string_view>

// The game's names for what is aimed at in the world, its target's label and the monster health
// plate: which of them is said. A summon by who it is, nothing behind a wall, a monster once it is
// in reach. docs/target-sight.md, docs/entity-cues.md. UI thread.
namespace D2RAccess::WorldLabelReader {
// Every tick, `focus` in a panel included, which ends what was on the plate. `readout` is the label
// found so far, and becomes what is to be said, or empty. `reader` is reset when the same label
// names another unit. True when the readout is a monster's name.
bool Read(const D2RL::PluginContext* context, NativeUi::Focus focus, UiText::Readout& readout,
	bool& renderedDescription, UiText::Reader& reader);
// A monster's name as news: nothing any more once everybody who bore it is off the screen.
News::Words MonsterWords(std::string text);
// The readout of the last Read is about to be said. One that names no unit is kept, for GameSaid. True when nothing is under
// the pointer either: then it is no label but the game's word for what came of something, "You feel healthy.", and news.
bool Said(std::string_view text, uint64_t now);
// Whether the game itself has told what came of the order given at `ordered` to use `name` (game_word.h).
bool GameSaid(std::string_view name, uint64_t ordered);
void Reset();
}
