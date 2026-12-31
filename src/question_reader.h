#pragma once

#include <cstdint>
#include <string>
#include <string_view>

namespace D2RL {
struct PluginContext;
}

// The one reader of a dialog that opens with its question (PanelReaders::Body::Question): the game fills the text in
// after the panel opens, so it is looked for every update until it is there. UI thread.
namespace D2RAccess::QuestionReader {
// Guess: past this a dialog without words is named by its layout, so that no window opens in silence.
inline constexpr uint64_t LimitMs = 1000;

void Opened(std::string_view panel);
// Another reader said the words of `panel` (PanelReaders::Body::Death), for the cursor and the key that asks again.
void Told(std::string_view panel, std::string text);
// `keyMenu`: the keyboard's cursor has the menu and names the answers itself.
void Tick(const D2RL::PluginContext* context, bool keyMenu);
// Whether what `panel` asks was said since it opened: the cursor lands on its first answer then.
bool Said(std::string_view panel);
// The words it asked, for the key that asks again; empty before they were said or for another panel.
std::string Text(std::string_view panel);
void Reset();
// A dialog is open and its question not said.
bool Owes();
}
