#pragma once

#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

// Which of the game's panels are open, in opening order. The game's messages are the events: a panel opens or closes
// here as its message comes, which is before the game has done it. The list of panels the game shows is the state: a
// menu it has said otherwise of for SettleMs is as the game has it, message or not. Without the game's list (native
// access off) the messages are all there is. Pure; UI thread, but for MoviePlaying. docs/native-ui.md
namespace D2RAccess::PanelState {

// A message opened the panel: open from now on, on top of the others.
void Opened(std::string_view panel);

// A message closed the panel. Returns true when it was the last one opened: the game opens the next panel before it
// closes the one before, so the close of a panel under another is no news.
bool Closed(std::string_view panel);

// Guess, with room: in the log this was built from the lists never disagreed for more than one update about a panel
// that was really there (2026-12-29). Long, because a menu dropped and taken back is read out twice.
inline constexpr uint64_t SettleMs = 500;
// The menus the game's list has just overruled the messages about.
struct Overruled { std::vector<std::string> closed, opened; };
// Once per update, the names of the panels the game shows, and the time in ms. A closing told by a message is believed
// until the game has hidden the panel once. While a cinematic or the load screen is up, which hide the rest without
// closing it, and of panels that are no menu (NotMenu), only the messages count.
Overruled Sync(const std::vector<std::string>& shown, uint64_t now);

// Name of the active panel, or "" when none is open.
std::string_view Active();

// Every open panel, oldest first (the active one is last).
const std::vector<std::string>& OpenPanels();

// The panels open by the messages alone, oldest first. Some never get a closing message: the main menu's stay here
// for the whole game. For the play gate, which holds them against the game's panels itself, and for PanelAudit.
const std::vector<std::string>& Told();

// A panel of the in-game HUD, open all game and never a menu, by its layout name. The game
// gives the paladin's aura panel focus while loading into a game (a tester, 2026-10-22).
bool Hud(std::string_view panel);

// A panel open without being a menu: the HUD, the message log, and the overlays the game keeps
// open or opens beside a menu (MiniMenuPanel and HelpPanelBackground come up over the help screen).
bool NotMenu(std::string_view panel);

// The title the game gave an open panel as it opened, when it is not the layout's: the
// Imbue panel is also the Orifice and Larzuk's sockets. "" once the panel closes.
void Titled(std::string_view panel, std::string_view title);
std::string TitleOf(std::string_view panel);

// An act cinematic covers the game without any panel the record would show.
// Started by "MoviePlayerMessage:Play", ended by "Cinematics:MovieComplete" (or 8 minutes on, should
// that message never come). While one plays the cues pause and the mod's keys are the game's.
void MovieStarted();
void MovieEnded();
bool MoviePlaying();

// Rises whenever a panel opens or shuts, by a message or in the game's list. Parts of the HUD count by messages alone.
unsigned Changes();

void Reset();

// The messages and the game's list disagree about a panel, and the game's word is yet to win.
bool Unsettled(uint64_t now);
}
