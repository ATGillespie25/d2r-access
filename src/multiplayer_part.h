#pragma once

#include "multiplayer_lists.h"

// What the stops of the multiplayer window say and do: every one is worded here, for the readers do not know the
// loader's window; hosting and joining say which character goes in; a small button says what came of it; and the wait
// for a game is not left in silence. UI thread. docs/multiplayer.md
namespace D2RAccess::MultiplayerPart {
std::string Line(const MenuPart::At& at);
std::string Where(const MenuPart::At& at);
bool Press(const MenuPart::At& at, const MenuPart::Press& press);
bool Step(const MenuPart::At& at, bool up, const MenuPart::Press& press);
// After the keys of each update: what became of the last of those.
void Tick(const D2RL::PluginContext* context);

inline constexpr MenuPart::Part Window{.name = "multiplayer", .owns = MultiplayerLists::OwnsWindow, .read = MultiplayerLists::ReadWindow,
	.line = Line, .where = Where, .press = Press, .step = Step};
inline constexpr MenuPart::Part Front{.name = "in front of multiplayer", .owns = MultiplayerLists::OwnsFront, .read = MultiplayerLists::ReadFront,
	.line = Line, .where = Where, .press = Press};
// A press, a page or a game asked for is still to be told.
bool Owes();
}
