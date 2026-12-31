#include "test_command.h"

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

constexpr Key Keys[] = {{"space", VK_SPACE}, {"enter", VK_RETURN}, {"escape", VK_ESCAPE}, {"tab", VK_TAB}, {"up", VK_UP, true},
	{"down", VK_DOWN, true}, {"left", VK_LEFT, true}, {"right", VK_RIGHT, true}};

constexpr std::string_view OthersPanels[] = {MultiplayerWindow::Panel, "PartyPanel", "TradeLayout", TextField::ChatPanel};
constexpr std::string_view MultiplayerButton = "TCP"; // MainMenuPanel/TCP, docs/multiplayer.md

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

bool ReachesOthers(std::span<const std::string> openPanels, std::string_view focus) {
	return focus == MultiplayerButton || std::ranges::any_of(openPanels, [](const std::string& panel) {
		return std::ranges::find(OthersPanels, std::string_view(panel)) != std::end(OthersPanels);
	});
}
}
