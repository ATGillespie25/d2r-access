#include "test_command.h"

#include "key_bindings.h"
#include "multiplayer_window.h"
#include "situation_command.h"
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
	{"press", Verb::Press, true}, {"type", Verb::Type, true}, {"walked", Verb::Walked, true}, {"quiet", Verb::Quiet, false}, {"settle", Verb::Settle, false}, {"status", Verb::Status, false}, {"names", Verb::Names, false},
	{"console", Verb::Console, true}, {"create", Verb::Create, true}, {"look", Verb::Look, false},
	{"make", Verb::Make, true}};

constexpr Key Keys[] = {{"space", VK_SPACE, false, true}, {"enter", VK_RETURN, false, true}, {"escape", VK_ESCAPE}, {"tab", VK_TAB}, {"up", VK_UP, true},
	{"down", VK_DOWN, true}, {"left", VK_LEFT, true}, {"right", VK_RIGHT, true},
	// The belt's, and the game's own windows: the inventory (two), the skill tree, the hireling, and those that reach it in a
	// menu only: the character screen, the quest log, the help. Left out on purpose: P, the
	// party, and M, its messages, which are about other people; F4, which with Alt ends the game.
	{"1", '1'}, {"2", '2'}, {"3", '3'}, {"4", '4'}, {"i", 'I'}, {"b", 'B'}, {"t", 'T'}, {"o", 'O'}, {"c", 'C'}, {"q", 'Q'}, {"h", 'H'},
	// They change a text or go about in it. Delete on a character asks whether to delete it.
	{"backspace", VK_BACK, false, false, Key::Use::Text}, {"delete", VK_DELETE, true, false, Key::Use::TextOrRow},
	{"home", VK_HOME, true, false, Key::Use::Text}, {"end", VK_END, true, false, Key::Use::Text},
	{"shift", VK_SHIFT, false, false, Key::Use::Modifier}, {"ctrl", VK_CONTROL, false, false, Key::Use::Modifier},
	{"alt", VK_MENU, false, false, Key::Use::Modifier}};
constexpr int MostSubtiles = 200; // of a walk that is waited for: farther than any loaded ground. Policy

constexpr std::string_view OthersPanels[] = {MultiplayerWindow::Panel, "PartyPanel", "TradeLayout", TextField::ChatPanel};
constexpr std::string_view MultiplayerButton = "TCP"; // MainMenuPanel/TCP, docs/multiplayer.md

// `goto` is the loader's own warp and `spawnloc` the place where its next spawns come, for this game only.
constexpr std::string_view ConsoleWords[] = {"access-say", "access-skill-text", "cheat", "clearcorpses", "clearitems", "goto", "heal", "help", "spawnloc"};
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
}

Command Parse(std::string_view line) {
	const size_t space = line.find(' ');
	const auto word = line.substr(0, space);
	const auto name = space == std::string_view::npos ? std::string_view{} : line.substr(space + 1);
	const auto found = std::ranges::find(Verbs, word, &Spelling::word);
	if (found == std::end(Verbs) || found->named != (space != std::string_view::npos) || (found->named && name.empty())) return {};
	if (found->verb == Verb::Console) return {Verb::Console, MayConsole(name) ? std::string(name) : std::string{}};
	if (found->verb == Verb::Create) return {Verb::Create, ParseItem(name) ? std::string(name) : std::string{}};
	if (found->verb == Verb::Make) return {Verb::Make, name.size() <= MaxText && SituationCommand::Parse(name) ? std::string(name) : std::string{}};
	if (found->verb == Verb::Type) return {Verb::Type, IsText(name) ? std::string(name) : std::string{}};
	if (!std::ranges::all_of(name, Letter)) return {};
	return {found->verb, std::string(name)};
}

std::string_view Word(Verb verb) {
	const auto found = std::ranges::find(Verbs, verb, &Spelling::verb);
	return found == std::end(Verbs) ? std::string_view("unknown") : found->word;
}

std::string Shown(const Command& command) {
	std::string text(Word(command.verb));
	if (command.name.empty()) return text;
	return text + " " + (command.verb == Verb::Type ? std::to_string(command.name.size()) + " characters" : command.name);
}

bool IsText(std::string_view text) {
	return !text.empty() && text.size() <= MaxText && std::ranges::all_of(text, [](char c) {
		return Letter(c) || (c >= 'A' && c <= 'Z') || c == ' ' || c == ',' || c == '_';
	});
}

std::optional<int> Distance(std::string_view text) {
	int number = 0;
	const auto read = std::from_chars(text.data(), text.data() + text.size(), number);
	if (read.ec != std::errc{} || read.ptr != text.data() + text.size() || number < 1 || number > MostSubtiles) return std::nullopt;
	return number;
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
	if (quality == std::end(Qualities) || text != "bag" || code.empty() || code.size() > item.code.size()
		|| !std::ranges::all_of(code, [](char c) { return Letter(c) && c != '-'; })) return std::nullopt;
	item.quality = quality->second;
	item.code.fill(' ');
	std::ranges::copy(code, item.code.begin());
	return item;
}

const Key* FindKey(std::string_view name) {
	const auto found = std::ranges::find(Keys, name, &Key::name);
	return found == std::end(Keys) ? nullptr : found;
}

Others Near(std::span<const std::string> openPanels, std::string_view focus, std::string_view cursor, bool alone) {
	bool open = false, chat = false;
	for (const std::string_view panel : openPanels) {
		if (!OnList(OthersPanels, panel)) continue;
		(alone && panel == TextField::ChatPanel ? chat : open) = true;
	}
	return open ? Others::Open : chat ? Others::OwnChat : focus == MultiplayerButton || cursor == MultiplayerButton ? Others::Button : Others::None;
}

bool MayPress(Others others, const Key& key, bool text, bool row) {
	if ((key.use == Key::Use::Text || key.use == Key::Use::TextOrRow) && !text && !(row && key.use == Key::Use::TextOrRow)) return false;
	return others == Others::None || others == Others::OwnChat || (others == Others::Button ? !key.presses : key.code == VK_ESCAPE);
}

bool MayType(Others others, bool text) { return text && (others == Others::None || others == Others::OwnChat); }

bool MayDo(Others others, std::string_view action) {
	if (others != Others::Button) return others == Others::None;
	const auto rows = KeyBindings::Rows();
	const auto row = std::ranges::find(rows, action, [](const KeyBindings::Row& each) { return std::string_view(each.key.id); });
	return row != rows.end() && MovesOrReads(*row);
}
}
