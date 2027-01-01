#include "covered_message.h"
#include "phrase.h"

#include <algorithm>
#include <utility>

namespace D2RAccess::CoveredMessage {
std::string Words(const UiText::Snapshot& box) {
	using UiText::Kind;
	if (std::ranges::none_of(box.nodes, [](const auto& node) { return node.kind == Kind::ListItem || node.kind == Kind::Button; })) return {};
	const auto answer = [&box](int at) {
		for (; at >= 0 && static_cast<size_t>(at) < box.nodes.size(); at = box.nodes[static_cast<size_t>(at)].parent)
			if (const auto kind = box.nodes[static_cast<size_t>(at)].kind; kind == Kind::ListItem || kind == Kind::Button) return true;
		return false;
	};
	std::string title, answers;
	for (const auto& node : box.nodes) {
		const auto text = node.kind == Kind::Text || node.kind == Kind::LinkedText ? UiText::Clean(node.text) : std::string{};
		if (text.empty()) continue;
		auto& words = answer(node.parent) ? answers : title;
		if (!words.empty()) words += Phrase::Gap(words);
		words += text;
	}
	// A box with no title says what it has to say on its rows.
	return title.empty() ? answers : title;
}

Watch::News Watch::Update(bool covered, std::string_view words, uint64_t clicked, uint64_t now) {
	covered_ = covered;
	if (std::exchange(clicked_, clicked) != clicked) answer_.Begin(clicked);
	if (words.empty()) {
		pending_.clear();
		shown_.clear();
		return std::exchange(told_, false) ? News::Closed : News::None;
	}
	if (!covered) { // the reader of the focus says it
		pending_.clear();
		if (words != shown_) { shown_ = words; told_ = false; }
		return News::None;
	}
	if (words == shown_) {
		pending_.clear();
		if (!told_ || clicked <= saidAt_ || !answer_.Over(now)) return News::None;
	} else {
		if (words != pending_) { pending_ = words; since_ = now; }
		if (now - since_ < SettleMs) return News::None;
	}
	shown_ = words;
	pending_.clear();
	told_ = true;
	saidAt_ = now;
	return News::Said;
}
}
