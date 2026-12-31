#pragma once

#include "news_board.h"

#include <D2RLPlugin/api.h>

#include <cstdint>
#include <optional>
#include <string>
#include <utility>

// The one way to tell the player something they did not ask for. A caller notes the fact and how to word it; whenever
// the screen reader has nothing to say, the most urgent one is worded from what is true then, and said (news_board.h).
// What answers a key goes to ScreenReader::Speak at once instead. UI thread only, as the words read the game.
namespace D2RAccess::News {
void Note(Fact fact);
// For words that stay true: other people's, or a sum already counted.
inline void Note(Kind kind, std::string text, uint32_t about = 0) {
	Note({.kind = kind, .words = [text = std::move(text)] { return text; }, .about = about});
}
// The answer to a key has said it. Without `about`, all of the kind. Whether any waited.
bool Told(Kind kind, std::optional<uint32_t> about = {});
bool Waits(Kind kind);
// No living enemy on screen, none dead whose death is still to be noted, and no window open. A world that can't be read shows no enemy: what is new is not kept
// back for good by a check of the game's code that failed.
bool Calm();
// The player fights: struck, cast, or has the key of an attack down. When that last was, for the tutorial alone.
void Fought();
uint64_t LastFought();

// The settings' switches, one for each topic. Any thread.
bool On(Topic topic);
void SetOn(Topic topic, bool on);

bool Register(const D2RL::PluginContext* context);
void Unregister();
// Last in an update, so that whatever happened in it is known.
void Tick();
// Something is to be said at the next silence, calm or not.
bool WaitsForGap();
}
