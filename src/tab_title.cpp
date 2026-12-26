#include "tab_title.h"

#include <utility>

namespace D2RAccess::TabTitle {
namespace {
constexpr uint64_t TabTitleMs = 1500;
}

void Tracker::Said(std::string title, uint64_t now) {
	title_ = std::move(title);
	changedAt_ = now;
	focus_.clear();
}

bool Tracker::Behind(std::string& text, const std::string& focusKey, uint64_t now) {
	const bool behindTitle = changedAt_ && now - changedAt_ < TabTitleMs
		&& (focus_.empty() || focus_ == focusKey);
	if (behindTitle && text.starts_with(title_ + ". "))
		text.erase(0, title_.size() + 2);
	if (behindTitle) focus_ = focusKey;
	else changedAt_ = 0;
	return behindTitle;
}

void Tracker::Reset() {
	changedAt_ = 0;
	title_.clear();
	focus_.clear();
}
}
