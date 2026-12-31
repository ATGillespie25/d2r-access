#pragma once

#include <cstdint>
#include <string>
#include <string_view>
#include <utility>

// What has been said of where the player is: the heading over it (a window's title, a tab, a branch of skills) and the
// place itself, with its name and value. Readers find things out at different times and in no fixed order, so each
// hands what it found to the one Book and says what comes back. A place is told by what it is, never by how long ago
// it was said, and an address is not enough: a recycled row is the same widget with other words, which is a new name.
// The Book does not speak; what it answers goes to ScreenReader. Pure state, UI thread.
namespace D2RAccess::PlaceSpeech {
struct Place {
	uintptr_t panel = 0, widget = 0;
	uint64_t cell = 0; // which place of a control that has several: a grid's cell, a belt's slot, a bar's tab
	explicit operator bool() const { return widget != 0; }
	// The cursor and the game's focus can name different panels around one widget, so the panel does not count.
	friend bool operator==(const Place& a, const Place& b) { return a.widget == b.widget && a.cell == b.cell; }
};
// Who said it.
enum class By : uint8_t { Nobody, Cursor, Focus, Readout, Text, Message };
struct Line { std::string text; bool interrupt = true; }; // no text: it was said already

class Book {
public:
	// A window's title, or a tab named as a key turned to it, is being said.
	void Window(std::string title);
	void Tab(std::string title);
	// The game reports the same as a change of tab a moment later. What is still to say of it: nothing for those very
	// words, once, and only the rest when another bar changed with it ("Shared", then "Shared. Page 1").
	Line TabNews(std::string_view tab);
	// A tab changed, whoever says so. What is first read under it follows it instead of cutting it off, and does not
	// begin by saying it again; so does the rest of that same place, a skill's description after its name. Another
	// place cuts in, and the wait is over. Once the reader has fallen silent there is nothing left to wait behind.
	void Under(std::string title);
	bool Follows(std::string& text, const Place& place);
	void HeadingHeard() { waits_ = under_ = false; }
	// The heading over the place the player came to: it is said with that place, "Belt. Key 1, Empty", in one line and
	// by whoever names it. Said on their own, one cut the other off.
	void Owe(std::string heading);
	// A heading that is still to say though its place has been named; empty when there is none.
	std::string TakeOwed();
	// The screen reader is silent, asked before anything is said of an update.
	void Silent() { waits_ = false; }
	// Whether that is the heading over the player now, and how many there have been.
	bool HeadingIs(std::string_view title) const;
	uint32_t Headings() const { return headings_; }

	// The cursor came to a place. `named`: a reader was there first and has named it, which stands. Otherwise it is to
	// be named, said before or not, for a key brought the player here.
	void Landed(const Place& place, bool named);
	// No key brought it there: the thing it was on is gone, or a question has just been read. What names the place cuts
	// nothing off, until a key brings the cursor somewhere, or is pressed once the place has its name.
	void ByItself() { byItself_ = true; }
	void Pressed() { if (by_ != By::Nobody) byItself_ = false; }
	// What to say of a place in focus. With the cursor on it, words another reader has said are left out, and of
	// longer ones only the rest is said, queued. A reader's own words are its own to repeat. `name` is the part that
	// names the place, where `text` says more.
	Line Name(By by, const Place& place, std::string text, bool interrupt, std::string_view name = {});
	// The cursor has said the place in words of its own, which are all there is to say of it until it lands again.
	void Own(const Place& place) { if (place == place_) own_ = true; }
	// The player asked for the place again: whatever is said now answers.
	void Again(const Place& place) { Landed(place, false); }
	bool Named(const Place& place) const { return place && place == place_ && by_ != By::Nobody; }
	// The words that named the place, empty when nothing has.
	std::string_view Words(const Place& place) const { return Named(place) ? std::string_view(name_) : std::string_view{}; }
	// The same, and what was said holds this name: the place may have another item in it by now.
	bool Named(const Place& place, std::string_view name) const;

	// Something that was done to the place has been said in full: what its reader finds changed there repeats that.
	void SpokenFor(const Place& place);
	bool IsSpokenFor(const Place& place) const { return spokenFor_ && place == place_; }
	// What stands there has these words now, which were left out: Words has them. Empty while they are not known.
	void NowHolds(const Place& place, std::string words) { if (place == place_) name_ = std::move(words); }

	// A key steps the value of the control. Owed until somebody says what came of it, the same value too.
	void Step(const Place& place);
	bool Owed(const Place& place) const { return stepped_ && place == stepPlace_; }
	// Whether to say a value: not one that another reader has just said for the place.
	bool Value(By by, const Place& place, std::string_view value);

	// Nothing is known to have been said of any place: the menu closed, or something covers it.
	void Forget();
	void Reset() { *this = {}; } // nor of a heading: another game

private:
	Line Rest(By by, const Place& place, std::string text, bool interrupt, std::string_view name);
	std::string window_;            // said, and its tab not yet reported
	std::string heading_;           // the last said, whichever kind it was
	uint32_t headings_ = 0;
	bool under_ = false;            // no place but the first has been read under the heading
	bool waits_ = false;            // and it may still be being said
	std::string title_;             // the heading's own words
	std::string led_;               // the last heading a place was to be named with
	bool owed_ = false;             // and it is still to be said
	Place underPlace_;
	Place place_;
	By by_ = By::Nobody;
	bool cursor_ = false, spokenFor_ = false, own_ = false, byItself_ = false;
	std::string name_;
	Place stepPlace_;
	bool stepped_ = false;
	std::string value_;
	By valueBy_ = By::Nobody;
};

// The one there is.
Book& Shared();

// Whether `words` hold `name` as a part of their own: "YES, button" and "Akara. talk" hold "YES" and "talk", and
// "Fire Bolts" does not hold "Fire Bolt". Readers join the lines of a row each in their own way, which is no difference.
bool Holds(std::string_view words, std::string_view name);
}
