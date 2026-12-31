#pragma once

#include "place_speech.h"

#include <D2RLPlugin/api.h>

#include <functional>
#include <string>

// What the keyboard's cursor says of where it is when no reader does, so that no move passes in silence. What decides
// is what the readers found, and not how long it took them: they report when they looked and whether the game still owes
// them something, and the cursor names the place once they have looked and have nothing to say. UI thread.
// docs/menus.md#title-and-first-place
namespace D2RAccess::CursorVoice {
// The cursor is on a place its readers have yet to name.
void Expect();
bool Expects();
// The place is yet to be named and the readers are still looking, so the cursor will say it.
bool Owes();
// The same for a tab a key turned to, which is called `name`: any heading said from now on names it.
void ExpectTab(std::string name);
// Something else is to be said first: the readers' looks are counted anew.
void Hold();
// Nothing is waited for: it was named, or there is nothing there any more.
void Settled();
// A tab turned to is still waited for.
bool ExpectsTab();

// By the readers, in the update it happens in. They looked at what is in focus:
void Looked();
// and the game has yet to give them its words, such as an item's tooltip: they will say more.
void Waits();

// The place in the cursor's own words, less what a reader has said of it. `interrupt`: false when no key asked for it.
void Say(const PlaceSpeech::Place& place, const std::string& words, bool interrupt = true);
// The cursor's own words for where it is, for the key that asks again; empty while a reader named it.
const std::string& Said();
void SetSaid(std::string words);
void Forget(); // Settled, and nothing said
// Every update after the readers, at `now` in ms, with the place the cursor is on. `name`: what it is called, asked only when it is to
// be said, for it can be words the game had not written as the cursor came.
void Tick(const D2RL::PluginContext* context, uint64_t now, const PlaceSpeech::Place& place, const std::function<std::string()>& name);
}
