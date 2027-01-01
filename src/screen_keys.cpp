#include "screen_keys.h"

#include "async_log.h"
#include "covered_message.h"
#include "dialog_answer.h"
#include "game_window.h"
#include "input_actions.h"
#include "key_bindings.h"
#include "panel_state.h"
#include "screen_reader.h"
#include "speech_strings.h"

#include <windows.h>

#include <algorithm>
#include <utility>

namespace D2RAccess::ScreenKeys {
namespace {
// The game's default ones that reach it in a menu: inventory (two), skill tree, hireling, party, messages, character, quest
// log, help. docs/keyboard-keys.md
struct Key { uint32_t key = 0; bool down = false; };
Key g_keys[] = {{'I'}, {'B'}, {'T'}, {'O'}, {'P'}, {'M'}, {'C'}, {'Q'}, {'H'}};
constexpr std::string_view Stashes[] = {"BankExpansionLayout", "BankOriginalLayout"};

Watch g_watch;
bool g_clicked = false;

// A key of the mod's own here, which has its answer: the game doesn't get it.
bool Ours(const D2RL::PluginContext* context, uint32_t key, const KeyBindings::Context& keys) {
	using D2RL::Input::Modifier;
	return std::ranges::any_of(InputActions::Current(context), [&](const auto& action) {
		const auto& bound = action.current;
		if ((bound.primaryKey != key || static_cast<Modifier>(bound.primaryModifier) != Modifier::None)
			&& (bound.secondaryKey != key || static_cast<Modifier>(bound.secondaryModifier) != Modifier::None)) return false;
		const auto rows = KeyBindings::Rows();
		const auto row = std::ranges::find_if(rows, [&](const KeyBindings::Row& of) { return of.key.id == action.id; });
		return row == rows.end() || KeyBindings::Resolve(*row, true, Modifier::None, keys).kept;
	});
}
}

bool KeepsOthersOut() {
	return std::ranges::any_of(PanelState::OpenPanels(), [](const std::string& panel) {
		return panel == DialogAnswer::Choices || panel == CoveredMessage::Shop || std::ranges::find(Stashes, panel) != std::end(Stashes); });
}

void Clicked() { g_clicked = true; }

void Tick(const D2RL::PluginContext* context, const KeyBindings::Context& keys, bool heard, uint64_t now) {
	const bool alone = !GameWindow::KeyDown(VK_SHIFT) && !GameWindow::KeyDown(VK_CONTROL) && !GameWindow::KeyDown(VK_MENU);
	Look look{.menu = heard && keys.menu && !keys.dead && !keys.loading && !keys.cinematic, .pressed = std::exchange(g_clicked, false),
		.panels = PanelState::Changes()};
	for (auto& key : g_keys) {
		// Each is looked at in every update, so that `tapped` tells of the time since the last one.
		const auto seen = GameWindow::LookAtKey(static_cast<int>(key.key));
		const bool was = std::exchange(key.down, seen.down);
		if (seen.tapped && !was && look.menu && alone && !look.pressed) look.pressed = !Ours(context, key.key, keys);
	}
	if (!g_watch.Next(look, now)) return;
	AsyncLog::Info(context, "[keys] a screen's key, and the game opened and shut nothing");
	ScreenReader::Answer(Strings::Current().unavailable);
}

void Reset() noexcept {
	g_watch = {};
	g_clicked = false;
}
}
