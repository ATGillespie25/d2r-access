#include "menu_links.h"

#include "native_class_choice.h"
#include "native_skill_icons.h"
#include "native_widgets.h"

#include <algorithm>
#include <cstdint>
#include <string_view>

namespace D2RAccess::MenuLinks {
namespace {
using Entries = std::vector<MenuModel::Entry>;
using Links = std::vector<MenuCursor::Link>;
using MenuCursor::Direction;

// Character creation: the controls under the classes make two rows, the name and the version, and under
// them Hardcore between the way out and Create. The nearest thing to the side of each was a class, drawn
// above them (2026-12-27). A step kept later comes first, so the lower row has the way out.
void Creation(const Entries& entries, Links& links) {
	const auto of = [&entries](std::string_view name) -> uintptr_t {
		for (const auto& entry : entries)
			if (entry.name == name && NativeWidgets::ReadName(entry.panel) == "CharacterCreatePanel") return entry.widget;
		return 0;
	};
	const uintptr_t out = of("ToMainMenu");
	const uintptr_t rows[][3] = {{out, of("InputText"), of("GameVersionDropdown")}, {out, of("HardcoreCheckbox"), of("ToGame")}};
	for (const auto& row : rows) {
		const auto steps = MenuCursor::Row(row);
		links.insert(links.end(), steps.begin(), steps.end());
	}
}

// Character creation: down from every class is the name box, drawn under all
// of them, or the hardcore box while there is no name box. Added to the
// nearest-thing rule, which sent four of the eight classes elsewhere (MEASURED
// 2026-09-27: the name box and the hardcore box were never landed on).
void Classes(const Entries& entries, Links& links) {
	const MenuModel::Entry* below = nullptr;
	for (const std::string_view name : {"InputText", "HardcoreCheckbox"}) {
		for (const auto& entry : entries)
			if (entry.name == name && NativeWidgets::ReadName(entry.panel) == "CharacterCreatePanel") { below = &entry; break; }
		if (below) break;
	}
	if (!below) return;
	for (const auto& entry : entries)
		if (NativeClassChoice::IsFigure(entry.widget)) links.push_back({{entry.widget, {}, {}}, {below->widget, {}, {}}, Direction::Down});
}

// The skill tree: down from a tab is the first row of skills. The skill nearest to a tab can be in the second.
void Tabs(const Entries& entries, std::span<const MenuCursor::Target> targets, Links& links) {
	const auto skill = std::ranges::find_if(entries, [](const auto& entry) { return NativeSkillIcons::InTree(entry.widget); });
	if (skill == entries.end()) return;
	const uintptr_t group = targets[static_cast<size_t>(skill - entries.begin())].group;
	for (const auto& entry : entries)
		if (entry.kind == UiText::Kind::TabButton && entry.panel == skill->panel)
			if (const auto step = MenuCursor::Under(targets, entry.widget, group)) links.push_back(*step);
}
}

void Add(const std::vector<MenuModel::Entry>& entries, std::span<const MenuCursor::Target> targets, std::vector<MenuCursor::Link>& links) {
	Classes(entries, links);
	Creation(entries, links);
	Tabs(entries, targets, links);
}
}
