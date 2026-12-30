#include "menu_part.h"

#include <algorithm>
#include <map>

namespace D2RAccess::MenuPart {
// FNV-1a.
Id IdOf(std::string_view words) {
	Id hash = 14695981039346656037ull;
	for (const char c : words) hash = (hash ^ static_cast<unsigned char>(c)) * 1099511628211ull;
	return hash ? hash : 1;
}

std::vector<Id> Ids(Controls controls) {
	std::vector<Id> ids;
	std::map<std::string, int> seen;
	for (const auto& control : controls) {
		const std::string name = control.panel + '/' + control.name;
		ids.push_back(IdOf(name + '#' + std::to_string(seen[name]++)));
	}
	return ids;
}

// A row is what overlaps the middle of its first in height.
std::vector<size_t> Reading(Controls controls, std::vector<size_t> which) {
	const auto middle = [&](size_t i) { return controls[i].rect.y + controls[i].rect.height / 2; };
	std::ranges::stable_sort(which, {}, middle);
	for (size_t first = 0; first < which.size();) {
		const auto& top = controls[which[first]].rect;
		size_t end = first + 1;
		while (end < which.size() && middle(which[end]) < top.y + top.height) ++end;
		std::ranges::stable_sort(which.begin() + first, which.begin() + end, {}, [&](size_t i) { return controls[i].rect.x; });
		first = end;
	}
	return which;
}

std::vector<size_t> Ordered(Controls controls, std::span<const size_t> which, std::span<const std::string_view> table, std::string_view last) {
	std::vector<size_t> named, rest;
	for (const std::string_view name : table)
		for (const size_t i : which)
			if (controls[i].name == name) named.push_back(i);
	for (const size_t i : which)
		if (std::ranges::find(table, controls[i].name) == table.end()) rest.push_back(i);
	rest = Reading(controls, std::move(rest));
	const auto at = std::ranges::find_if(named, [&](size_t i) { return controls[i].name == last; });
	named.insert(at, rest.begin(), rest.end());
	return named;
}

bool HasGrid(Controls controls) {
	return std::ranges::any_of(controls, [](const MenuView::Control& control) { return control.grid.width > 0; });
}
}
