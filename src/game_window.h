#pragma once

struct HWND__;
struct tagINPUT;
struct tagPOINT;

// What the mod asks Windows about the player, and what it sends in the player's name: is the game in front, which keys
// are down, where the pointer is, a click or a key of ours. Nothing else in src/ may call Windows for these; a test
// searches the sources for it (tests/input_seam_tests.cpp).
//
// Normally each answer is exactly what Windows says. In test mode (test_mode.h) the player is somewhere else: the game
// counts as in front, the keys are those a test holds down, and nothing real is ever sent. Any thread unless said.
namespace D2RAccess::GameWindow {
// Whether the player is at the game. In test mode: whether the game has its window.
bool InFront();
// Normally whatever window is in front, to be asked together with InFront. In test mode the game's own, behind or not.
HWND__* Window();
// The thread of the game's window, for a hook on its messages; 0 while the game is not in front.
unsigned long Thread();

bool KeyDown(int key);
// The same as of the message being handled, for a hook on the window's messages.
bool KeyDownInMessage(int key);
// `tapped`: it is down, or it went down since this was last asked of it.
struct KeyLook { bool down = false, tapped = false; };
KeyLook LookAtKey(int key);
// Whether Windows saw any input within this long.
bool InputWithin(unsigned long ms);
// Whether a connected pad is the player's.
bool PadListens();

// Where the real pointer is. In test mode it is somebody else's: false.
bool Pointer(tagPOINT& at);
// Whether the mod may move the real pointer: not in test mode, and never while the player is in another window.
bool MayMovePointer();
// Real input: how many events went out. In test mode none ever does, and it counts as refused; `what` is a literal for
// the log.
unsigned Send(unsigned count, tagINPUT* inputs, int size, const char* what);

// ---- test mode only ----

// A key of the test goes down or comes up.
void Feed(int key, bool down);
void LetGoOfKeys();
// Something that could only have been done with real input was left out.
void Refuse(const char* what);
unsigned Refusals();
const char* LastRefused(); // "" for none
// What Windows says, test mode or not: the player has come to the game's window.
bool ReallyInFront();
// The same, told apart: no window at all is in front for a moment whenever the front changes hands, and always on a
// desktop that is not the one the player is at.
enum class Front { Ours, Another, Nobody };
Front WhoIsInFront();
}
