#pragma once

#include "place_speech.h"

#include <D2RLPlugin/api.h>

// What the cursor says of the place it is on, after it has landed: again when asked, and what no reader named.
// MenuCursorService::SayAgain, NameAgain and NameIfSilent are defined beside these. It keeps no state: the place
// and whether the keyboard has the menu are asked of MenuCursorService. UI thread only.
namespace D2RAccess::MenuCursorWords {
// The cursor's place, as PlaceSpeech knows it.
PlaceSpeech::Place Here();
// The place again: by the reader that said it, or by the cursor when it named the place itself.
void Repeat(const D2RL::PluginContext* context);
}
