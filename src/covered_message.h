#pragma once

#include "patience.h"
#include "ui_text.h"

#include <cstdint>
#include <string>
#include <string_view>

// A townsperson's words in a box beside the shop, "You do not have enough gold for that": the cursor stays on the
// item, so the reader that follows the focus never comes to them. Pure. docs/native-ui.md
namespace D2RAccess::CoveredMessage {
// The panel that has the cursor while the box says something. Elsewhere the cursor goes to the box by itself.
inline constexpr std::string_view Shop = "VendorPanelLayout";
inline constexpr uint64_t SettleMs = 80;   // the box is drawn before it is filled
inline constexpr uint64_t AnswerMs = 400;  // policy: the game answered a click in the shop within 260 ms (MEASURED 2026-12-27)
// A click takes the game two updates, its server a turn, and the box an update to close and one to come back.
inline constexpr int AnswerUpdates = 5;

// What the box says; empty while it offers nothing to answer with, which is how it stands behind an open shop.
std::string Words(const UiText::Snapshot& box);

class Watch {
public:
	enum class News { None, Said, Closed };
	// `covered`: the focus is in the shop and not in the box. `words`: Words of the box, empty while it is not drawn.
	// `clicked`: when the cursor last clicked; a click that leaves the box standing was refused with the same words.
	News Update(bool covered, std::string_view words, uint64_t clicked, uint64_t now);
	// A click since the words were said may yet be answered with them again.
	bool Waits(uint64_t clicked) const { return told_ && covered_ && clicked > saidAt_; }
	// The words said last, while the box stands.
	const std::string& Shown() const { return shown_; }
	void Reset() { *this = {}; }
private:
	std::string shown_, pending_;
	uint64_t since_ = 0, saidAt_ = 0;
	uint64_t clicked_ = 0; // the click `answer_` is of
	Patience answer_{AnswerUpdates, AnswerMs};
	bool told_ = false, covered_ = false;
};
}
