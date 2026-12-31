#pragma once

#include "menu_part.h"

#include <string>
#include <string_view>

// The dialog that drops, deposits, withdraws and offers gold: a box with the amount, then its two buttons. Left and Right
// change the amount as the game's own Up and Down in that box do; Enter types it. UI thread. docs/menus.md
namespace D2RAccess::GoldPart {
inline constexpr std::string_view Panel = "DropGoldModal"; // the game's one panel for all four
inline constexpr std::string_view Amount = "InputTextBox", Accept = "Confirm", Back = "Cancel"; // MEASURED 2026-12-30

constexpr bool Owns(std::string_view panel) { return panel == Panel; }
MenuPart::Layout Read(MenuPart::Controls controls, const MenuPart::Hand& hand);
// Empty for a box without a number: the game writes one in as the dialog opens, and has not yet.
std::string Line(const MenuPart::At& at);
bool Step(const MenuPart::At& at, bool up, const MenuPart::Press& press);
// The amount in the box, empty when there is no box.
std::string Typed();
// After the keys of each update: an amount that a key left as it was is said again.
void Tick(const D2RL::PluginContext* context);

inline constexpr MenuPart::Part Gold{.name = "gold", .owns = Owns, .read = Read, .line = Line, .step = Step};
// A step of the amount that changes nothing is still to be said.
bool Owes();
}
