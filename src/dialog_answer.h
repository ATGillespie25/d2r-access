#pragma once

#include <cstdint>
#include <string_view>
#include <utility>

// Enter in a menu does what was just said. Over a dialog the game gives it to the dialog's own "yes" whatever the
// cursor is on, and Enter on NO left the game (2026-12-27); on the main menu it begins the game or, the pointer having been on a link, does nothing
// (2026-12-29). So when it is the cursor's, the whole press is kept from the game, and answers with the thing the cursor was on when it came, or
// with nothing. Pure. docs/keyboard-play.md#enter-answers-with-the-button-the-cursor-is-on
namespace D2RAccess::DialogAnswer {
inline constexpr std::string_view ModalSuffix = "Modal"; // the game's name for a dialog's panel, CharacterDifficultyModal
// D2RLoader's first-start tutorial: until Got It, clicks on the main menu under it do nothing (issue #9), and it
// never answers Enter itself.
inline constexpr std::string_view LoaderTutorial = "D2RLoaderTutorialPanel";
// Townsfolk's choices, and with them the questions of a shop, of hiring and of trading: a list, not a dialog of its own.
inline constexpr std::string_view Choices = "NpcDialogPanel";

constexpr bool Is(std::string_view panel) { return panel.ends_with(ModalSuffix) || panel == LoaderTutorial; }

// Policy: from a dialog's opening to the cursor's landing on it, so that its title and its texts are said first, and
// what is drawn stands where it stays.
inline constexpr uint64_t LandMs = 150;
// Policy: a question no reader has said by then is not waited for any longer.
inline constexpr uint64_t LandAnywayMs = 1500;
// `question`: the dialog opens with a question, and `said` whether that was said.
constexpr bool Lands(uint64_t openMs, bool question, bool said) { return openMs >= LandMs && (!question || said || openMs >= LandAnywayMs); }

// Where the cursor stands, to tell whose Enter is.
struct Standing {
	bool list = false;   // the mod's settings list is open over the menu: it is what was said last, a box under it or not
	bool dialog = false; // a dialog has the menu
	bool choice = false; // on a townsperson's choice, which can be the "yes" of a purchase
	bool box = false;    // a text is being typed in
	bool onBox = false;  // on a box of text no one types in yet, which Enter begins
	bool sealed = false; // in a window over a menu that must hear nothing of it
	bool moved = false;  // a key of the player's brought it there, or turned the tab; not left where the menu was entered
	bool thing = false;  // on anything at all, a text too
	bool button = false; // on something a click answers with, and not on a text
	bool frontEnd = false; // no game is under way: no chat for Enter to open, and no point it could spend
	bool items = false;  // in a panel with places for items, where a click picks things up; another panel beside it is none
	bool game = false;   // a game is under way and no text is being typed: left to it, Enter opens its chat
	bool asked = false;  // a townsperson's box stands beside a shop (covered_message.h): the game's Enter answers it
};
// On a text the player went to, Enter is the cursor's too and answers with nothing: left to the game it opened the chat
// from a resistance of the character sheet. So over the bag, the stash and a trade, whatever the cursor is on, and on a
// text a menu was entered on (the owner, 2026-12-31): with a window open the game gets Enter only on a button nothing
// has been moved to, and with the cursor nowhere.
constexpr bool Ours(const Standing& at) {
	if (at.list) return true;
	if (at.box) return false;
	// The cursor stays on the goods under the question before buying, so this is how it is answered.
	if (at.asked && !at.dialog && !at.choice) return false;
	return at.dialog || at.choice || at.onBox || at.sealed || (at.moved && at.thing) || (at.frontEnd && at.button)
		|| (at.game && (at.items || (at.thing && !at.button)));
}

// Whether a button the cursor is on is one Enter may press. In a panel with places for items only once a key has brought
// the cursor or turned something there, as nothing else says that the player means it.
constexpr bool Presses(bool button, bool items, bool moved) { return button && (moved || !items); }

// `left`: a new press that is the game's.
struct Verdict { bool keep = false, pressed = false, left = false; };

// The key's messages, one at a time, on the thread that reads them.
class Keeper {
public:
	// `ours`: the cursor answers for the key now; `repeat`: it was down already.
	constexpr Verdict Feed(bool ours, bool down, bool repeat) {
		if (!down) return {std::exchange(kept_, false), false};
		// A key held since before the dialog opened must not answer it, nor one still held as it shuts what is under it.
		if (repeat) return {kept_ || ours, false};
		kept_ = ours;
		return {ours, ours, !ours};
	}
private:
	bool kept_ = false; // the press under way was kept from the game
};

// What is known of the cursor as the press is carried out.
struct Cursor {
	bool stayed = false;  // it was on this very thing of this very menu before the menu was looked at again
	bool button = false;  // and that is something a click answers with
	bool box = false;     // or a box of text
	bool enabled = true;  // which the game has not switched off
	bool busy = false;    // a click is under way: the answer is being given
};
enum class Answer : uint8_t { Press, Wait, NoButton, Unavailable, Type };
constexpr Answer Decide(const Cursor& cursor) {
	if (cursor.busy) return Answer::Wait;
	if (cursor.stayed && cursor.box) return cursor.enabled ? Answer::Type : Answer::Unavailable;
	if (!cursor.stayed || !cursor.button) return Answer::NoButton;
	return cursor.enabled ? Answer::Press : Answer::Unavailable;
}
}
