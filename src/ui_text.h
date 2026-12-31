#pragma once

#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace D2RAccess::UiText {

enum class Kind { Other, Text, LinkedText, NotificationList, Button, Toggle, ListItem, List, Focusable, ScrollingText,
	InventoryGrid, InventorySlot, InventoryItem, Tabs, StatButton, TabButton, ValueControl, Legend, QuestButton, TextInput };
enum class Surface { Other, Menu, Narrative, Tip, Area, Notice, NotificationFeed, Target };

// A value-only snapshot. Native pointers are identities, never dereferenced here.
struct Node {
	uintptr_t id = 0;
	int parent = -1;
	Kind kind = Kind::Other;
	std::string name, type, text;
	bool enabled = true;
	uintptr_t contentId = 0; // optional native notification delivery, not a widget address
	std::optional<bool> toggled;
	std::string hint; // optional native tooltip, separate from a value control's caption
	std::string state; // what the native layer knows of the control beyond the tree: a waypoint row's "undiscovered"
};
struct Snapshot {
	uintptr_t panel = 0, focus = 0;
	std::string name;
	Surface surface = Surface::Other;
	std::vector<Node> nodes; // visible nodes, in tree order; hidden subtrees omitted
};
struct Readout {
	std::string context, body, option, focusKey;
	// Grid position (row/column, branch position). Spoken after everything
	// else: it is the least relevant part of a cell's announcement.
	std::string coordinates;
	Surface surface = Surface::Other;
	bool pane = false; // read off a pane beside the focus, which the game fills by itself: whoever reads it says how soon
	std::string heading; // what the page is under, such as the quest log's act: said once ahead of the rest, by whoever keeps headings
	std::string help; // the game's action footer: a control hint, never part of the spoken phrase
	bool operator==(const Readout&) const = default;
	bool Empty() const { return body.empty() && option.empty() && coordinates.empty(); }
};
struct Announcement {
	std::string text;
	bool interrupt = true;
	bool sameFocus = false; // only the content under an unchanged focus changed
	std::string focus; // the end of `text` that is not the body: the option in focus and its place
};

// U+E07E opens the game's inline font command; one index character, '0'..'V', follows it.
inline constexpr unsigned FontCommand = 0xE07E;
constexpr bool FontIndex(char c) { return static_cast<unsigned>(static_cast<unsigned char>(c) - '0') < 0x27u; }
std::string Clean(std::string_view text);
Readout Describe(const Snapshot& snapshot);

// Wait for a coherent snapshot after repopulation, then announce actual changes.
// New text is said once a second look finds it the same: nothing tells when the game has written all of a window, and in
// 68 of 68 it was whole at the first look (2026-12-31). The time beside it is for screens with so many updates a second
// that two looks are almost one; it is no longer than an update at 60. Existing menu-row navigation and descriptions
// already captured while rendering can be delivered immediately.
class Reader {
public:
	static constexpr uint64_t SettleMs = 15;
	Announcement Update(const Readout& readout, uint64_t now, uint64_t settleMs = SettleMs);
	void Reset();
	// Another line has told what is in focus: what comes under it now is a change of content, not a new focus.
	void Told(const Readout& readout);
	std::string Repeat() const;
	// Whether that is what Repeat says.
	bool Said(const Readout& readout) const { return !readout.Empty() && readout == spoken_; }
	// The focus is said again, without the panel around it, the next time it is read.
	void ForgetFocus();
	// Something else than what was said last has been read, and has not stood long enough to be said.
	bool Settling() const { return pending_ && candidate_ != spoken_; }
private:
	Readout candidate_, spoken_;
	uint64_t candidateSince_ = 0;
	bool pending_ = false;
};
}
