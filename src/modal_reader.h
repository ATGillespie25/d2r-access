#pragma once

#include <string>
#include <string_view>

namespace D2RL {
struct PluginContext;
}

// Some panels are action prompts rather than things you navigate. The
// delete-character modal is the clearest case: in controller mode its two
// buttons carry ButtonLegendWidget children whose presets are the global
// "select" and "back" actions (game-data Controller/ConfirmationModalHD.json),
// so the game never gives anything focus and the player is meant to press a
// button, not move to one.
//
// Both readers in this mod are focus-driven, so such a panel is silent: there
// is no focus to report and nothing to match. The answer is NOT to put focus
// there -- moving the game's own cursor is what broke the controller focus
// handling before. It is to read the panel when it opens, from what it
// actually shows: its prompt and its legends.
namespace D2RAccess::ModalReader {

// Reads a panel that has just become active while nothing holds focus. Cheap:
// it does nothing at all unless the active panel changed.
void Tick(const D2RL::PluginContext* context);

void Reset();

// The keyboard's menu says when its cursor has the menu: a panel of rows is then read a row at a time.
void SetKeyMenu(bool engaged);

bool KeyMenu();
// Whether a message of the game's is who killed the player, which the death screen, just opened, says first. Else it is news.
bool TakesNotice(std::string_view text);
// What the death screen has said while the line that asks for a key waits for the character to lie dead, for the key that says
// it again. Empty before and after: then the question has it (QuestionReader::Text).
const std::string& Told();

// The main menu's link bar ("Reign of the Warlock available now!") read as it opens, off by default.
bool MenuNews();
void SetMenuNews(bool on);

// A death screen waits for the killer, or the game's wait box for having stayed.
bool Owes();
// The death screen is up and the character still falls: the game takes no key there yet.
bool OwesFall();
}
