#include "key_watch.h"

#include "async_log.h"
#include "input_actions.h"

#include <windows.h>

#include <algorithm>
#include <array>
#include <atomic>
#include <optional>

namespace D2RAccess::KeyWatch {
namespace {
using D2RL::Input::Modifier;
using MissedPress::Found;

constexpr size_t Codes = 256;       // Windows has no more key codes
constexpr uint64_t NoteMs = 10'000; // Policy: at most one line in this long about presses nothing explains

struct Bound { const KeyBindings::Row* row; Modifier modifier; };
struct Watched {
	uint32_t key = 0;
	std::vector<Bound> bound;
	MissedPress::Key state;
	std::optional<Modifier> modifier; // as the key went down; none for two at once, which no binding has
	bool down = false;
};

std::vector<Watched> g_keys;
std::array<std::atomic<bool>, Codes> g_reported{};
bool g_plays = false;
int g_revision = 0;
uint64_t g_nextNote = 0;

bool Down(int key) { return (GetAsyncKeyState(key) & 0x8000) != 0; }

std::optional<Modifier> Held() {
	const bool shift = Down(VK_SHIFT), control = Down(VK_CONTROL), alt = Down(VK_MENU);
	if (shift + control + alt > 1) return std::nullopt;
	return shift ? Modifier::Shift : control ? Modifier::Control : alt ? Modifier::Alt : Modifier::None;
}

// The keys as they are bound now; what is known of one that is still bound stays.
void Bind(const D2RL::PluginContext* context) {
	std::vector<Watched> keys;
	const auto add = [&](const KeyBindings::Row& row, uint32_t key, uint32_t modifier) {
		if (!key || key >= Codes) return;
		auto at = std::ranges::find(keys, key, &Watched::key);
		if (at == keys.end()) {
			const auto before = std::ranges::find(g_keys, key, &Watched::key);
			keys.push_back(before == g_keys.end() ? Watched{.key = key} : *before);
			at = keys.end() - 1;
			at->bound.clear();
		}
		at->bound.push_back({&row, static_cast<Modifier>(modifier)});
	};
	const auto actions = InputActions::Current(context);
	for (const auto& row : KeyBindings::Rows()) {
		if (row.command == Play::Command::None || row.where == KeyBindings::Where::SettingsList) continue;
		const auto action = std::ranges::find(actions, row.key.id, &BindingStore::Action::id);
		if (action == actions.end()) continue;
		add(row, action->current.primaryKey, action->current.primaryModifier);
		add(row, action->current.secondaryKey, action->current.secondaryModifier);
	}
	g_keys = std::move(keys);
}
}

std::vector<Press> Look(const D2RL::PluginContext* context, const Now& now) {
	// Options can change a key only out of play.
	if (g_keys.empty() || (now.plays && !g_plays)) Bind(context);
	const bool broke = now.revision != g_revision || (g_plays && !now.plays);
	g_revision = now.revision;
	g_plays = now.plays;
	std::vector<Press> presses;
	for (auto& watched : g_keys) {
		const bool down = Down(static_cast<int>(watched.key));
		if (down && !watched.down) watched.modifier = Held();
		watched.down = down;
		const Found found = watched.state.Next({.ms = now.ms, .down = down, .plays = now.plays, .broke = broke, .reported = g_reported[watched.key].exchange(false)});
		if (found == Found::None || !watched.modifier) continue;
		const auto bound = std::ranges::find(watched.bound, *watched.modifier, &Bound::modifier);
		if (bound == watched.bound.end()) continue;
		const char* id = bound->row->key.id;
		if (found == Found::Unreported) {
			if (now.ms < g_nextNote) continue;
			g_nextNote = now.ms + NoteMs;
			AsyncLog::InfoF(context, "[keys] %s went down and the loader reported nothing: left alone, no change of level or menu explains it", id);
			continue;
		}
		if (found == Found::Missed) AsyncLog::InfoF(context, "[keys] %s went down and the loader reported nothing for %llu ms: taken all the same", id,
			static_cast<unsigned long long>(MissedPress::GraceMs));
		presses.push_back({bound->row, watched.key, *watched.modifier, found});
	}
	return presses;
}

void Reported(uint32_t key) { if (key < Codes) g_reported[key] = true; }

void Reset() {
	g_keys.clear();
	for (auto& reported : g_reported) reported = false;
	g_plays = false;
	g_revision = 0;
	g_nextNote = 0;
}
}
