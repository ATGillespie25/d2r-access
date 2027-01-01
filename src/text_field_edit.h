#pragma once

#include "patience.h"

#include <cstddef>
#include <optional>
#include <string>
#include <string_view>

namespace D2RAccess::TextField {

enum class EditKind { None, Removed, Added, Replaced };
struct Edit {
	EditKind    kind = EditKind::None;
	std::string text; // the characters removed or added, or the whole new contents
};

// Classifies the change from `before` to `after` in an edited box, wherever in the text it was made.
Edit Classify(std::string_view before, std::string_view after);

// How many characters a text has, however many bytes each takes.
int Characters(std::string_view utf8);
// The character the caret stands before, a space by its name; "Blank" behind the last.
std::string At(std::string_view utf8, size_t caret);

enum class CaretKey { None, Moves, Takes }; // Takes: Backspace and Delete
// When a key in a text is answered: one that moves with where it came to, one that takes only when nothing was taken.
class CaretKeys {
public:
	// A caret that moved and a letter that went show that the game has had the key. At an end of the text nothing does: the
	// game takes a key in the update it comes in or the next, and a slow one is as long as both of these at 60 a second.
	static constexpr int Updates = 2;
	static constexpr uint64_t Ms = 30;
	struct Look {
		CaretKey pressed = CaretKey::None; // what went to the box
		bool changed = false;              // the text did, which is said by itself
		std::optional<size_t> caret;       // nothing when it can't be read
	};
	// Each update. The key to answer now.
	CaretKey Next(const Look& look, uint64_t now);
	void Reset() { *this = {}; }
private:
	CaretKey key_ = CaretKey::None;
	std::optional<size_t> caret_;
	Patience patience_{Updates, Ms};
};

// "5 characters": all that is ever said of a password.
std::string CountWords(int characters);

}
