#include "focus_probe.h"

#if D2R_ACCESS_LOCAL_BUILD
#include "async_log.h"
#include "native_tooltips.h"
#include "native_ui.h"
#include "native_widgets.h"
#include "widgets.h"

#include <cstdint>
#include <optional>
#include <string>
#include <vector>
#endif

namespace D2RAccess::FocusProbe {
#if D2R_ACCESS_LOCAL_BUILD
namespace {
constexpr unsigned MaxFocusLines = 100; // policy: a few moves of a controller answer the question
constexpr uint64_t GapNewsMs = 10;      // policy: a longer gap is told of when it grows by this much

// A widget by the names the loader can find it by.
struct Place {
	std::string panel;
	std::vector<std::string> path; // outermost first
};

uintptr_t g_widget = 0;
std::optional<Place> g_before;
unsigned g_focusLines = 0;
uint64_t g_gapSaid = 0;

std::optional<Place> PlaceOf(const NativeUi::Focus& focus) {
	Place place{NativeWidgets::ReadName(focus.panel), {}};
	uintptr_t at = focus.widget;
	for (int depth = 0; at && at != focus.panel && depth < 16; ++depth, at = NativeUi::Parent(at))
		place.path.insert(place.path.begin(), NativeWidgets::ReadName(at));
	if (at != focus.panel || place.panel.empty() || place.path.empty()) return std::nullopt;
	return place;
}

// "Panel/Child focused=1", "?" where the loader gives no answer.
std::string Asked(const std::optional<Place>& place) {
	if (!place) return "nothing";
	std::string text = place->panel;
	std::vector<Widgets::Step> steps;
	for (const auto& name : place->path) {
		text += "/" + name;
		steps.push_back({name.c_str()});
	}
	const auto state = Widgets::StateOf(place->panel, steps);
	return text + (!state ? " focused=?" : state->focused ? " focused=1" : " focused=0");
}
}

void Tick(const D2RL::PluginContext* context) {
	if (const auto calls = Widgets::TakeCallSummary())
		AsyncLog::InfoF(context, "[sdk] widget calls so far: %zu, median %.1f ms, maximum %.1f ms", calls->count,
			static_cast<double>(calls->medianUs) / 1000, static_cast<double>(calls->maximumUs) / 1000);
	if (const uint64_t gap = NativeTooltips::LongestGapMs(); gap >= g_gapSaid + GapNewsMs) {
		g_gapSaid = gap;
		AsyncLog::InfoF(context, "[tooltip] longest gap between two draws at one place so far: %llu ms", static_cast<unsigned long long>(gap));
	}
	const NativeUi::Focus focus = NativeUi::GameFocus();
	if (focus.widget == g_widget) return;
	g_widget = focus.widget;
	if (!focus.widget || g_focusLines >= MaxFocusLines || !Widgets::IsAvailable()) return;
	const auto place = PlaceOf(focus);
	if (!place) return;
	++g_focusLines;
	const std::string now = Asked(place), before = Asked(g_before);
	AsyncLog::InfoF(context, "[focus] SDK against the game's focus: now %s; the one before %s", now.c_str(), before.c_str());
	g_before = place;
}
#else
void Tick(const D2RL::PluginContext*) {}
#endif
}
