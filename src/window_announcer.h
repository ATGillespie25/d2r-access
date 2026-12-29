#pragma once

#include <string_view>

namespace D2RL {
struct PluginContext;
}

// What the game's messages say of windows: their titles as they open and close, and the class the creation screen is
// on. The messages arrive outside the update, so they are only recorded, with the open panels brought up to date at
// once; Tick says them, before any reader names what stands in the window. UI thread.
namespace D2RAccess::WindowAnnouncer {
void Opened(const D2RL::PluginContext* context, std::string_view panel, bool exclusive);
void Closed(const D2RL::PluginContext* context, std::string_view panel);
void Toggled(std::string_view panel);
// CharacterCreate:Hover and the like, whose text is a key of the game's strings.
void Selected(std::string_view key);
// What closes the window behind it, and is the news in place of the closing.
void CharacterDeleted();
void GoldMoved();
void Binding(); // a control waits for its new key

// Said at once, and nothing recorded survives it: the updates stop for 0.7 to 1.5 s while the game loads (MEASURED
// 2026-12-29), and a word left for Tick would come as late.
void Loading(const D2RL::PluginContext* context);

void Tick(const D2RL::PluginContext* context);
void Reset();
}
