#pragma once

#include <D2RLPlugin/api.h>

#include <string_view>

// "Hired", the name and the price, once the game shows it (hire_news.h). UI thread.
namespace D2RAccess::HireNews {
// The game's message that a row of the hire list was chosen, with the list still open.
void Chosen(const D2RL::PluginContext* context);
// The list was opened: whatever was chosen in it before came to nothing.
void Listed();
// Every update, before what is in focus is read.
void Tick(const D2RL::PluginContext* context);
// The answer is still to come.
bool Holds();
// A line of the townsperson's, which comes after it: true when it was kept, to be said then.
bool Keep(std::string_view line, bool interrupt);
void Reset();
}
