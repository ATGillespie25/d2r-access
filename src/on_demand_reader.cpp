#include "on_demand_reader.h"

#include "async_log.h"
#include "control_hints.h"
#include "input_direction.h"
#include "interaction_reader.h"
#include "inventory_place.h"
#include "item_words.h"
#include "native_tooltips.h"
#include "pad_filter.h"
#include "phrase.h"
#include "play_screen.h"
#include "screen_reader.h"
#include "speech_strings.h"
#include "waypoint_reader.h"

#include <algorithm>
#include <span>
#include <utility>

namespace D2RAccess::OnDemandReader {
namespace {
using ItemWords::CompareLines;
using ItemWords::CompareText;
using Phrase::Append;

// The part of a description the player asked not to hear on every move: an
// item's requirements, properties, flavour text and price. Held for whatever
// the highlight is on now, and read on demand with a push up on the right
// stick while a panel is open.
std::string g_detail, g_detailFor;

// What a push right on the right stick reads for the highlighted thing, apart
// from its detail like the button hints: an item's size (the user, 2026-09-21:
// "put size to be read separately on right stick right. it should not read at
// all on right stick up") and a skill's choices left, the way the character
// panel gives its stat points there. Offered only while an item or a skill has
// focus; g_asideWidget is 0 otherwise, and right stick right is left alone.
std::string g_aside;
uintptr_t g_asideWidget = 0;

// Right stick left on a skill opens its description one line at a time (the
// user, 2026-09-21): up and down move through the lines, and right stick left
// again or B closes it, after which the skill is read again. B is kept from the
// game meanwhile (PadFilter::HoldB), so closing does not close the skill tree;
// moving the cursor to another skill closes it too. No line is given a number.
struct LineReader { uintptr_t widget = 0; std::vector<std::string> lines; size_t at = 0; };
LineReader g_lineReader;
// The focused skill's lines, offered as its tooltip renders.
std::vector<std::string> g_skillLines;
uintptr_t g_skillLinesWidget = 0;

// Ctrl with an arrow key on an item or a skill (the user, 2026-09-27): its
// description a line at a time, up and down a line, left and right to the
// first and the last. The lines are the tooltip's own, in the order the screen
// draws them, the name first; an item's size comes last. Held for whatever the
// cursor is on now, by its widget and its place in it. No line is given a number.
// Both keys read the tooltip as the game draws it at the moment of the key:
// with Ctrl held that is its ranges, "+(1-3) to Sacrifice" (MEASURED
// 2026-09-29), with Shift held the regular tooltip, "+2 to Sacrifice" (the
// user, 2026-09-29 and 2026-09-30: the game shows ranges only with Ctrl). A
// copy kept from earlier once read a jewel's ranges under Shift (2026-09-30),
// so none is kept. Shift's follow the compare readout: after the equipped item
// is read they are its lines (compare), after the highlighted one again they
// are the highlighted item's once more.
struct KeyLines { std::string owner; std::vector<std::string> lines; size_t at = 0; std::vector<std::string> compare; };
KeyLines g_keyLines;

// The compare record read last (0 the highlighted item, then each equipped
// record the game draws), and the item it belongs to.
std::string g_compareOwner;
size_t g_compareAt = 0;

const char* NoDetail() { return NativeTooltips::Available() ? Strings::Current().detailNone : Strings::Current().unavailable; }

// A push up on the right stick, claimed only while a panel is open so the
// level scanner keeps the stick during play.
bool ReadDetail(const D2RL::PluginContext* context, NativeUi::Focus focus) {
	if (!focus.panel || !InputDirection::TakeRightStickPushIf(InputDirection::StickPush::Up, "detail")) return false;
	SpeakDetail(context);
	return true;
}

// A push right on the right stick while an item or a skill has focus. Only
// then: in play the stick belongs to the scan, the pathfinder and the exit
// finder, and the character panel's own reader has claimed it before this.
bool ReadAside(const D2RL::PluginContext* context, NativeUi::Focus focus) {
	if (!focus.panel || !g_asideWidget || focus.widget != g_asideWidget
		|| !InputDirection::TakeRightStickPushIf(InputDirection::StickPush::Right, "aside")) return false;
	const std::string& text = g_aside.empty() ? NoDetail() : g_aside;
	D2RAccess::AsyncLog::InfoF(context, "[aside] -> \"%s\"", text.c_str());
	ScreenReader::Speak(text, true);
	return true;
}

bool ReadLines(const D2RL::PluginContext* context, NativeUi::Focus focus) {
	using InputDirection::StickPush;
	if (InputDirection::LineStepPending() && focus.panel && !NativeTooltips::Available() && InventoryPlace::IsInventory(NativeUi::Classify(focus.widget).kind)
		&& InputDirection::TakeRightStickPushIf(InputDirection::PeekRightStickPush(), "line")) {
		ScreenReader::Speak(NoDetail(), true);
		return true;
	}
	if (!InputDirection::LineStepPending() || !focus.panel || g_keyLines.lines.empty()
		|| g_keyLines.owner != LinesOwner(focus.widget, NativeUi::FocusSelection(focus.widget))) return false;
	const auto push = InputDirection::PeekRightStickPush();
	if (!InputDirection::TakeRightStickPushIf(push, "line")) return false;
	// Shift's lines: the equipped item's after the compare readout read it, else
	// the tooltip as drawn now, as Ctrl's are.
	const bool shift = InputDirection::LineStepPlain();
	const bool compare = shift && !g_keyLines.compare.empty();
	const auto& lines = compare ? g_keyLines.compare : g_keyLines.lines;
	const size_t last = lines.size() - 1;
	if (g_keyLines.at > last) g_keyLines.at = last;
	// At either end the step reads the same line again rather than nothing.
	if (push == StickPush::Up && g_keyLines.at > 0) --g_keyLines.at;
	else if (push == StickPush::Down && g_keyLines.at < last) ++g_keyLines.at;
	else if (push == StickPush::Left) g_keyLines.at = 0;
	else if (push == StickPush::Right) g_keyLines.at = last;
	const auto& line = lines[g_keyLines.at];
	AsyncLog::InfoF(context, "[lines] key %zu%s -> \"%s\"", g_keyLines.at,
		compare ? " equipped" : shift ? " shift" : "", line.c_str());
	ScreenReader::Speak(line, true);
	return true;
}

bool ReadSkillLines(const D2RL::PluginContext* context, NativeUi::Focus focus, uint64_t now) {
	using InputDirection::StickPush;
	if (g_lineReader.widget) {
		if (focus.widget != g_lineReader.widget) {
			g_lineReader = {};
			PadFilter::ReleaseB();
			AsyncLog::Info(context, "[lines] closed: the cursor moved");
			return false;
		}
		PadFilter::HoldB(now);
		if (InputDirection::TakeFacePress(InputDirection::FaceButton::B)
			|| InputDirection::TakeRightStickPushIf(StickPush::Left, "lines")) {
			g_lineReader = {};
			PadFilter::ReleaseB();
			AsyncLog::Info(context, "[lines] closed");
			if (const auto again = InteractionReader::Repeat(); !again.empty()) ScreenReader::Speak(again, true);
			return true;
		}
		const bool up = InputDirection::TakeRightStickPushIf(StickPush::Up, "lines");
		const bool down = !up && InputDirection::TakeRightStickPushIf(StickPush::Down, "lines");
		// Right has nothing to do here, and is not left pending for after.
		(void)InputDirection::TakeRightStickPushIf(StickPush::Right, "lines");
		// At either end the push reads the same line again rather than nothing.
		if (up && g_lineReader.at > 0) --g_lineReader.at;
		if (down && g_lineReader.at + 1 < g_lineReader.lines.size()) ++g_lineReader.at;
		if (up || down) {
			const auto& line = g_lineReader.lines[g_lineReader.at];
			AsyncLog::InfoF(context, "[lines] %zu -> \"%s\"", g_lineReader.at, line.c_str());
			ScreenReader::Speak(line, true);
		}
		return true;
	}
	if (!focus.panel || !g_skillLinesWidget || focus.widget != g_skillLinesWidget
		|| !InputDirection::TakeRightStickPushIf(StickPush::Left, "lines")) return false;
	if (g_skillLines.empty()) { ScreenReader::Speak(NoDetail(), true); return true; }
	g_lineReader = {focus.widget, g_skillLines, 0};
	(void)InputDirection::TakeFacePress(InputDirection::FaceButton::B); // an old press is not a new one
	PadFilter::HoldB(now);
	AsyncLog::InfoF(context, "[lines] open, %zu lines -> \"%s\"", g_skillLines.size(), g_skillLines.front().c_str());
	ScreenReader::Speak(g_skillLines.front(), true);
	return true;
}

// Compare mode, while Y is held on an inventory item (the user, 2026-09-22):
// the left stick reads, since Y and the right stick share the right thumb.
// Left reads the highlighted item's tooltip in full, right the equipped one the
// game draws beside it ("Currently Equipped"), up the detail and down the
// controls, as the right stick would. The left stick is kept from the game
// meanwhile (PadFilter::ArmLeftStickWithY) so it does not move the cursor off
// the item. Holding Y reads nothing by itself; the right stick is unchanged.
bool ReadCompare(const D2RL::PluginContext* context, NativeUi::Focus focus, uint64_t now) {
	using InputDirection::StickPush;
	if (!focus.panel || !InventoryPlace::IsInventory(NativeUi::Classify(focus.widget).kind)) return false;
	PadFilter::ArmLeftStickWithY(now);
	const auto push = InputDirection::PeekLeftStickPush();
	if (push == StickPush::None || !InputDirection::TakeLeftStickPushIf(push, "compare")) return false;
	const auto tooltip = NativeTooltips::Latest(now);
	const bool current = tooltip.panel == focus.panel && tooltip.widget == focus.widget
		&& tooltip.selection == NativeUi::FocusSelection(focus.widget);
	std::string text;
	const char* what = "detail";
	if (push == StickPush::Up) text = g_detail;
	else if (push == StickPush::Down) { text = ControlHints::Current(); what = "controls"; }
	else if (current) {
		// Each record the game draws is read on its own, the highlighted item
		// first: right the next, left the previous, stopping at either end (the
		// user, 2026-09-29). Joined, a shield compared read the weapon first.
		std::vector<const std::string*> records{&tooltip.body};
		for (const auto& extra : tooltip.extras)
			if (!CompareText(std::span(&extra, 1)).empty()) records.push_back(&extra);
		const auto owner = LinesOwner(focus.widget, NativeUi::FocusSelection(focus.widget));
		if (g_compareOwner != owner) { g_compareOwner = owner; g_compareAt = 0; }
		g_compareAt = (std::min)(g_compareAt, records.size() - 1);
		if (push == StickPush::Right && g_compareAt + 1 < records.size()) ++g_compareAt;
		else if (push == StickPush::Left && g_compareAt > 0) --g_compareAt;
		D2RAccess::AsyncLog::InfoF(context, "[compare] record %zu of %zu", g_compareAt, records.size());
		if (push == StickPush::Right && records.size() == 1) what = "equipped"; // nothing to compare against
		else {
			text = CompareText(std::span(records[g_compareAt], 1));
			what = g_compareAt == 0 ? "highlighted" : "equipped";
		}
		// Shift's lines become the item just read (the user, 2026-09-29).
		if (g_keyLines.owner == owner && (push == StickPush::Left || records.size() > 1)) {
			g_keyLines.compare = g_compareAt == 0 ? std::vector<std::string>{} : CompareLines(std::span(records[g_compareAt], 1));
			g_keyLines.at = 0;
		}
	}
	if (text.empty()) text = NoDetail();
	D2RAccess::AsyncLog::InfoF(context, "[compare] %s -> \"%s\"", what, text.c_str());
	ScreenReader::Speak(text, true);
	return true;
}
}

void SpeakDetail(const D2RL::PluginContext* context) {
	const std::string& text = g_detail.empty() ? NoDetail() : g_detail;
	D2RAccess::AsyncLog::InfoF(context, "[detail] %s -> \"%s\"", g_detailFor.c_str(), text.c_str());
	ScreenReader::Speak(text, true);
}

bool ReadHints(const D2RL::PluginContext* context) {
	if (InputDirection::PeekRightStickPush() != InputDirection::StickPush::Down || PlayScreen::InPlay()) return false;
	(void)InputDirection::TakeRightStickPushIf(InputDirection::StickPush::Down, "hints");
	std::string text = WaypointReader::WaypointActsHint();
	if (!ControlHints::Current().empty()) Append(text, ControlHints::Current());
	if (text.empty()) text = Strings::Current().detailNone;
	D2RAccess::AsyncLog::InfoF(context, "[hints] asked -> \"%s\"", text.c_str());
	ScreenReader::Speak(text, true);
	return true;
}

void OfferAside(uintptr_t widget, std::string text) {
	g_asideWidget = widget;
	g_aside = std::move(text);
}

std::string LinesOwner(uintptr_t widget, uint64_t selection) {
	return std::to_string(widget) + ":" + std::to_string(selection);
}

void OfferLines(const std::string& owner, std::vector<std::string> lines) {
	if (owner != g_keyLines.owner) g_keyLines = {owner, {}, 0};
	if (lines.empty() || lines == g_keyLines.lines) return;
	g_keyLines.lines = std::move(lines);
	if (g_keyLines.at >= g_keyLines.lines.size()) g_keyLines.at = 0;
}

void OfferDetail(std::string_view owner, std::string detail) {
	if (owner != g_detailFor) {
		g_detailFor = owner;
		g_detail.clear();
	}
	if (!detail.empty()) g_detail = std::move(detail);
}

void OfferSkillLines(uintptr_t widget, std::vector<std::string> lines) {
	g_skillLinesWidget = widget;
	g_skillLines = std::move(lines);
}

bool Tick(const D2RL::PluginContext* context, NativeUi::Focus focus, uint64_t now) {
	if (ReadLines(context, focus)) return true;
	if (ReadSkillLines(context, focus, now)) return true;
	if (ReadDetail(context, focus)) return true;
	if (ReadHints(context)) return true;
	if (ReadCompare(context, focus, now)) return true;
	if (ReadAside(context, focus)) return true;
	return false;
}

void Reset() {
	if (g_lineReader.widget) PadFilter::ReleaseB();
	g_lineReader = {};
	g_keyLines = {};
	g_skillLines.clear();
	g_skillLinesWidget = 0;
	g_detail.clear();
	g_detailFor.clear();
	g_aside.clear();
	g_asideWidget = 0;
}
}
