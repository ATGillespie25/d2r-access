#include "monster_names.h"

#include <algorithm>

namespace D2RAccess::MonsterNames {
namespace {
constexpr std::string_view Bullet = "\xE2\x80\xA2"; // U+2022
}

bool Gate::Admit(std::string_view label, std::optional<double> distance, bool important,
	std::optional<double> reach) {
	empty_ = false;
	if (!important && distance && reach && *distance > *reach) { current_.clear(); return false; }
	auto shown = std::find_if(shown_.begin(), shown_.end(), [&](const Shown& entry) { return entry.label == label; });
	if (shown == shown_.end()) {
		shown_.push_back({std::string(label)});
		current_ = label;
		return true;
	}
	if (current_ == label) return true; // still the display that was admitted
	current_.clear();
	return false;
}

void Gate::Look(const OnScreen& onScreen) {
	std::erase_if(shown_, [&](Shown& shown) {
		const auto there = onScreen(shown.label);
		if (there == true) shown.borne = true;
		return there == false && shown.borne ? true : there != true && empty_;
	});
}

std::string Speakable(std::string_view label) {
	std::string result;
	for (size_t at = 0; at < label.size();) {
		if (label.substr(at, Bullet.size()) != Bullet) { result += label[at++]; continue; }
		at += Bullet.size();
		while (!result.empty() && result.back() == ' ') result.pop_back();
		while (at < label.size() && label[at] == ' ') ++at;
		if (!result.empty() && at < label.size()) result += ", ";
	}
	return result;
}
}
