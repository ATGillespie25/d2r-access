#pragma once

#include "menu_cursor.h"

#include <D2RLPlugin/api.h>

#include <cstdint>

// The arrows of a menu that no part has yet (menu_parts.h): to the nearest thing drawn that way (menu_cursor.h). It
// says where a step goes, and menu_cursor_service.cpp lands there. It goes when every panel has a part. UI thread
// unless said. docs/keyboard-play.md#the-nearest-thing-that-way
namespace D2RAccess::MenuNearest {
using MenuCursor::Place;

// Where the menu is entered: the game's own focus, or else the first thing of the panel opened last that has one; its
// way out and the loader's buttons only if nothing else is there.
Place Entrance();
// Where the cursor is after the menu was read again; widget 0 to enter it. `changed`: other panels are open.
Place Settle(const Place& back, const Place& now, bool holding, bool changed);
// The belt counts from the bottom row. When rows come or go above it a cursor on it stays on its slot.
struct Belt { bool changed = false, moved = false; }; // the rows changed; and `at` with them
Belt FollowBelt(Place& at);
void Landed(const Place& at);

enum class Outcome { Moves, Stays, Scrolls }; // Scrolls: the wheel turned first, and Edged says what came of it
struct Step { Outcome outcome = Outcome::Stays; Place to; };
Step Arrow(const D2RL::PluginContext* context, uint64_t now, const Place& at, MenuCursor::Direction direction, bool holding);
// The cursor landed where Arrow sent it.
void Stepped();
// Tab, and the step before.
Step List(const D2RL::PluginContext* context, const Place& at, int delta);

// The wheel is turning at the edge of a list that keeps only the rows in view.
bool AtEdge();
// Once in each update after the wheel, with the menu just read again: whether its rows are others, or it has ended.
bool Turned(uint64_t now);
// Turned was true, and the menu was read again. `renamed`: the rows stood still and their words moved.
struct Edge { Step step; bool renamed = false; };
Edge Edged(const D2RL::PluginContext* context, const Place& at);

void ForgetPath();
void Forget();
void Reset();
// Ctrl+S `menu-arrow-return`, off: the opposite arrow undoes the step just made (a tester, 2026-12-08). Any thread.
bool ArrowReturn();
void SetArrowReturn(bool on);
}
