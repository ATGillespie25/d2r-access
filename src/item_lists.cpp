#include "item_lists.h"

#include "speech_strings.h"

#include <algorithm>
#include <cstdio>

namespace D2RAccess::ItemLists {
namespace {
using MenuPart::Controls;
using MenuPart::Id;
using MenuPart::IdOf;
using MenuPart::Layout;
using MenuPart::List;
using MenuPart::Stop;
using MenuView::Control;
using UiText::Kind;

// The panels by their names in both graphics modes; the belt is the HUD's.
constexpr std::string_view StashPanels[] = {"BankExpansionLayout", "BankOriginalLayout"};
constexpr std::string_view BagPanels[] = {"PlayerInventoryExpansionLayout", "PlayerInventoryOriginalLayout"};
constexpr std::string_view Hud = "HUDPanel";
// PlayerInventoryExpansionLayoutHD.json. The order is the body's, from the head down, not the drawing's; the game's
// "hand" slots are the rings and its "arm" slots the weapons.
constexpr std::string_view Slots[] = {"slot_head", "slot_neck", "slot_torso", "slot_right_arm", "slot_left_arm", "slot_gloves",
	"slot_right_hand", "slot_left_hand", "slot_belt", "slot_feet"};
// Each has its key: Escape, Y, Alt+Page. The amount beside the gold button says what the button says.
constexpr std::string_view NoStops[] = {"close", "weaponswap_right_arm", "weaponswap_left_arm", "gold_amount_tooltip",
	"StashLeftArrow", "StashRightArrow"};
constexpr std::string_view BagGold = "gold_button", StashGold = "gold_withdraw", CubeGrid = "horadriccube_grid";

bool Among(std::string_view name, std::span<const std::string_view> names) { return std::ranges::find(names, name) != names.end(); }

std::string Format(const char* format, auto... values) {
	char text[200]{};
	std::snprintf(text, sizeof(text), format, values...);
	return text;
}
std::string Joined(std::string text, const std::string& more) {
	if (!text.empty() && !more.empty()) text += Strings::Current().listSeparator;
	return text + more;
}

const GridJump::Grid* GridOf(Controls controls, const List& list) {
	return list.grid < 0 ? nullptr : &controls[static_cast<size_t>(list.grid)].grid;
}

// A list's grid, an item a stop; with nothing in it one stop on its first cell, or Tab would pass it over.
void AddGrid(List& list, const Control& control, int index) {
	list.grid = index;
	for (size_t i = 0; i < control.grid.items.size(); ++i) {
		const auto& item = control.grid.items[i];
		const uint32_t unit = i < control.units.size() ? control.units[i] : 0;
		list.stops.push_back({unit ? IdOf("item " + std::to_string(unit))
			: IdOf(control.panel + " at " + std::to_string(item.x) + "," + std::to_string(item.y)), index, {item.x, item.y}});
	}
	if (control.grid.items.empty()) list.stops.push_back({IdOf(control.panel + '/' + control.name + " empty"), index, {}});
}

// "Inventory, items: 11", as it is opened on.
void Count(List& list, const Control& control) {
	if (const auto items = static_cast<int>(control.grid.items.size()))
		list.opening = Format(Strings::Current().itemsHeading, list.name.c_str(), items);
}
}

bool Owns(std::string_view panel) { return panel == Hud || Among(panel, StashPanels) || Among(panel, BagPanels); }

Layout Read(Controls controls, const MenuPart::Hand& hand, const Facts& facts) {
	const auto& strings = Strings::Current();
	Layout layout;
	List stash{.name = strings.stash, .section = IdOf("stash")}, cube{.id = IdOf("cube"), .name = facts.cube},
		bag{.id = IdOf("inventory"), .name = strings.inventory}, worn{.id = IdOf("equipment"), .name = strings.equipment},
		belt{.id = IdOf("belt"), .name = strings.belt};
	if (facts.secondWeaponSet) worn.name = Joined(worn.name, Format(strings.weaponSet, 2));
	std::string tab; // of the stash, with its page: each has its own memory
	std::vector<int> held, gold{-1, -1}, emptySlots; // held: the stash's slots by kind that are stops
	for (int i = 0; i < static_cast<int>(controls.size()); ++i) {
		const auto& control = controls[static_cast<size_t>(i)];
		const bool ofStash = Among(control.panel, StashPanels);
		if (control.belt) {
			const int columns = control.grid.width, rows = control.grid.height;
			// Keys 1 to 4 first, which are drawn at the bottom.
			for (int slot = 0; slot < columns * rows; ++slot)
				belt.stops.push_back({IdOf("belt " + std::to_string(slot)), i, {slot % columns, rows - 1 - slot / columns}});
		} else if (control.kind == Kind::InventoryGrid) {
			if (control.name == CubeGrid) AddGrid(cube, control, i);
			else if (ofStash) AddGrid(stash, control, i);
			else { AddGrid(bag, control, i); Count(bag, control); }
		} else if (control.kind == Kind::Tabs) {
			tab = control.text;
			layout.leftOut.push_back(i);
		} else if (control.stock >= 0) {
			// The gem, rune and material tabs: what there is some of, and with a hand to empty every slot.
			if (control.stock > 0 || hand.full) held.push_back(i);
			else emptySlots.push_back(i);
		} else if (control.name == BagGold) gold[0] = i;
		else if (control.name == StashGold) gold[1] = i;
		else if (Among(control.name, NoStops)) layout.leftOut.push_back(i);
	}
	for (const int i : held) stash.stops.push_back({IdOf("slot " + controls[static_cast<size_t>(i)].name), i});
	// A tab with nothing on it still has to be come to.
	if (held.empty() && !emptySlots.empty()) {
		stash.stops.push_back({IdOf("slots empty " + tab), emptySlots.front()});
		emptySlots.erase(emptySlots.begin());
	}
	layout.leftOut.insert(layout.leftOut.end(), emptySlots.begin(), emptySlots.end());
	if (gold[1] >= 0) stash.stops.push_back({IdOf("stash gold"), gold[1]});
	if (gold[0] >= 0) bag.stops.push_back({IdOf("inventory gold"), gold[0]});
	for (const std::string_view name : Slots)
		for (int i = 0; i < static_cast<int>(controls.size()); ++i)
			if (const auto& control = controls[static_cast<size_t>(i)]; control.name == name && Among(control.panel, BagPanels))
				worn.stops.push_back({IdOf(control.panel + '/' + control.name), i});

	stash.id = IdOf("stash " + tab);
	if (!tab.empty()) stash.name = Joined(stash.name, tab);
	// The screen is entered on the bag, so the stash's tab has to lead the bag's first words. Without "Stash": the player opened it.
	if (!stash.stops.empty() && !tab.empty()) bag.opening = tab + ". " + (bag.opening.empty() ? bag.name : bag.opening);
	if (!stash.stops.empty()) layout.lists.push_back(std::move(stash));
	if (!cube.stops.empty()) layout.lists.push_back(std::move(cube));
	layout.enter = layout.lists.size(); // the bag: putting things away is the commonest job
	for (auto* list : {&bag, &worn, &belt})
		if (!list->stops.empty()) layout.lists.push_back(std::move(*list));
	return layout;
}

std::string Line(const MenuPart::At& at) {
	if (at.stop.control < 0) return {};
	const auto& control = at.controls[static_cast<size_t>(at.stop.control)];
	const bool noItems = at.stop.control == at.list.grid && control.grid.items.empty();
	// A tab of slots with none held: its one stop beside the gold.
	const bool noStock = control.stock == 0 && at.list.stops.front().id == at.stop.id
		&& std::ranges::none_of(at.list.stops, [&](const Stop& other) {
			return other.id != at.stop.id && at.controls[static_cast<size_t>(other.control)].stock >= 0; });
	return noItems || noStock ? Strings::Current().slotEmpty : std::string{};
}

std::string Where(const MenuPart::At& at) {
	const auto* grid = at.stop.control == at.list.grid ? GridOf(at.controls, at.list) : nullptr;
	const int item = grid ? GridJump::ItemAt(*grid, at.stop.cell) : GridJump::Empty;
	if (item == GridJump::Empty) return {};
	const auto& strings = Strings::Current();
	const auto& found = grid->items[static_cast<size_t>(item)];
	return Joined(Format(strings.gridCell, found.y + 1, found.x + 1),
		Format(strings.itemSize[(found.width > 1 ? 2 : 0) + (found.height > 1 ? 1 : 0)], found.width, found.height));
}

std::string Cell(Controls controls, const List& list, GridJump::Cell cell, const MenuPart::Hand& hand) {
	const auto* grid = GridOf(controls, list);
	if (!grid) return {};
	const auto& strings = Strings::Current();
	// Without its size nothing can be said of what it would cover.
	if (hand.width < 1 || hand.height < 1) return Format(strings.gridCell, cell.y + 1, cell.x + 1);
	const auto& names = controls[static_cast<size_t>(list.grid)].names;
	std::string under;
	for (const int item : MenuCells::Under(*grid, hand, cell))
		under = Joined(under, static_cast<size_t>(item) < names.size() && !names[static_cast<size_t>(item)].empty()
			? names[static_cast<size_t>(item)] : std::string(strings.slotOccupied));
	return under.empty() ? Format(strings.cellFree, cell.y + 1, cell.x + 1) : Format(strings.cellOver, under.c_str(), cell.y + 1, cell.x + 1);
}

std::string RoomWords(const GridJump::Grid& grid) {
	const auto& strings = Strings::Current();
	// The largest alone: with every shape that fits it was a list to sit through.
	const auto shapes = MenuCells::Room(grid);
	if (shapes.empty()) return strings.roomFull;
	const auto largest = Format(strings.roomShape, shapes.front().width, shapes.front().height);
	return Format(strings.roomFor, largest.c_str()) + ". " + Format(strings.roomFreeCells, MenuCells::FreeCells(grid));
}

std::string Room(Controls controls, const List& list) {
	const auto* grid = GridOf(controls, list);
	return grid ? RoomWords(*grid) : std::string{};
}
}
