#include "game_keys.h"

#include "async_log.h"
#include "game_window.h"
#include "input_actions.h"
#include "key_bindings.h"
#include "menu_keys.h"
#include "player_items.h"
#include "screen_reader.h"
#include "speech_strings.h"

#include <windows.h>

#include <algorithm>
#include <atomic>
#include <vector>

namespace D2RAccess::GameKeys {
namespace {
using D2RL::Input::Modifier;

// The game's default keys that keyboard play has left to it: inventory (two), party, messages, skill tree, hireling, and the skill slots.
constexpr uint32_t Defaults[] = {'I', 'B', 'P', 'M', 'T', 'O', VK_F1, VK_F2, VK_F3, VK_F4, VK_F5, VK_F6, VK_F7, VK_F8};

struct Watched { uint32_t key = 0; Modifier modifier = Modifier::None; bool down = false; };

Belt g_belt;
std::vector<Watched> g_ofTheLiving; // while the player is dead
std::atomic<bool> g_dead{false};    // and no text has the keys

// The services answer their own keys; keyboard_service has the answer for the rows of keyboard play.
bool OfService(std::string_view id) {
	return std::ranges::none_of(KeyBindings::Rows(), [id](const KeyBindings::Row& row) { return row.key.id == id; });
}

bool Down(uint32_t key) { return GameWindow::KeyDown(static_cast<int>(key)); }

std::vector<Watched> OfTheLiving(const D2RL::PluginContext* context) {
	std::vector<Watched> keys;
	const auto add = [&](uint32_t key, Modifier modifier) { if (key) keys.push_back({key, modifier, Down(key)}); };
	for (const uint32_t key : Defaults) add(key, Modifier::None);
	for (const auto& action : InputActions::Current(context)) {
		if (KeyBindings::WorksDead(action.id) || !OfService(action.id)) continue;
		add(action.current.primaryKey, static_cast<Modifier>(action.current.primaryModifier));
		add(action.current.secondaryKey, static_cast<Modifier>(action.current.secondaryModifier));
	}
	return keys;
}

// The bottom row of the belt. An item's place there is its slot, counted by fours from the bottom, or its column and row: the
// same for this row. INFERRED from the SDK and the belt's own reader, so what was read goes to the log with each answer.
std::optional<std::array<bool, Columns>> Bottom(const std::optional<std::vector<PlayerItems::Item>>& belt) {
	if (!belt) return std::nullopt;
	std::array<bool, Columns> filled{};
	for (const auto& item : *belt) if (item.y == 0 && item.x >= 0 && item.x < Columns) filled[static_cast<size_t>(item.x)] = true;
	return filled;
}
}

bool Pressed(std::string_view id, bool first) noexcept {
	try {
		// The game's update may have looked at the keyboard already: without this an answer waits behind the hold.
		if (first) ScreenReader::Pressed();
		return g_dead.load() && !KeyBindings::WorksDead(id) && OfService(id);
	} catch (...) { return false; }
}

void Tick(const D2RL::PluginContext* context, const Now& now) {
	g_dead = now.dead && !now.elsewhere;
	const bool heard = !now.elsewhere && MenuKeys::Foreground();
	const bool shift = Down(VK_SHIFT), control = Down(VK_CONTROL), alt = Down(VK_MENU);
	Look look{.plays = heard && now.plays, .dead = heard && now.dead};
	std::optional<std::vector<PlayerItems::Item>> belt;
	if (look.plays) belt = PlayerItems::Read(context, D2RL::Items::ContainerBit(D2RL::Items::ItemContainer::Belt));
	look.filled = Bottom(belt);
	// With Shift the potion is the hireling's.
	for (uint32_t column = 0; column < Columns; ++column) look.down[column] = !control && !alt && Down('1' + column);
	const auto answer = g_belt.Next(look);
	bool asked = answer == Answer::Dead;
	if (answer == Answer::Empty) {
		AsyncLog::InfoF(context, "[belt] a potion key found its slot empty: %zu items in the belt", belt ? belt->size() : 0);
		for (const auto& item : *belt) AsyncLog::InfoF(context, "[belt] item id=%u at %d,%d", item.id, item.x, item.y);
		ScreenReader::Answer(Strings::Current().slotEmpty);
	} else if (answer == Answer::Unread) {
		// The potion may well have been drunk.
		AsyncLog::Warn(context, "[belt] a potion key was pressed and the belt can't be read: nothing said");
	}
	if (!now.dead) g_ofTheLiving.clear();
	else {
		if (g_ofTheLiving.empty()) g_ofTheLiving = OfTheLiving(context);
		const auto held = shift + control + alt > 1 ? std::nullopt
			: std::optional(shift ? Modifier::Shift : control ? Modifier::Control : alt ? Modifier::Alt : Modifier::None);
		for (auto& watched : g_ofTheLiving) {
			const bool down = Down(watched.key);
			if (down && !watched.down && heard && held == watched.modifier) asked = true;
			watched.down = down;
		}
	}
	if (!asked) return;
	AsyncLog::Info(context, "[keys] a key for play on the death screen");
	ScreenReader::Answer(Strings::Current().playerDead);
}

void Reset() noexcept {
	g_belt = {};
	g_dead = false;
	g_ofTheLiving.clear();
}
}
