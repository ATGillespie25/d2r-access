#include "item_words.h"

#include "auto_detail.h"
#include "click_words.h"
#include "generated/item_sizes.h"
#include "ground_item_text.h"
#include "localization.h"
#include "native_ground_items.h"
#include "native_ui.h"
#include "phrase.h"
#include "speech_strings.h"
#include "ui_text.h"

#include <cstdio>
#include <optional>

namespace D2RAccess::ItemWords {
namespace {
using Phrase::Append;

struct ItemCellsKey { uintptr_t widget = 0, item = 0; NativeUi::Cell at; bool detail = false; };
ItemCellsKey g_itemCellsKey;
std::string g_itemCellsSaid;
}

TooltipText::Body ItemBody(std::string_view raw) {
	static std::optional<Strings::Language> language;
	static std::string format;
	if (language != Strings::Selected() || format.empty()) {
		language = Strings::Selected();
		format = Localization::Text(GroundItemText::SuffixOnlyFormatKey);
	}
	auto body = TooltipText::Read(raw);
	// A line that names a click names the keyboard's key for it (click_words.h).
	for (auto& line : body.lines) line = ClickWords::Spoken(GroundItemText::RepairSuffixOnlyName(line, format));
	return body;
}

std::vector<std::string> FooterLines(std::string_view raw) {
	auto lines = TooltipText::Footer(raw);
	for (auto& line : lines) line = ClickWords::Spoken(line);
	return lines;
}

std::string Departed(const std::string& name) {
	return TooltipText::WithoutStatus(name, UiText::Clean(Localization::Text(TooltipText::UnidentifiedKey)));
}

std::string Sold(const std::string& name, int gold) {
	const auto& strings = Strings::Current();
	if (gold <= 0) return Phrase::Formatted(strings.itemSold, name);
	char text[300]{};
	std::snprintf(text, sizeof(text), strings.itemSoldFor, name.c_str(), std::to_string(gold).c_str());
	return text;
}

std::string Refusal(const std::string& reasons) {
	if (reasons.empty()) return Strings::Current().equipRefused;
	char phrase[300]{};
	std::snprintf(phrase, sizeof(phrase), Strings::Current().equipRefusedBecause, reasons.c_str());
	return phrase;
}

std::string CompareText(std::span<const std::string> records) {
	std::string result;
	for (const auto& record : records)
		for (const auto& line : ItemBody(record).lines) {
			if (line.empty()) continue;
			if (!result.empty()) result += result.ends_with('.') ? " " : ". ";
			result += line;
		}
	return result;
}

std::vector<std::string> CompareLines(std::span<const std::string> records) {
	std::vector<std::string> lines;
	for (const auto& record : records)
		for (auto& line : ItemBody(record).lines)
			if (!line.empty()) lines.push_back(std::move(line));
	return lines;
}

std::string SizePhrase(uintptr_t item) {
	if (!item) return {};
	const auto size = Generated::ItemSizeFor(NativeGroundItems::ItemTableCode(item));
	if (!size.width || !size.height) return {};
	const char* format = Strings::Current().itemSize[(size.width > 1 ? 2 : 0) + (size.height > 1 ? 1 : 0)];
	char phrase[100]{};
	std::snprintf(phrase, sizeof(phrase), format, size.width, size.height);
	return phrase;
}

std::string ItemCellsPhrase(uintptr_t widget, uintptr_t item) {
	const auto at = NativeUi::GridCell(widget);
	if (!item || at.x < 0) return {};
	const bool detail = AutoDetail::Enabled();
	if (g_itemCellsKey.widget == widget && g_itemCellsKey.item == item && g_itemCellsKey.at.x == at.x && g_itemCellsKey.at.y == at.y
		&& g_itemCellsKey.detail == detail)
		return g_itemCellsSaid;
	g_itemCellsKey = {widget, item, at, detail};
	g_itemCellsSaid.clear();
	const auto size = NativeUi::GridSize(widget);
	const auto same = [&](int x, int y) {
		const auto slot = NativeUi::GridItemAt(widget, {x, y});
		return slot.known && slot.item == item;
	};
	if (size.x < 1 || !same(at.x, at.y)) return {};
	NativeUi::Cell first = at;
	while (first.x > 0 && same(first.x - 1, first.y)) --first.x;
	while (first.y > 0 && same(first.x, first.y - 1)) --first.y;
	int width = 1, height = 1;
	while (first.x + width < size.x && same(first.x + width, first.y)) ++width;
	while (first.y + height < size.y && same(first.x, first.y + height)) ++height;
	char phrase[160]{};
	std::snprintf(phrase, sizeof(phrase), Strings::Current().gridCell, first.y + 1, first.x + 1);
	g_itemCellsSaid = phrase;
	// With autodetail the size is said with the name already.
	if ((width > 1 || height > 1) && !detail) {
		std::snprintf(phrase, sizeof(phrase), Strings::Current().itemSize[(width > 1 ? 2 : 0) + (height > 1 ? 1 : 0)], width, height);
		Append(g_itemCellsSaid, phrase);
	}
	return g_itemCellsSaid;
}
}
