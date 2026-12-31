// The layer with two parts that are not the plugin's: a bag with stash and a skill tree, each written here as small as
// it goes. They prove that such a screen says what it holds and nothing else: no movement, no memory, no speech, no
// keys. The real ones will have more words (docs/menus.md).
#include "generated/skill_tree.h"
#include "menu_properties.h"

#include <algorithm>
#include <functional>
#include <map>
#include <optional>
#include <random>

using namespace D2RAccess;
using MenuLayer::Hand;
using MenuLayer::Spot;
using MenuOrder::Key;
using MenuOrder::Outcome;
using MenuPart::Controls;
using MenuPart::IdOf;
using MenuProperties::Player;
using MenuView::Control;
using UiText::Kind;

// ---- the bag, the worn items, the belt and the stash ----

namespace Bag {
constexpr std::string_view Stash = "BankExpansionLayout", Pack = "PlayerInventoryExpansionLayout", Hud = "HUDPanel";
constexpr std::string_view Slots[] = {"slot_head", "slot_neck", "slot_torso", "slot_right_arm", "slot_left_arm", "slot_gloves",
	"slot_right_hand", "slot_left_hand", "slot_belt", "slot_feet"};
constexpr std::string_view NotStops[] = {"close", "weaponswap_right_arm", "weaponswap_left_arm", "gold_amount_tooltip"};

bool Owns(std::string_view panel) { return panel == Stash || panel == Pack || panel == Hud; }

MenuPart::Layout Read(Controls controls, const Hand&) {
	MenuPart::Layout layout;
	MenuPart::List stash{.name = "Stash"}, pack{.id = IdOf("inventory"), .name = "Inventory"}, worn{.id = IdOf("worn"), .name = "Equipment"},
		belt{.id = IdOf("belt"), .name = "Belt"};
	for (int i = 0; i < static_cast<int>(controls.size()); ++i) {
		const auto& control = controls[static_cast<size_t>(i)];
		if (control.kind == Kind::InventoryGrid) {
			auto& list = control.panel == Stash ? stash : pack;
			list.grid = i;
			for (size_t item = 0; item < control.units.size(); ++item)
				list.stops.push_back({IdOf("item " + std::to_string(control.units[item])), i, {control.grid.items[item].x, control.grid.items[item].y}});
			if (list.stops.empty()) list.stops.push_back({IdOf(control.panel + " empty"), i, {}});
		} else if (control.name == "Belt") {
			for (int slot = 0; slot < control.grid.width * control.grid.height; ++slot)
				belt.stops.push_back({IdOf("belt " + std::to_string(slot)), i, {slot % control.grid.width, control.grid.height - 1 - slot / control.grid.width}});
		} else if (control.kind == Kind::Tabs) {
			stash.id = IdOf("stash " + std::to_string(control.openTab));
			layout.leftOut.push_back(i);
		} else if (std::ranges::find(NotStops, control.name) != std::end(NotStops)) layout.leftOut.push_back(i);
	}
	for (const auto name : Slots)
		if (const auto at = std::ranges::find(controls, name, &Control::name); at != controls.end())
			worn.stops.push_back({IdOf(name), static_cast<int>(at - controls.begin())});
	if (const auto at = std::ranges::find(controls, "gold_button", &Control::name); at != controls.end())
		pack.stops.push_back({IdOf("gold"), static_cast<int>(at - controls.begin())});
	if (stash.id) layout.lists.push_back(std::move(stash));
	layout.enter = layout.lists.size(); // the bag, since putting things away is the commonest job
	for (auto* list : {&pack, &worn, &belt}) layout.lists.push_back(std::move(*list));
	return layout;
}
std::string Where(const MenuPart::At& at) {
	return at.stop.control == at.list.grid ? "row " + std::to_string(at.stop.cell.y + 1) + ", column " + std::to_string(at.stop.cell.x + 1) : std::string{};
}
constexpr MenuPart::Part Part{.name = "bag", .owns = Owns, .read = Read, .where = Where};

struct Item { uint32_t unit; int x, y, width = 1, height = 1; };
struct World {
	std::vector<Item> bag;
	std::map<int, std::vector<Item>> tabs{{0, {}}};
	bool stashOpen = true;
	int tab = 0;
	Hand hand{};
	std::vector<std::string> open{std::string(Stash), std::string(Pack)};
	bool oddButton = false; // a control the part does not know

	static Control Grid(std::string_view panel, int width, int height, const std::vector<Item>& items) {
		Control grid{.panel = std::string(panel), .name = "grid", .kind = Kind::InventoryGrid, .grid = {width, height, {}}};
		auto sorted = items; // the game's grid is read row by row
		std::ranges::sort(sorted, {}, [](const Item& item) { return std::pair(item.y, item.x); });
		for (const auto& item : sorted) {
			grid.grid.items.push_back({item.x, item.y, item.width, item.height});
			grid.units.push_back(item.unit);
		}
		return grid;
	}
	std::vector<Control> View() const {
		std::vector<Control> view;
		const auto add = [&](std::string_view panel, std::string_view name, Kind kind) { view.push_back({.panel = std::string(panel), .name = std::string(name), .kind = kind}); };
		if (stashOpen) {
			add(Stash, "close", Kind::Button);
			add(Stash, "BankTabs", Kind::Tabs);
			view.back().grid = {5, 1, {}};
			view.back().openTab = tab;
			view.push_back(Grid(Stash, 10, 10, tabs.at(tab)));
		}
		for (const auto name : NotStops) add(Pack, name, Kind::Focusable);
		add(Pack, "gold_button", Kind::Button);
		if (oddButton) add(Pack, "SomethingNew", Kind::Button);
		view.push_back(Grid(Pack, 10, 4, bag));
		for (const auto name : Slots) add(Pack, name, Kind::InventorySlot);
		std::ranges::reverse(view.end() - std::size(Slots), view.end());
		add(Hud, "Belt", Kind::Other);
		view.back().grid = {4, 2, {}};
		return view;
	}
	void Click(Spot) {}
};
}

// ---- the skill tree ----

namespace Tree {
using namespace Generated;
constexpr std::string_view Panel = "SkillsTreePanel";
int spent = 0;         // the skill that last took a point
uint64_t state = 0;    // what a question ends on
std::string told;      // the rest of a question, once the game has drawn it

bool Owns(std::string_view panel) { return panel == Panel; }
const TreeSkill* Find(int skill) {
	const auto found = std::ranges::find(SkillTree, skill, [](const TreeSkill& one) { return static_cast<int>(one.skill); });
	return found == SkillTree.end() ? nullptr : &*found;
}
int IndexOf(Controls controls, auto&& is) {
	const auto at = std::ranges::find_if(controls, is);
	return at == controls.end() ? -1 : static_cast<int>(at - controls.begin());
}

MenuPart::Layout Read(Controls controls, const Hand&) {
	const int drawn = IndexOf(controls, [](const Control& control) { return Find(control.skill) != nullptr; });
	if (drawn < 0) return {};
	const auto& shown = *Find(controls[static_cast<size_t>(drawn)].skill);
	MenuPart::Layout layout{.keep = MenuPart::Keep::Game};
	for (int page = 1; page <= SkillTreePages; ++page) {
		const std::string name = "Page " + std::to_string(page);
		MenuPart::List list{.id = IdOf(name), .name = name, .shown = page == shown.page};
		list.tab = IndexOf(controls, [&](const Control& control) { return control.name == "Tab" + std::to_string(page - 1); });
		for (const auto& one : SkillTree) {
			if (one.playerClass != shown.playerClass || one.page != page) continue;
			list.stops.push_back({IdOf("skill " + std::to_string(one.skill)), IndexOf(controls, [&](const Control& control) { return control.skill == one.skill; })});
			if (one.skill != spent) continue;
			list.opens = list.stops.back().id;
			layout.enter = layout.lists.size();
		}
		layout.lists.push_back(std::move(list));
	}
	for (const std::string_view name : {"Cancel", "Tooltip"}) layout.leftOut.push_back(IndexOf(controls, [&](const Control& control) { return control.name == name; }));
	return layout;
}
std::string Line(const MenuPart::At& at) { return "skill " + std::to_string(at.controls[static_cast<size_t>(at.stop.control)].skill); }
MenuPart::Check Ask(const MenuPart::At&, const MenuPart::Press& press) {
	if (press.button != MenuPart::Button::Left || press.with.Any()) return {MenuPart::Check::Kind::Refuse, "never sent"};
	return {MenuPart::Check::Kind::Ask, "Press again", state, true};
}
std::string More(const MenuPart::At&, uint64_t) { return told; }
constexpr MenuPart::Part Part{.name = "tree", .owns = Owns, .read = Read, .line = Line, .check = Ask, .more = More};

struct World {
	int playerClass = 0, page = 1;
	bool sticks = false; // a click on a tab does nothing
	std::vector<std::string> open{std::string(Panel)};
	Hand hand{};
	std::vector<Control> View() const {
		std::vector<Control> view;
		for (const auto* name : {"Tab0", "Tab1", "Tab2", "Cancel", "Tooltip"}) view.push_back({.panel = std::string(Panel), .name = name});
		for (const auto& one : SkillTree)
			if (one.playerClass == playerClass && one.page == page) view.push_back({.panel = std::string(Panel), .name = "skill" + std::to_string(one.skill), .skill = one.skill});
		std::ranges::reverse(view);
		return view;
	}
	void Click(Spot tab) {
		const auto name = View()[static_cast<size_t>(tab.control)].name;
		Check(name.starts_with("Tab"), "only a tab is clicked to get to a list");
		if (!sticks) page = name.back() - '0' + 1;
	}
};
}

namespace {
constexpr MenuPart::Part Parts[] = {Bag::Part, Tree::Part};
std::string Unit(uint32_t unit) { return std::to_string(IdOf("item " + std::to_string(unit))); }

void Bags() {
	// Tall, wide and small ones, with gaps, in the bag and in two tabs of the stash.
	Bag::World world{.bag = {{1, 0, 0, 2, 3}, {2, 2, 0}, {3, 5, 1, 1, 3}, {4, 6, 3, 2, 1}, {5, 2, 2}}, .tabs = {{0, {{6, 0, 0, 2, 4}, {7, 9, 9}}}, {1, {{8, 3, 3}, {9, 4, 3}}}}};
	{
		auto player = MenuProperties::All(Parts, world);
		Check(player.Here().second == Unit(1) && player.heading == "Inventory", "the bag is entered on its first item, under its name");
		Check(player.menu.Lists().size() == 4 && player.menu.Lost().empty(), "stash, bag, worn and belt");
		Check(player.menu.Where(player.at) == "1/6, Inventory, row 1, column 1", "where it is, with what the part adds");
		(void)player.Press(Key::PreviousList);
		Check(player.Here().second == Unit(6) && player.heading == "Stash", "the stash is one Left away");
		(void)player.Press(Key::Down);
		Check(player.Here().second == Unit(7) && player.heading.empty(), "in a list its name is not said again");
	}
	{
		auto odd = world;
		odd.oddButton = true;
		const auto player = MenuProperties::All(Parts, odd);
		Check(player.menu.Lists().size() == 5 && player.menu.Lost().size() == 1, "a control the part does not know has a list of its own");
	}
	(void)MenuProperties::All(Parts, Bag::World{});
	(void)MenuProperties::All(Parts, Bag::World{.bag = {{1, 8, 1, 2, 3}}, .stashOpen = false, .open = {std::string(Bag::Pack)}});
	std::mt19937 random(7);
	for (int round = 0; round < 40; ++round) {
		Bag::World full;
		uint32_t unit = 1;
		const auto fill = [&](std::vector<Bag::Item>& items, int width, int height, int tries) {
			for (; tries > 0; --tries) {
				const Bag::Item item{unit++, static_cast<int>(random() % width), static_cast<int>(random() % height), 1 + static_cast<int>(random() % 2), 1 + static_cast<int>(random() % 4)};
				const auto grid = Bag::World::Grid("", width, height, items).grid;
				if (MenuCells::Free(grid, {true, item.width, item.height}, {item.x, item.y})) items.push_back(item);
			}
		};
		fill(full.bag, 10, 4, round);
		fill(full.tabs[0], 10, 10, 2 * round);
		(void)MenuProperties::All(Parts, full);
	}
	{
		// Things that come, go and move while the cursor stands.
		Player player(Parts, world);
		(void)player.Press(Key::Down);
		(void)player.Press(Key::Down);
		Check(player.Here().second == Unit(3), "row by row");
		auto& bag = player.world.bag;
		player.world.tabs[0].push_back({3, 5, 5, 1, 3});
		std::erase_if(bag, [](const Bag::Item& item) { return item.unit == 3; });
		player.Look();
		Check(player.Here().second == Unit(5), "an item sent away does not take the cursor along: the next one");
		bag.insert(bag.begin(), {10, 3, 0});
		player.Look();
		Check(player.Here().second == Unit(5), "one that arrives does not move it");
		for (auto& item : bag) if (item.unit == 5) item = {5, 9, 0};
		player.Look();
		Check(player.Here().second == Unit(5) && player.at.cell == GridJump::Cell{9, 0}, "nor does sorting");
		(void)player.Press(Key::PreviousList);
		std::erase_if(bag, [](const Bag::Item& item) { return item.unit == 1; });
		player.Look();
		(void)player.Press(Key::NextList);
		Check(player.Here().second == Unit(5), "from the stash it is come back to, though one above it is gone");
		bag.clear();
		player.Look();
		Check(player.List().name == "Inventory", "an emptied bag is still a place");
	}
	{
		// The stash's tab is turned by its own key: another list, and each is come back to where it was left.
		Player player(Parts, world);
		(void)player.Press(Key::PreviousList);
		(void)player.Press(Key::Down);
		player.world.tab = 1;
		player.Look();
		Check(player.Here().second == Unit(8), "the cursor is on the new tab's first item");
		(void)player.Press(Key::Down);
		player.world.tab = 0;
		player.Look();
		Check(player.Here().second == Unit(7), "and back on the one left");
		player.world.tab = 1;
		player.Look();
		Check(player.Here().second == Unit(9), "both ways");
		(void)player.Press(Key::NextList);
		player.world.tab = 0;
		player.Look();
		Check(player.Here().second == Unit(1), "from the bag, a tab turned leaves the cursor there");
		// The stash is shut, the bag left open, and both opened again.
		(void)player.Press(Key::PreviousList);
		player.world.stashOpen = false;
		player.Look();
		Check(player.List().name == "Inventory", "with the stash gone the cursor is in the bag");
		player.world.open.clear();
		player.menu.Read(Parts, {}, player.world.open);
		player.at = {};
		player.world.stashOpen = true;
		player.world.open = {std::string(Bag::Stash), std::string(Bag::Pack)};
		player.Look();
		(void)player.Press(Key::PreviousList);
		Check(player.Here().second == Unit(6), "nothing is remembered once the panels were shut");
	}
}

void Held() {
	const Bag::World world{.bag = {{1, 0, 0, 2, 3}, {2, 2, 0}, {3, 5, 1, 1, 3}}, .tabs = {{0, {{6, 0, 0, 2, 4}}}}};
	Player player(Parts, world);
	(void)player.Press(Key::Last);
	(void)player.Press(Key::Up);
	Check(player.Here().second == Unit(3), "on the item to be picked up");
	player.world.bag.pop_back();
	player.world.hand = {true, 1, 3};
	player.Look();
	Check(player.at.cell == GridJump::Cell{5, 1} && player.menu.Where(player.at) == "Inventory", "a picked up item is over the cell it lay on");
	{
		// A on Arrows and an Amulet with an item in hand, 2026-12-30: the game did nothing and nothing was said.
		using Kind = MenuLayer::Acted::Kind;
		auto over = player;
		const auto press = [&](GridJump::Cell cell) { over.at.cell = cell; return over.menu.Act(over.at, {}).kind; };
		Check(press({5, 1}) == Kind::Click && press({0, 0}) == Kind::Click, "on free cells and over one item the press is the game's");
		over.world.hand = {true, 2, 1};
		over.Look();
		Check(press({1, 0}) == Kind::NoRoom, "over two there is no room");
	}

	// Every cell it can lie on, every arrow, wrapping or not.
	constexpr std::pair<Key, Key> Opposites[] = {{Key::Up, Key::Down}, {Key::Down, Key::Up}, {Key::Left, Key::Right}, {Key::Right, Key::Left}};
	auto walker = player;
	(void)walker.Press(Key::First);
	size_t cells = 0;
	for (int y = 0; y < 2; ++y) {
		for (int x = 0; x < 10; ++x, ++cells) {
			Check(walker.at.cell == GridJump::Cell{x, y}, "Right goes along the row, one cell at a time");
			for (const bool wrap : {true, false})
				for (const auto& [key, back] : Opposites) {
					auto there = walker;
					if (there.Press(key, wrap) != Outcome::Moved) { Check(!wrap && there.at == walker.at, "it stays at an edge without wrapping"); continue; }
					Check(there.at.cell.y <= 1 && there.at.control == walker.at.control, "never sticking out of the grid, nor leaving it");
					(void)there.Press(back, wrap);
					Check(there.at == walker.at, "and the opposite arrow goes back");
				}
			(void)walker.Press(Key::Right);
		}
		(void)walker.Press(Key::Down);
	}
	(void)walker.Press(Key::Last);
	Check(walker.at.cell == GridJump::Cell{9, 1} && walker.Press(Key::Right, true, true) == Outcome::Silent, "a held arrow stops at the edge");

	(void)player.Press(Key::PreviousList);
	Check(player.List().name == "Stash" && player.at.cell == GridJump::Cell{2, 0}, "Tab goes to the stash, on the first room for it");
	(void)player.Press(Key::Down);
	(void)player.Press(Key::NextList);
	Check(player.List().name == "Inventory" && player.at.cell == GridJump::Cell{5, 1}, "and back to the cell left");
	(void)player.Press(Key::PreviousList);
	Check(player.at.cell == GridJump::Cell{2, 1}, "both ways");
	(void)player.Press(Key::NextList);
	(void)player.Press(Key::NextList);
	Check(player.Name() == "slot_head" && player.Press(Key::Right) == Outcome::Stays && player.Press(Key::Down) == Outcome::Moved && player.Name() == "slot_neck",
		"over the worn items Up and Down go by slot, and Left and Right change no list");
	(void)player.Press(Key::PreviousList);
	(void)player.Press(Key::Right);
	(void)player.Press(Key::Right);
	player.world.bag.push_back({3, 7, 1, 1, 3});
	player.world.hand = {};
	player.Look();
	Check(player.Here().second == Unit(3), "laid down, it is what the cursor is on");
	(void)player.Press(Key::Up);
	Check(player.Here().second == Unit(2), "and the arrows go by item again");
}

void Trees() {
	for (int playerClass = 0; playerClass < Generated::SkillTreeClasses; ++playerClass)
		for (int page = 1; page <= Generated::SkillTreePages; ++page) {
			const auto player = MenuProperties::All(Parts, Tree::World{.playerClass = playerClass, .page = page});
			Check(player.menu.Lists().size() == 3 && player.List().stops.size() == 10, "three lists of ten");
		}
	{
		// The skill that last took a point is in a tab that is not open.
		Tree::spent = 16;
		Player player(Parts, Tree::World{.page = 3});
		Check(player.world.page == 1 && player.menu.Line(player.at) == "skill 16" && player.heading == "Page 1", "its tab is opened, and the cursor is on it");
		Tree::spent = 0;
		// The tab turned by the Page keys.
		const auto left = player.Here();
		player.world.page = 2;
		player.Look();
		Check(player.List().name == "Page 2" && player.heading == "Page 2", "the cursor goes along with a tab");
		player.world.page = 1;
		player.Look();
		Check(player.Here() == left, "and back to the skill left");
		// Shut and opened again on another tab, in play between.
		(void)player.Press(Key::Down);
		const auto last = player.Here();
		player.menu.Release();
		player.at = {};
		player.world.page = 3;
		player.Look();
		Check(player.Here() == last, "the tree is come back to where it was left");
		player.menu.Release();
		player.menu.NewGame();
		player.at = {};
		player.world.page = 1;
		player.Look();
		Check(player.Here().second == std::to_string(player.List().stops.front().id), "until the game is left");
	}
	{
		// A tab that does not open.
		MenuLayer::Menu menu;
		const Tree::World world;
		menu.Read(Parts, world.View(), world.open);
		const auto at = menu.Entrance({}).to;
		(void)menu.Stand(at);
		Check(menu.Press(at, Key::NextList, false, true).outcome == Outcome::Turn && menu.Turning(), "a list behind a tab waits for it");
		menu.Read(Parts, world.View(), world.open);
		Check(menu.Settle({}, at, true).to == at && menu.Turning(), "with the cursor where it was");
		menu.GiveUp();
		Check(!menu.Turning() && menu.Settle({}, at, true).to == at, "and there it stays");
		Tree::spent = 16;
		menu.Release();
		menu.NewGame();
		Tree::World other{.page = 3};
		menu.Read(Parts, other.View(), other.open);
		Check(menu.Entrance({}).outcome == Outcome::Turn, "a menu can open on a list behind a tab");
		menu.GiveUp();
		Check(menu.Entrance({}).outcome == Outcome::Moved, "and is entered on what is open if that does not come");
		Tree::spent = 0;
	}
}

// The second press, which every way out of the first has to take back.
void Questions() {
	using Kind = MenuLayer::Acted::Kind;
	uint64_t now = 1000;
	const auto press = [&] { return MenuPart::Press{.now = now}; };
	const auto ask = [&](Player<Tree::World>& player) {
		now += 1000;
		const auto acted = player.menu.Act(player.at, press());
		Check(acted.kind == Kind::Say && acted.say == "Press again" && player.menu.Asking(), "the first press asks and does nothing");
	};
	const auto answer = [&](Player<Tree::World>& player) {
		player.menu.KeysUp();
		now += 1000;
		return player.menu.Act(player.at, press()).kind;
	};
	Player player(Parts, Tree::World{});
	ask(player);
	Check(answer(player) == Kind::Click && !player.menu.Asking(), "the second goes through");
	ask(player);
	now += 1000;
	Check(player.menu.Act(player.at, press()).kind == Kind::Done, "a key not yet let go of is not a second press");
	player.menu.KeysUp();
	now -= 1000 - MenuAsk::BounceMs + 1;
	Check(player.menu.Act(player.at, press()).kind == Kind::Done, "nor one that comes at once");
	Check(answer(player) == Kind::Click, "after which the question still stands");
	{
		// Every way out of it: the next press asks again.
		const std::pair<const char*, std::function<void(Player<Tree::World>&)>> ways[] = {
			{"the cursor moved and came back", [](auto& p) { (void)p.Press(Key::Down); (void)p.Press(Key::Up); }},
			{"a key with nowhere to go", [](auto& p) { (void)p.menu.Press(p.at, Key::Up, true, false); }},
			{"another tab and back", [](auto& p) { (void)p.Press(Key::NextList); (void)p.Press(Key::PreviousList); }},
			{"Page Down and Up", [](auto& p) {
				for (const int delta : {1, -1})
					if (const auto turn = p.menu.TurnTab(p.at, delta); turn && turn->outcome == Outcome::Turn) { p.world.Click(turn->to); p.Look(); }
			}},
			{"U", [](auto& p) { (void)p.menu.Next(p.at, false); }},
			{"another key or a command of the menu", [](auto& p) { p.menu.Unask(); }},
			{"a panel opening over it", [](auto& p) { p.world.open.push_back("ConfirmationModal"); p.Look(); p.world.open.pop_back(); p.Look(); }},
			{"the menu shut and opened", [](auto& p) { p.menu.Release(); p.at = {}; p.Look(); }},
			{"a new game", [](auto& p) { p.menu.NewGame(); }},
			{"what was asked about changing", [](auto&) { ++Tree::state; }},
		};
		for (const auto& [name, way] : ways) {
			Player other(Parts, Tree::World{});
			ask(other);
			way(other);
			other.menu.KeysUp();
			ask(other);
			Check(true, name);
			Check(answer(other) == Kind::Click, std::string("and can be asked again after ") + name);
		}
	}
	{
		// What is never sent says so, and ends a question too.
		ask(player);
		now += 1000;
		for (const MenuPart::Press other : {MenuPart::Press{.button = MenuPart::Button::Right}, MenuPart::Press{.with = {.shift = true}}}) {
			const auto acted = player.menu.Act(player.at, other);
			Check(acted.kind == Kind::Say && acted.say == "never sent" && !player.menu.Asking(), "a press that is refused");
		}
		ask(player);
	}
	{
		// The rest of the question, once, when it can be told.
		Player other(Parts, Tree::World{});
		Tree::told.clear();
		ask(other);
		Check(other.menu.Follow(other.at, now).empty(), "nothing to add yet");
		Tree::told = "8 more damage";
		Check(other.menu.Follow(other.at, now) == "8 more damage" && other.menu.Follow(other.at, now).empty(), "then once");
		ask(other = Player(Parts, Tree::World{}));
		(void)other.Press(Key::Down);
		Check(other.menu.Follow(other.at, now).empty(), "and not after the cursor has left");
		Tree::told.clear();
	}
	{
		// With a panel no part has, the menu goes by where things are drawn, and a press there is still asked first.
		Tree::World world;
		world.open.push_back("CharacterStatsPanel");
		auto view = world.View();
		const auto skill = std::ranges::find_if(view, [](const Control& control) { return control.skill >= 0; });
		const Spot at{static_cast<int>(skill - view.begin())};
		view.push_back({.panel = "CharacterStatsPanel", .name = "strength"});
		MenuLayer::Menu menu;
		menu.Read(Parts, view, world.open);
		now += 1000;
		Check(!menu.Holds() && menu.Act(at, press()).kind == Kind::Say, "asked without the parts having the menu");
		menu.KeysUp();
		now += 1000;
		menu.Read(Parts, view, world.open);
		Check(menu.Act(at, press()).kind == Kind::Click, "and answered after the menu is read again");
		Check(menu.Act({static_cast<int>(view.size()) - 1}, press()).kind == Kind::Click, "the other panel's controls are clicked as ever");
	}
	Check(Player(Parts, Bag::World{}).menu.Act({}, press()).kind == Kind::Click, "with no part to answer, a click is a click");
}

// Both open at once: Tab goes on from one part's lists to the next one's.
struct Both {
	Bag::World bag{.bag = {{1, 0, 0, 2, 3}, {2, 2, 0}}, .stashOpen = false};
	Tree::World tree;
	std::vector<std::string> open{std::string(Bag::Pack), std::string(Tree::Panel)};
	Hand hand{};
	std::vector<Control> View() const {
		auto view = bag.View();
		const auto more = tree.View();
		view.insert(view.end(), more.begin(), more.end());
		return view;
	}
	void Click(Spot tab) { tree.Click({tab.control - static_cast<int>(bag.View().size())}); }
};
}

int main() {
	Bags();
	Questions();
	Held();
	Trees();
	const auto both = MenuProperties::All(Parts, Both{});
	Check(both.menu.Lists().size() == 6 && both.List().name == "Page 1", "side by side, entered on the panel opened last");
	Passed();
}
