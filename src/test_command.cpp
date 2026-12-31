#include "test_command.h"

#include "key_bindings.h"
#include "multiplayer_window.h"
#include "text_field.h"

#include <windows.h>

#include <algorithm>
#include <iterator>
#include <utility>

namespace D2RAccess::TestCommand {
namespace {
struct Spelling { std::string_view word; Verb verb; bool named; };
constexpr Spelling Verbs[] = {{"do", Verb::Do, true}, {"hold", Verb::Hold, true}, {"release", Verb::Release, true},
	{"press", Verb::Press, true}, {"settle", Verb::Settle, false}, {"status", Verb::Status, false}, {"names", Verb::Names, false}};

constexpr Key Keys[] = {{"space", VK_SPACE, false, true}, {"enter", VK_RETURN, false, true}, {"escape", VK_ESCAPE}, {"tab", VK_TAB}, {"up", VK_UP, true},
	{"down", VK_DOWN, true}, {"left", VK_LEFT, true}, {"right", VK_RIGHT, true}};

constexpr std::string_view OthersPanels[] = {MultiplayerWindow::Panel, "PartyPanel", "TradeLayout", TextField::ChatPanel};
constexpr std::string_view MultiplayerButton = "TCP"; // MainMenuPanel/TCP, docs/multiplayer.md

// What an action does to a menu: goes to another place or reads.
bool MovesOrReads(const KeyBindings::Row& row) {
	using KeyBindings::Menu;
	using Play::Command;
	switch (row.menu) {
	case Menu::TabPrevious: case Menu::TabNext: case Menu::MenuPrevious: case Menu::MenuNext: case Menu::PagePrevious: case Menu::PageNext:
	case Menu::ListPrevious: case Menu::ListNext: case Menu::PanelPrevious: case Menu::PanelNext: case Menu::Usable: case Menu::Detail: return true;
	case Menu::None: break;
	default: return false;
	}
	return row.command == Command::ReadFirst || row.command == Command::ReadLast || row.command == Command::CompareItem || row.command == Command::CompareEquipped;
}

bool Letter(char c) { return (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '-'; }
}

Command Parse(std::string_view line) {
	const size_t space = line.find(' ');
	const auto word = line.substr(0, space);
	const auto name = space == std::string_view::npos ? std::string_view{} : line.substr(space + 1);
	const auto found = std::ranges::find(Verbs, word, &Spelling::word);
	if (found == std::end(Verbs) || found->named != (space != std::string_view::npos) || (found->named && name.empty()) || !std::ranges::all_of(name, Letter)) return {};
	return {found->verb, std::string(name)};
}

std::string_view Word(Verb verb) {
	const auto found = std::ranges::find(Verbs, verb, &Spelling::verb);
	return found == std::end(Verbs) ? std::string_view("unknown") : found->word;
}

const Key* FindKey(std::string_view name) {
	const auto found = std::ranges::find(Keys, name, &Key::name);
	return found == std::end(Keys) ? nullptr : found;
}

Others Near(std::span<const std::string> openPanels, std::string_view focus, std::string_view cursor) {
	const bool open = std::ranges::any_of(openPanels, [](const std::string& panel) {
		return std::ranges::find(OthersPanels, std::string_view(panel)) != std::end(OthersPanels);
	});
	return open ? Others::Open : focus == MultiplayerButton || cursor == MultiplayerButton ? Others::Button : Others::None;
}

bool MayPress(Others others, const Key& key) {
	return others == Others::None || (others == Others::Button ? !key.presses : key.code == VK_ESCAPE);
}

bool MayDo(Others others, std::string_view action) {
	if (others != Others::Button) return others == Others::None;
	const auto rows = KeyBindings::Rows();
	const auto row = std::ranges::find(rows, action, [](const KeyBindings::Row& each) { return std::string_view(each.key.id); });
	return row != rows.end() && MovesOrReads(*row);
}
}
