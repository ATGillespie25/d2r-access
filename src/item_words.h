#pragma once

#include "tooltip_text.h"

#include <cstdint>
#include <span>
#include <string>
#include <string_view>
#include <vector>

// The words for an item apart from any one readout: its tooltip's lines as they are spoken,
// why it is refused, how many cells it takes and which. UI thread.
namespace D2RAccess::ItemWords {
// A tooltip body with any magic name the game composed with a broken grammar
// header rebuilt, the format resolved again when the text language changes.
TooltipText::Body ItemBody(std::string_view raw);
// The lines under a tooltip, a click named by the keyboard's key for it: "Ctrl + A to Drop".
std::vector<std::string> FooterLines(std::string_view raw);
// The name of an item that was dropped or sold, without "Unidentified".
std::string Departed(const std::string& name);
// "Sold, Buckler, 12 gold"; without the sum when that is not above 0.
std::string Sold(const std::string& name, int gold);
// Why the game would not equip an item, from the requirements it lacks; the bare refusal without any.
std::string Refusal(const std::string& reasons);
// Tooltip records' lines joined as TooltipText::Comparison joins them, with a
// suffix-only magic name repaired the way the item readout repairs it.
std::string CompareText(std::span<const std::string> records);
// The same records' lines, one entry each, for the line keys.
std::vector<std::string> CompareLines(std::span<const std::string> records);
// The cells an item takes up -- "1 column by 3 rows" -- which decide where it
// can go: the game will not take an item no free block of its shape can hold,
// however many single cells are free (the user, 2026-09-21, on hearing a short
// sword named on three cells: "that is important information to have").
// Empty for an item the tables do not know.
std::string SizePhrase(uintptr_t item);
// Where an item in a grid begins and the cells it covers, as the grid holds it: from the cell the
// focus is on, left and then up while the same item is there (items are rectangles), then right
// and down for its size. An item said by name alone told a keyboard player nowhere where it was,
// and a step off a tall one landed on a row they could not place (bfbeast, 2026-11-17). Kept for
// the cell the focus is on, so the getter is asked only when it moves.
std::string ItemCellsPhrase(uintptr_t widget, uintptr_t item);
}
