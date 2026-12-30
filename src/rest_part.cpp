#include "rest_part.h"

#include "dialog_answer.h"

#include <algorithm>

namespace D2RAccess::RestPart {
namespace {
constexpr std::string_view Gold = "DropGoldModal"; // the stash's, with a number to type
}

bool Owns(std::string_view panel) { return panel.ends_with(DialogAnswer::ModalSuffix) && panel != Gold; }

MenuPart::Layout Read(MenuPart::Controls controls, const MenuPart::Hand&) {
	if (MenuPart::HasGrid(controls)) return {};
	const auto ids = MenuPart::Ids(controls);
	MenuPart::Layout layout;
	std::vector<std::string_view> panels; // a list for each, as they were opened
	for (const auto& control : controls)
		if (std::ranges::find(panels, control.panel) == panels.end()) panels.push_back(control.panel);
	for (const std::string_view panel : panels) {
		std::vector<size_t> own;
		for (size_t i = 0; i < controls.size(); ++i)
			if (controls[i].panel == panel) own.push_back(i);
		MenuPart::List list{.id = MenuPart::IdOf(panel), .gamesFocus = true};
		for (const size_t i : MenuPart::Reading(controls, std::move(own))) list.stops.push_back({.id = ids[i], .control = static_cast<int>(i)});
		layout.lists.push_back(std::move(list));
	}
	layout.enter = layout.lists.empty() ? 0 : layout.lists.size() - 1;
	return layout;
}
}
