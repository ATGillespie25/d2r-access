#include "panel_text.h"

#include "async_log.h"
#include "controller_text.h"

#include <cstdint>

namespace D2RAccess::PanelText {
namespace {
bool Speakable(const UiText::Node& node) {
	if (node.text.empty() || !node.enabled) return false;
	switch (node.kind) {
	case UiText::Kind::Text:
	case UiText::Kind::LinkedText:
	case UiText::Kind::ScrollingText:
	case UiText::Kind::Legend:
	case UiText::Kind::Button:
	case UiText::Kind::Focusable:
		return true;
	default:
		return false;
	}
}

// A tab bar's captions belong to the tab reader, which names the selected one
// as the player moves along the bar. Read here they are every caption at once
// with no selection -- the quest log's act tabs came out as "I, II, III, IV,
// V". They are the bar's own Text<N> children, the same boxes
// NativeUi::SelectedTabText reads.
bool UnderTabBar(const UiText::Snapshot& snapshot, int parent) {
	for (int at = parent; at >= 0 && static_cast<size_t>(at) < snapshot.nodes.size();
	     at = snapshot.nodes[static_cast<size_t>(at)].parent) {
		if (snapshot.nodes[static_cast<size_t>(at)].kind == UiText::Kind::Tabs) return true;
	}
	return false;
}

// A confirmation modal's legends draw only the button bound to their action, select on
// Confirm and back on Dismiss (Controller/ConfirmationModalHD.json), and hold no text:
// deleting a character said "press and hold" and never which button (the user,
// 2026-10-21). The pad's buttons for those actions, A and B (docs/controller-glyphs.md).
constexpr uint32_t SelectGlyph = 0xE00F, BackGlyph = 0xE010;
uint32_t LegendGlyph(const UiText::Snapshot& snapshot, size_t button) {
	for (size_t at = button + 1; at < snapshot.nodes.size(); ++at) {
		const auto& node = snapshot.nodes[at];
		if (node.parent != static_cast<int>(button) || node.kind != UiText::Kind::Legend || !node.text.empty()) continue;
		if (node.name == "ConfirmLegend") return SelectGlyph;
		if (node.name == "DismissLegend") return BackGlyph;
	}
	return 0;
}

// Two equal numbers beside each other are two values.
bool IsNumber(const std::string& text) { return text.find_first_not_of("0123456789 +-/%.,") == std::string::npos; }
}

void Append(std::string& phrase, const std::string& part) {
	if (part.empty()) return;
	if (!phrase.empty()) phrase += ", ";
	phrase += part;
}

std::string Words(std::string_view panel) {
	constexpr std::string_view Suffix = "Panel";
	if (panel.size() > Suffix.size() && panel.ends_with(Suffix)) panel.remove_suffix(Suffix.size());
	std::string words;
	for (size_t i = 0; i < panel.size(); ++i) {
		const bool upper = panel[i] >= 'A' && panel[i] <= 'Z';
		if (i && upper && panel[i - 1] >= 'a' && panel[i - 1] <= 'z') words += ' ';
		words += panel[i];
	}
	return words;
}

Read Whole(const D2RL::PluginContext* context, std::string_view panel, const UiText::Snapshot& snapshot, bool buttons) {
	Read read;
	std::string before;
	for (size_t index = 0; index < snapshot.nodes.size(); ++index) {
		const UiText::Node& node = snapshot.nodes[index];
		if (!Speakable(node) || UnderTabBar(snapshot, node.parent)) continue;
		// Control help names its button by a controller symbol, which Clean alone drops: the help
		// screen's "Hold [<button>] to run". A legend's symbol is its button, said apart.
		auto text = node.kind == UiText::Kind::Text ? ControllerText::Read(node.text) : UiText::Clean(node.text);
		if (text.empty()) continue;
		if (node.kind == UiText::Kind::Button)
			if (const auto glyph = LegendGlyph(snapshot, index)) text = std::string(ControllerText::Button(glyph)) + ": " + text;
		AsyncLog::InfoF(context, "[modal] %.*s/%s (%s) -> \"%s\"", static_cast<int>(panel.size()), panel.data(), node.name.c_str(), node.type.c_str(), text.c_str());
		if (node.kind == UiText::Kind::Button && !buttons) continue;
		// A window's title and the button it is about can be the same words ("D2RLoader, D2RLoader", 2026-12-27).
		if (text == before && !IsNumber(text)) continue;
		before = text;
		read.text = read.text || node.kind == UiText::Kind::Text || node.kind == UiText::Kind::LinkedText || node.kind == UiText::Kind::ScrollingText;
		// A button legend is a control hint: held for right stick down, and
		// spoken unasked only last, with autodetail and control tooltips on.
		Append(node.kind == UiText::Kind::Legend ? read.legends : read.phrase, text);
	}
	return read;
}
}
