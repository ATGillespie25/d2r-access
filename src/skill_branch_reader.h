#pragma once

#include "native_progression.h"
#include "native_ui.h"
#include "tab_title.h"

#include <D2RLPlugin/api.h>

#include <cstdint>
#include <string>

// Which branch the skill tree shows, and when it is named: as the tree opens, as it changes
// and on its own tab, each once. A branch named is `title`'s, for what is read after it. UI thread.
namespace D2RAccess::SkillBranchReader {
// The branch the skill tree shows, read from the tree itself: the tab whose skill
// container is visible. A change with the cursor on no node (the left stick moved
// it off; a tester, 2026-10-14) was read only once a node had focus again. The
// first branch seen is left to the focus reader, which says it with the window.
void Tick(const D2RL::PluginContext* context, uint64_t now, TabTitle::Tracker& title);
// The focus is on this panel now: a branch read on another is read again.
void Follow(NativeUi::Focus focus);
// `text` is about to be said of the focus. A branch's tab says whether it is the one shown.
void NoteTab(NativeUi::Focus focus, const NativeProgression::Details& progression, std::string& text);
// `text` is about to be said of a skill: its branch is said before it when that is news.
void Lead(const D2RL::PluginContext* context, uint64_t now, NativeUi::Focus focus, const NativeProgression::Details& progression,
	const std::string& branch, std::string& text, TabTitle::Tracker& title);
// The tab or the skill the tree opened on has been said, or nothing said it for a while: what is left to spend may follow.
bool OpeningSaid(uint64_t now);
void Reset();
}
