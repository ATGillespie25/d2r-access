#pragma once

#include "game_window.h"

namespace D2RL {
struct PluginContext;
}

// Test mode's promise that the game doesn't take the front window from whoever works at the computer, whatever the
// game itself asks for. Three things, none of them without test mode, and none of them a change to the game's code:
// - Windows asks a hook (WH_CBT) before a window of the thread is activated, and one that a program of the player's has
//   to make way for is refused. It stands between the game and every call that activates: showing, raising, focusing.
// - The game's own calls of SetForegroundWindow do nothing while it isn't in front. Windows may change the front there
//   before it asks the hook.
// - The window gets WS_EX_NOACTIVATE, so that Windows doesn't choose it when another program's window closes, and
//   WS_EX_APPWINDOW, which keeps it on the taskbar and so with Alt+Tab.
// Alt+Tab is left alone: Windows then has changed the front before it asks. docs/engine-facts.md, "Who may take the front".
namespace D2RAccess::StayBehind {
// Pure. `known`: the game has made an update with this window. Before that, a moment in which nobody is in front is the
// game's to use, and the window hardly one the player could have chosen: in that time, a few seconds, Alt+Tab may need a
// second try.
constexpr bool Refuses(GameWindow::Front front, bool known) {
	return front == GameWindow::Front::Another || (front == GameWindow::Front::Nobody && !known);
}

// On the thread that makes the game's window, before it does. Does nothing without test mode, or when started already.
// `who`: a test's stand-in for what Windows says.
void Start(const D2RL::PluginContext* context, GameWindow::Front (*who)() = &GameWindow::WhoIsInFront);
// On the UI thread: marks a window that was never activated, and logs what was refused and what was not.
void Tick(const D2RL::PluginContext* context);
void Stop();
}
