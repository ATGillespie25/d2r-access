#include "key_watch.h"

#include "async_log.h"
#include "game_window.h"
#include "input_actions.h"

#include <windows.h>

#include <algorithm>
#include <array>
#include <atomic>
#include <optional>

namespace D2RAccess::KeyWatch {
namespace {
using D2RL::Input::Modifier;
using GameWindow::KeyDown;
using MissedPress::Found;

constexpr size_t Codes = 256;       // Windows has no more key codes

struct Bound { const KeyBindings::Row* row; Modifier modifier; };
struct Watched {
	uint32_t key = 0;
	std::vector<Bound> bound;
	MissedPress::Key state;
	std::optional<Modifier> modifier; // as the key went down; none for two at once, which no binding has
	bool down = false;
	uint64_t letGo = 0; // before the last press; 0 for never
};

std::vector<Watched> g_keys, g_listKeys; // those of play; those of the settings list
std::array<std::atomic<bool>, Codes> g_reported{};
std::array<std::atomic<uint32_t>, 4> g_describe{}; // the describe key's codes, 0 for an empty place
bool g_plays = false;
int g_revision = 0;
uint64_t g_brokeMs = 0; // when the level last changed or play ended

std::optional<Modifier> Held() {
	const bool shift = KeyDown(VK_SHIFT), control = KeyDown(VK_CONTROL), alt = KeyDown(VK_MENU);
	if (shift + control + alt > 1) return std::nullopt;
	return shift ? Modifier::Shift : control ? Modifier::Control : alt ? Modifier::Alt : Modifier::None;
}

using KeyBindings::Row;
using Play::Command;

// Opens the list, or steps through it once it is open.
bool OfList(const Row& row) {
	switch (row.command) {
	case Command::Settings: case Command::SettingsChange: case Command::SettingsBack: case Command::SettingsLower:
	case Command::ReadPrevious: case Command::ReadNext: case Command::ReadFirst: case Command::ReadLast:
	case Command::Describe: return true; // over the open list it has its own answer
	default: return false;
	}
}
bool OfPlay(const Row& row) { return row.where != KeyBindings::Where::SettingsList; }

// The keys as they are bound now; what is known of one that is still bound stays.
void Bind(const std::vector<BindingStore::Action>& actions, std::vector<Watched>& known, bool (*of)(const Row&)) {
	std::vector<Watched> keys;
	const auto add = [&](const KeyBindings::Row& row, uint32_t key, uint32_t modifier) {
		if (!key || key >= Codes) return;
		auto at = std::ranges::find(keys, key, &Watched::key);
		if (at == keys.end()) {
			const auto before = std::ranges::find(known, key, &Watched::key);
			keys.push_back(before == known.end() ? Watched{.key = key} : *before);
			at = keys.end() - 1;
			at->bound.clear();
		}
		at->bound.push_back({&row, static_cast<Modifier>(modifier)});
	};
	for (const auto& row : KeyBindings::Rows()) {
		if (!of(row)) continue;
		const auto action = std::ranges::find(actions, row.key.id, &BindingStore::Action::id);
		if (action == actions.end()) continue;
		add(row, action->current.primaryKey, action->current.primaryModifier);
		add(row, action->current.secondaryKey, action->current.secondaryModifier);
	}
	known = std::move(keys);
}

// What the binding of a watched key makes of its press: the row, if one goes with what was held.
const Row* RowOf(const Watched& watched) {
	if (!watched.modifier) return nullptr;
	const auto bound = std::ranges::find(watched.bound, *watched.modifier, &Bound::modifier);
	return bound == watched.bound.end() ? nullptr : bound->row;
}

Found Next(Watched& watched, MissedPress::Look look, bool reported) {
	look.down = KeyDown(static_cast<int>(watched.key));
	look.reported = reported;
	if (look.down && !watched.down) {
		watched.modifier = Held();
		watched.letGo = watched.state.UpAt();
	}
	watched.down = look.down;
	return watched.state.Next(look);
}
}

std::vector<Press> Look(const D2RL::PluginContext* context, const Now& now) {
	// Options can change a key only out of play.
	if (g_keys.empty() || (now.plays && !g_plays)) {
		const auto actions = InputActions::Current(context);
		Bind(actions, g_keys, OfPlay);
		Bind(actions, g_listKeys, OfList);
		size_t at = 0;
		for (auto& code : g_describe) code = 0;
		for (const auto& watched : g_keys)
			if (at < g_describe.size() && std::ranges::any_of(watched.bound, [](const Bound& bound) { return bound.row->command == Command::Describe; }))
				g_describe[at++] = watched.key;
	}
	const bool broke = now.revision != g_revision || (g_plays && !now.plays);
	g_revision = now.revision;
	g_plays = now.plays;
	if (broke) g_brokeMs = now.ms;
	std::array<bool, Codes> reported{};
	for (const auto* keys : {&g_keys, &g_listKeys})
		for (const auto& watched : *keys) if (g_reported[watched.key].exchange(false)) reported[watched.key] = true;
	std::vector<Press> presses;
	const auto take = [&](const Row& row, const Watched& watched, Found found) {
		if (found == Found::Missed) AsyncLog::InfoF(context, "[keys] %s went down and the loader reported nothing for %llu ms: taken all the same", row.key.id,
			static_cast<unsigned long long>(MissedPress::GraceMs));
		presses.push_back({&row, watched.key, *watched.modifier, found, watched.state.Describing()});
	};
	const bool describing = now.describing || DescribeKeyDown();
	for (auto& watched : g_keys) {
		const Found found = Next(watched, {.ms = now.ms, .plays = now.plays, .broke = broke, .describing = describing}, reported[watched.key]);
		const Row* row = found == Found::None ? nullptr : RowOf(watched);
		if (!row) continue;
		// Each one: a line for one press at most, and a lost press must show.
		if (found == Found::Unreported)
			AsyncLog::InfoF(context, "[keys] %s went down and the loader reported nothing: left alone, no change of level or menu explains it "
				"(last let go %llu ms ago, last change %llu ms ago)", row->key.id, static_cast<unsigned long long>(watched.letGo ? now.ms - watched.letGo : 0),
				static_cast<unsigned long long>(g_brokeMs ? now.ms - g_brokeMs : 0));
		else take(*row, watched, found);
	}
	for (auto& watched : g_listKeys) {
		const Found found = Next(watched, {.ms = now.ms, .plays = now.noGame, .deaf = true}, reported[watched.key]);
		const Row* row = found == Found::Missed ? RowOf(watched) : nullptr;
		if (row && (now.settings || row->command == Command::Settings)) take(*row, watched, found);
	}
	return presses;
}

void Reported(uint32_t key) { if (key < Codes) g_reported[key] = true; }

bool DescribeKeyDown() {
	return std::ranges::any_of(g_describe, [](const std::atomic<uint32_t>& code) { return code && KeyDown(static_cast<int>(code.load())); });
}

void Reset() {
	g_keys.clear();
	g_listKeys.clear();
	for (auto& reported : g_reported) reported = false;
	for (auto& code : g_describe) code = 0;
	g_plays = false;
	g_revision = 0;
	g_brokeMs = 0;
}
}
