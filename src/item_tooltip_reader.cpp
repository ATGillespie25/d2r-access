#include "item_tooltip_reader.h"

#include "async_log.h"
#include "auto_detail.h"
#include "ground_item_text.h"
#include "input_direction.h"
#include "item_hand_reader.h"
#include "item_words.h"
#include "localization.h"
#include "native_ui.h"
#include "on_demand_reader.h"
#include "phrase.h"
#include "speech_strings.h"
#include "stash_count.h"
#include "tooltip_text.h"
#include "ui_text.h"

#include <D2RLPlugin/item.h>
#include <atomic>
#include <optional>
#include <span>
#include <utility>
#include <vector>

namespace D2RAccess::ItemTooltipReader {
namespace {
using ItemWords::CompareText;
using ItemWords::ItemBody;
using ItemWords::Refusal;
using OnDemandReader::OfferDetail;
using OnDemandReader::OfferLines;
using Phrase::Append;

// Item tooltips in the log: off unless asked for, and each only once.
std::atomic<bool> g_logItems{false};
std::string g_itemLogged;
std::atomic<bool> g_compareAloud{false}; // see CompareAloud
std::atomic<bool> g_compareHint{true};   // see CompareHint

// The equipped-item records last logged, so [compare] is written once per
// change. Diagnosis only: what the game draws beside a held compare is not
// yet measured.
std::string g_compareLogged;

// The game's own labels for a set of string keys, as the part of each printf
// format before its first placeholder -- the only part that can begin a
// rendered line. Resolved again whenever the text language changes: the main
// menu switches it without restarting the game.
class Labels {
public:
	template <typename Keys> const std::vector<std::string>& For(const Keys& keys) {
		if (language_ != Strings::Selected()) {
			language_ = Strings::Selected();
			prefixes_.clear();
			for (const char* key : keys)
				if (auto text = TooltipText::LabelPrefix(Localization::Text(key)); !text.empty()) prefixes_.push_back(std::move(text));
		}
		return prefixes_;
	}

private:
	std::optional<Strings::Language> language_;
	std::vector<std::string> prefixes_;
};

// A weapon's damage and an armour's defense, so the split can tell them from the name.
const std::vector<std::string>& StatLabels() {
	static Labels cache;
	return cache.For(TooltipText::BaseStatKeys);
}

// Requirement labels, whose red lines say what the character cannot meet.
const std::vector<std::string>& RequirementLabels() {
	static Labels cache;
	return cache.For(TooltipText::RequirementKeys);
}

// Quantity labels, so a stack or tome says how many it holds with its name.
const std::vector<std::string>& QuantityLabels() {
	static Labels cache;
	return cache.For(TooltipText::QuantityKeys);
}

// What a vendor charges, and what it would pay for the player's own item: in a
// shop the name and this are the headline.
const std::vector<std::string>& PriceLabels() {
	static constexpr const char* Keys[] = {TooltipText::PriceKey, TooltipText::SellKey};
	static Labels cache;
	return cache.For(Keys);
}

// What compare draws beside the highlighted item, headed by the game's
// "Currently Equipped" (ui.json currentEquip).
std::string Equipped(std::span<const std::string> extras) {
	const auto text = CompareText(extras);
	const auto label = UiText::Clean(Localization::Text("currentEquip"));
	if (text.empty() || label.empty() || text.starts_with(label)) return text;
	return label + ". " + text;
}
}

Described Describe(const D2RL::PluginContext* context, const NativeTooltips::Snapshot& tooltip, uintptr_t widget,
	const NativeGroundItems::UnitLabel& itemLabel, const std::string& size, const std::string& linesOwner, const std::string& focusKey) {
	Described said;
	const auto body = ItemBody(tooltip.body);
	const auto footer = ItemWords::FooterLines(tooltip.footer);
	{
		std::vector<std::string> lines;
		for (const auto& line : body.lines) if (!line.empty()) lines.push_back(line);
		lines.insert(lines.end(), footer.begin(), footer.end());
		if (!size.empty()) lines.push_back(size);
		OfferLines(linesOwner, std::move(lines));
	}
	const auto unidentified = UiText::Clean(Localization::Text(TooltipText::UnidentifiedKey));
	const bool setItem = itemLabel.quality == static_cast<uint32_t>(D2RL::Items::Quality::Set);
	auto       split = TooltipText::Split(body, StatLabels(), PriceLabels(), unidentified, RequirementLabels(), QuantityLabels(), setItem);
	// Magic and better, the quality the screen shows only by colour
	// ("magic, Crimson Spear"); an unidentified item says so instead
	// (Split). A lesser item's own name already says it ("Superior Short
	// Sword"), and a runeword's name is its own, so the name is kept.
	if (!split.unidentified && !split.name.empty()) {
		const uint32_t quality = itemLabel.quality;
		if (quality >= static_cast<uint32_t>(D2RL::Items::Quality::Magic))
			split.name = GroundItemText::WithQuality(split.name, quality, Strings::Current());
		// A white name the game draws gray: which of the two it is.
		if (const auto grey = GroundItemText::GreyWords(quality, itemLabel.flags, false, Strings::Current()); !grey.empty())
			Append(split.name, grey);
	}
	// A tooltip left over from the item before is no name for this one (Shift+A said a displaced item by it).
	if (UiText::Clean(tooltip.body).find(itemLabel.baseName) != std::string::npos) ItemHandReader::RememberName(itemLabel, split.name);
	// Gem, rune and material tabs draw a stack's count on its slot, not in the tooltip.
	if (const auto stack = NativeUi::StashSlotStackCount(widget); stack.slot && !split.name.empty()) {
		split.name = StashCount::WithCount(split.name, stack.text, stack.shown, Strings::Current().listSeparator);
		static std::string logged;
		if (const auto line = split.name + "|" + stack.text + (stack.shown ? "|shown" : "|hidden"); line != logged) {
			logged = line;
			D2RAccess::AsyncLog::InfoF(context, "[stash] slot -> \"%s\" count text=\"%s\" %s", split.name.c_str(), stack.text.c_str(),
				stack.shown ? "shown" : "hidden");
		}
	}
	// What a sighted player sees in red, said right after that.
	ItemHandReader::NoteUnmet(itemLabel.id, split.unmet);
	if (!split.unmet.empty()) Append(split.name, Refusal(split.unmet));
	split.headline = TooltipText::Headline(split);
	Append(split.detail, TooltipText::Joined(footer));
	// The engine stores a body bottom-up, so Read gives the lines back
	// in screen order and the name leads. The log still names the line
	// the headline came from, and whether the renderer styled it.
	if (g_logItems.load(std::memory_order_relaxed)) {
		const std::string line = std::to_string(body.lines.size()) + " lines, title line "
			+ (body.Marked() ? std::to_string(body.heading) : std::string("unstyled"))
			+ " -> \"" + split.headline + "\" | " + split.detail;
		if (line != g_itemLogged) {
			g_itemLogged = line;
			D2RAccess::AsyncLog::InfoF(context, "[item] %s", line.c_str());
			// How the game styled each line (colour of unmet requirements): docs/native-tooltips.md.
			if (const auto markup = TooltipText::Markup(tooltip.body); !markup.empty())
				D2RAccess::AsyncLog::InfoF(context, "[item-markup] %s", markup.c_str());
		}
	}
	if (const auto comparison = TooltipText::Comparison(tooltip.extras); comparison != g_compareLogged) {
		const bool appeared = g_compareLogged.empty();
		g_compareLogged = comparison;
		if (!comparison.empty()) D2RAccess::AsyncLog::InfoF(context, "[compare] drawn -> \"%s\"", comparison.c_str());
		if (!comparison.empty() && g_compareAloud.load(std::memory_order_relaxed)) said.comparisonNow = Equipped(tooltip.extras);
		// Only a pad's Y: the keyboard compares with its own keys, not the left stick.
		else if (!comparison.empty() && appeared && g_compareHint.load(std::memory_order_relaxed)
			&& InputDirection::FaceButtonHeld(InputDirection::FaceButton::Y)) said.compareHint = Strings::Current().compareHint;
	}
	// With autodetail the cells the item takes up follow the name and a
	// stack's or tome's count, ahead of any price; otherwise they wait for
	// right stick right.
	if (AutoDetail::Enabled()) {
		said.description = std::move(split.name);
		Append(said.description, split.stack);
		Append(said.description, size);
		Append(said.description, split.price);
		Append(said.description, split.detail);
	} else said.description = std::move(split.headline);
	OfferDetail(focusKey, std::move(split.detail));
	return said;
}

bool CompareAloud() { return g_compareAloud; }
void SetCompareAloud(bool enabled) { g_compareAloud = enabled; }
bool CompareHint() { return g_compareHint; }
void SetCompareHint(bool enabled) { g_compareHint = enabled; }
void SetItemLogging(bool enabled) { g_logItems.store(enabled, std::memory_order_relaxed); }
bool ItemLogging() { return g_logItems.load(std::memory_order_relaxed); }

void Reset() {
	g_itemLogged.clear();
	g_compareLogged.clear();
}
}
