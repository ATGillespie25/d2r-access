#include "panel_audit.h"

#include <algorithm>
#include <iterator>
#include <utility>

namespace D2RAccess::PanelAudit {
namespace {
std::vector<std::string> Sorted(std::vector<std::string> names) {
	std::ranges::sort(names);
	const auto repeated = std::ranges::unique(names);
	names.erase(repeated.begin(), repeated.end());
	return names;
}

std::vector<std::string> Without(const std::vector<std::string>& names, const std::vector<std::string>& others) {
	std::vector<std::string> result;
	std::ranges::set_difference(names, others, std::back_inserter(result));
	return result;
}

bool Same(const Report& a, const Report& b) { return a.onlyMessages == b.onlyMessages && a.onlyGame == b.onlyGame; }
}

std::optional<Report> Watch::Note(const std::vector<std::string>& messages, const std::vector<std::string>& game) {
	const auto ours = Sorted(messages), theirs = Sorted(game);
	Report now{Without(ours, theirs), Without(theirs, ours)};
	if (pending_ && Same(*pending_, now)) {
		pending_.reset();
		reported_ = now;
		return now;
	}
	if (pending_) ++settled_;
	pending_.reset();
	if (!Same(now, reported_)) pending_ = std::move(now);
	return std::nullopt;
}
}
