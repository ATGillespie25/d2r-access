#pragma once

#include <cstddef>
#include <cstdint>
#include <string_view>

namespace D2RL { struct PluginContext; }

// The plugin's services as rows of one table, from which they are started, run each update, timed and ended.
// What is wrong with a table is found as it is compiled: plugin.cpp holds it to the checks below. No game types.
// Unit-tested (tests/service_table_tests.cpp).
namespace D2RAccess::ServiceTable {
struct Update {
	const D2RL::PluginContext* context = nullptr;
	uint64_t now = 0;
	// The in-game text reader has the speech for this update; set by it for those after it.
	bool uiOwnsSpeech = false;
};

using Traits = unsigned;
inline constexpr Traits Hooks = 1;  // started only while [native] in the config allows code hooks
inline constexpr Traits Vital = 2;  // without it the plugin does not load
inline constexpr Traits Panels = 4; // its tick may open or close a panel of the game

struct Row {
	const char* name = "";              // the log's
	void (*tick)(Update&) = nullptr;
	bool (*start)(const D2RL::PluginContext*, bool hooks) = nullptr;
	void (*end)() = nullptr;            // safe to call though the start failed or never was
	const char* missing = nullptr;      // logged when the start says no; a service that says so itself has none
	Traits traits = 0;
};
// For what is started and keeps nothing that outlives it: said, not forgotten.
inline void HoldsNothing() {}

// A service's own functions as a row takes them, whichever of these they ask for.
inline void Call(void (*tick)(), Update&) { tick(); }
inline void Call(void (*tick)(const D2RL::PluginContext*), Update& update) { tick(update.context); }
inline void Call(void (*tick)(const D2RL::PluginContext*, bool), Update& update) { tick(update.context, update.uiOwnsSpeech); }
inline void Call(void (*tick)(const D2RL::PluginContext*, uint64_t), Update& update) { tick(update.context, update.now); }
template<auto Function> void Tick(Update& update) { Call(Function, update); }

inline bool Call(bool (*start)(const D2RL::PluginContext*), const D2RL::PluginContext* context, bool) { return start(context); }
inline bool Call(bool (*start)(const D2RL::PluginContext*, bool), const D2RL::PluginContext* context, bool hooks) { return start(context, hooks); }
inline bool Call(void (*start)(const D2RL::PluginContext*), const D2RL::PluginContext* context, bool) { start(context); return true; }
inline bool Call(void (*start)(const D2RL::PluginContext*, bool), const D2RL::PluginContext* context, bool hooks) { start(context, hooks); return true; }
template<auto Function> bool Start(const D2RL::PluginContext* context, bool hooks) { return Call(Function, context, hooks); }

// ---- the checks ----

inline constexpr size_t Nowhere = static_cast<size_t>(-1);
constexpr std::string_view NameOf(const char* name) { return name; }
constexpr std::string_view NameOf(const Row& row) { return row.name; }
// The place of a name in a table or in the order of starting.
template<class T, size_t N>
constexpr size_t Find(const T (&list)[N], std::string_view name) {
	for (size_t i = 0; i < N; ++i) if (NameOf(list[i]) == name) return i;
	return Nowhere;
}
template<class T, size_t N>
constexpr bool Unique(const T (&list)[N]) {
	for (size_t i = 0; i < N; ++i) if (NameOf(list[i]).empty() || Find(list, NameOf(list[i])) != i) return false;
	return true;
}
// Both are there, and `first` comes before each of `then`.
template<class T, size_t N, class... Names>
constexpr bool Before(const T (&list)[N], std::string_view first, Names... then) {
	const size_t place = Find(list, first);
	return place != Nowhere && ((Find(list, then) != Nowhere && place < Find(list, then)) && ...);
}
// Nothing is started that is not ended.
template<size_t N>
constexpr bool EveryStartEnds(const Row (&rows)[N]) {
	for (const Row& row : rows) if (row.start && !row.end) return false;
	return true;
}
// The order of starting names every row that is started or ended, once, and no other.
template<size_t N, size_t M>
constexpr bool Complete(const Row (&rows)[N], const char* const (&order)[M]) {
	if (!Unique(rows) || !Unique(order)) return false;
	size_t held = 0;
	for (const Row& row : rows) if (row.start || row.end) ++held;
	for (const char* name : order) {
		const size_t place = Find(rows, name);
		if (place == Nowhere || (!rows[place].start && !rows[place].end)) return false;
	}
	return held == M;
}
template<size_t N>
constexpr size_t Ticking(const Row (&rows)[N]) {
	size_t count = 0;
	for (const Row& row : rows) if (row.tick) ++count;
	return count;
}

// ---- the runs ----

// Up the order from `count`. What one throws keeps none of the others from being ended.
template<size_t N, size_t M>
void End(const Row (&rows)[N], const char* const (&order)[M], size_t count = M) noexcept {
	while (count-- > 0) {
		const Row& row = rows[Find(rows, order[count])];
		if (!row.end) continue;
		try { row.end(); } catch (...) { /* the others still have to end */ }
	}
}

// Down the order. `tell` hears of each row that did not start, one that threw among them. False when that is a
// vital one: then what was started has been ended again.
template<size_t N, size_t M, class Tell>
bool Begin(const Row (&rows)[N], const char* const (&order)[M], const D2RL::PluginContext* context, bool hooks, Tell&& tell) noexcept {
	for (size_t i = 0; i < M; ++i) {
		const Row& row = rows[Find(rows, order[i])];
		if (!row.start || ((row.traits & Hooks) && !hooks)) continue;
		bool started = false, threw = false;
		try { started = row.start(context, hooks); } catch (...) { threw = true; }
		if (started) continue;
		tell(row, threw);
		if (!(row.traits & Vital)) continue;
		End(rows, order, i + 1);
		return false;
	}
	return true;
}

// Down the table; `after` follows each row. An exception ends the update: the pump tries again later.
template<size_t N, class After>
void RunUpdate(const Row (&rows)[N], Update& update, After&& after) {
	for (const Row& row : rows) {
		if (!row.tick) continue;
		row.tick(update);
		after(row);
	}
}
}
