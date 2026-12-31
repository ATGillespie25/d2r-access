#include "test_command.h"

#include "key_bindings.h"
#include "multiplayer_window.h"
#include "text_field.h"

#include <windows.h>

#include <algorithm>
#include <charconv>
#include <iterator>
#include <utility>

namespace D2RAccess::TestCommand {
namespace {
// How much text a name may have: what the pipe takes for one line (test_pipe.h) is a little more.
constexpr size_t MaxText = 200;
struct Spelling { std::string_view word; Verb verb; bool named; };
constexpr Spelling Verbs[] = {{"do", Verb::Do, true}, {"hold", Verb::Hold, true}, {"release", Verb::Release, true},
	{"press", Verb::Press, true}, {"settle", Verb::Settle, false}, {"status", Verb::Status, false}, {"names", Verb::Names, false},
	{"console", Verb::Console, true}, {"create", Verb::Create, true}, {"look", Verb::Look, false}};

constexpr Key Keys[] = {{"space", VK_SPACE, false, true}, {"enter", VK_RETURN, false, true}, {"escape", VK_ESCAPE}, {"tab", VK_TAB}, {"up", VK_UP, true},
	{"down", VK_DOWN, true}, {"left", VK_LEFT, true}, {"right", VK_RIGHT, true}};

constexpr std::string_view OthersPanels[] = {MultiplayerWindow::Panel, "PartyPanel", "TradeLayout", TextField::ChatPanel};
constexpr std::string_view MultiplayerButton = "TCP"; // MainMenuPanel/TCP, docs/multiplayer.md

// `goto` is the loader's own warp and `spawnloc` the place where its next spawns come, for this game only.
constexpr std::string_view ConsoleWords[] = {"access-say", "cheat", "clearcorpses", "clearitems", "goto", "heal", "help", "spawnloc"};
// Each acts once. Among those left out on purpose: freeze, monfreeze, god, easykill, invincible, savecheatitems and the
// *only ones, which are settings; spawnmode, which breaks every later cheat; expansion and class, which rewrite the character.
constexpr std::string_view Cheats[] = {"gold", "killme", "killmonster", "level", "monster", "mspawn", "sethealth", "setmana", "skillTestCleanup",
	"skillpoints", "spawn", "spawngoldpiles", "stat", "waypoints"};

constexpr std::pair<std::string_view, Item::Quality> Qualities[] = {{"normal", Item::Quality::Normal}, {"magic", Item::Quality::Magic},
	{"rare", Item::Quality::Rare}, {"unique", Item::Quality::Unique}};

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
// No semicolon or quote, by which a console might take one line for two.
bool ConsoleLetter(char c) { return Letter(c) || (c >= 'A' && c <= 'Z') || std::string_view(" ,=@_").find(c) != std::string_view::npos; }

// Takes the first word off `text`. Words stand one space apart.
std::string_view TakeWord(std::string_view& text) {
	const size_t space = text.find(' ');
	const auto word = text.substr(0, space);
	text = space == std::string_view::npos ? std::string_view{} : text.substr(space + 1);
	return word;
}
bool OnList(std::span<const std::string_view> list, std::string_view word) { return std::ranges::find(list, word) != list.end(); }

std::optional<uint32_t> Number(std::string_view text) {
	uint32_t number = 0;
	const auto [end, error] = std::from_chars(text.data(), text.data() + text.size(), number);
	return error == std::errc{} && end == text.data() + text.size() ? std::optional(number) : std::nullopt;
}
}

Command Parse(std::string_view line) {
	const size_t space = line.find(' ');
	const auto word = line.substr(0, space);
	const auto name = space == std::string_view::npos ? std::string_view{} : line.substr(space + 1);
	const auto found = std::ranges::find(Verbs, word, &Spelling::word);
	if (found == std::end(Verbs) || found->named != (space != std::string_view::npos) || (found->named && name.empty())) return {};
	if (found->verb == Verb::Console) return {Verb::Console, MayConsole(name) ? std::string(name) : std::string{}};
	if (found->verb == Verb::Create) return {Verb::Create, ParseItem(name) ? std::string(name) : std::string{}};
	if (!std::ranges::all_of(name, Letter)) return {};
	return {found->verb, std::string(name)};
}

std::string_view Word(Verb verb) {
	const auto found = std::ranges::find(Verbs, verb, &Spelling::verb);
	return found == std::end(Verbs) ? std::string_view("unknown") : found->word;
}

bool MayConsole(std::string_view line) {
	if (line.size() > MaxText || !std::ranges::all_of(line, ConsoleLetter)) return false;
	const auto first = TakeWord(line);
	return OnList(ConsoleWords, first) && (first != "cheat" || OnList(Cheats, TakeWord(line)));
}

std::optional<Item> ParseItem(std::string_view text) {
	const auto quality = std::ranges::find(Qualities, TakeWord(text), &std::pair<std::string_view, Item::Quality>::first);
	const auto code = TakeWord(text);
	Item item;
	if (quality == std::end(Qualities) || code.empty() || code.size() > item.code.size()
		|| !std::ranges::all_of(code, [](char c) { return Letter(c) && c != '-'; })) return std::nullopt;
	item.quality = quality->second;
	item.code.fill(' ');
	std::ranges::copy(code, item.code.begin());
	if (text == "bag") return item;
	const size_t comma = text.find(',');
	const auto x = Number(text.substr(0, comma)), y = comma == std::string_view::npos ? std::nullopt : Number(text.substr(comma + 1));
	if (!x || !y) return std::nullopt;
	item.ground = {*x, *y};
	return item;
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
