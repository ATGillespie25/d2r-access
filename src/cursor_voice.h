#pragma once

#include "place_speech.h"

#include <D2RLPlugin/api.h>

#include <cstdint>
#include <string>

// What the keyboard's cursor says of where it is when no reader does, so that no move passes in silence: a place or a
// tab is waited for a moment and then named here. UI thread. docs/keyboard-play.md
namespace D2RAccess::CursorVoice {
// The cursor is on a place its readers have yet to name, which is called `name` if they don't.
void Expect(uint64_t now, std::string name);
// The same for a tab a key turned to: any heading said from now on names it.
void ExpectTab(uint64_t now, std::string name);
// Something else is to be said first: the wait begins again.
void Hold(uint64_t now);
// Nothing is waited for: it was named, or there is nothing there any more.
void Settled();
// A tab turned to is still waited for.
bool ExpectsTab();
// The place in the cursor's own words, less what a reader has said of it. `heading`: said ahead of them, in one breath.
// `interrupt`: false when no key asked for it.
void Say(const PlaceSpeech::Place& place, const std::string& words, const std::string& heading = {}, bool interrupt = true);
// The cursor's own words for where it is, for the key that asks again; empty while a reader named it.
const std::string& Said();
void SetSaid(std::string words);
void Forget(); // Settled, and nothing said
// Every update, with the place the cursor is on.
void Tick(const D2RL::PluginContext* context, uint64_t now, const PlaceSpeech::Place& place);
}
