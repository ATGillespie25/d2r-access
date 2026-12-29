#pragma once

#include "generated/panel_widgets.h"
#include "widgets.h"

#include <D2RLPlugin/api.h>

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>

// Where the game draws its selection border and which control of the open panels it lies on:
// the geometry of the generated layout catalogue. The way to the focus when the game's own
// focused widget gives none (focus_tracker.h). UI thread.
namespace D2RAccess::FocusIndicator {
// Minimum share of a candidate's area the indicator must cover to count as a match.
inline constexpr double MinimumCoverage = 0.5;

struct Match {
	const Generated::PanelWidgets* panel  = nullptr;
	const Generated::WidgetEntry*  widget = nullptr;
	double                         score  = 0.0;
	// How much of the winning panel could be located at all. A miss with
	// few widgets resolved is a different fault from one with all of them.
	uint32_t                       resolved = 0, total = 0;
};

std::string WidgetId(const Generated::PanelWidgets& catalog, const Generated::WidgetEntry& widget);
// The catalogue of an open panel, nullptr for one it does not hold.
const Generated::PanelWidgets* Catalog(std::string_view panel);

std::optional<Widgets::Rect> IndicatorRect();
// Screen-space rect of a catalog widget, applying the panel root's and each
// step's layout anchor. Resolving walks the widget tree by name through the
// loader on every call, so results are cached until the UI changes.
std::optional<Widgets::Rect> WidgetRect(const Generated::PanelWidgets& catalog, const Generated::WidgetEntry& widget);
// Best-covered focusable widget across the open panels, most recent panel
// first. With `diagnostics`, logs per panel how many candidates resolved, the
// nearest one, and the first resolution error.
Match Resolve(const D2RL::PluginContext* context, const Widgets::Rect& indicator, bool diagnostics);
// The panel the focus was last found in, nullptr to forget it: Resolve looks there first.
void Found(const Generated::PanelWidgets* panel);

// Drops cached rects near the indicator so the next Resolve re-reads them.
void RefreshNear(const Widgets::Rect& indicator);
void ForgetRects();
size_t CachedRects();

// Logs once a session for each place that geometry, not the game's own focus, said where the player is. A
// controller run with none of these lines is what lets the geometry go.
void Answered(const D2RL::PluginContext* context, std::string_view panel, std::string_view place);

// For the log. ScreenRoot is the panel the indicator is drawn in.
std::string Describe(const std::optional<Widgets::Rect>& rect);
std::optional<Widgets::Rect> ScreenRoot();
}
