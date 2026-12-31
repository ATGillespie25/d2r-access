#pragma once

#include <cstddef>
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
	// The game takes a key within the update it comes in or the next: a wait for that, counted in updates.
	static constexpr int Updates = 2;
	// Each update. `pressed`: what went to the box. `changed`: the text did, which is said by itself. The key to answer now.
	CaretKey Next(CaretKey pressed, bool changed);
	void Reset() { left_ = 0; }
private:
	int left_ = 0;
	CaretKey key_ = CaretKey::None;
};

// "5 characters": all that is ever said of a password.
std::string CountWords(int characters);

}
