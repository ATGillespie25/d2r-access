#include "focus_indicator.h"

#include "async_log.h"
#include "native_ui.h"
#include "native_widgets.h"
#include "panel_state.h"

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <unordered_map>
#include <unordered_set>
#include <vector>

namespace D2RAccess::FocusIndicator {
namespace {
// Layout facts (game-data/global/ui/Layouts/Controller/FocusManagerHD.json):
// full-screen root, unanchored, one child "FocusIndicator".
constexpr const char*   FocusManagerPanelNames[] = { "FocusManager", "Controller/FocusManager" };
constexpr Widgets::Step FocusManagerRoot {};
constexpr Widgets::Step FocusIndicatorPath[] = { { "FocusIndicator", 0.0f, 0.0f } };

// When a list scrolls, the row now under the indicator came from one row
// away, so only cached rects within this many indicator heights of it are
// refreshed (each refresh is a loader tree walk); a miss refreshes them all.
constexpr int NearbyIndicatorHeights = 3;

const char*                  g_focusManagerName = nullptr;
const Generated::PanelWidgets* g_lastMatchedPanel = nullptr; // checked first: focus usually stays in one panel
std::unordered_map<std::string, std::optional<Widgets::Rect>> g_rectCache; // widget id -> resolved rect (or failure)
std::unordered_set<std::string> g_answered; // places geometry has been logged for

double Coverage(const Widgets::Rect& indicator, const Widgets::Rect& candidate) {
	if (candidate.width <= 0 || candidate.height <= 0) {
		return 0.0;
	}
	const int32_t left   = std::max(indicator.x, candidate.x);
	const int32_t top    = std::max(indicator.y, candidate.y);
	const int32_t right  = std::min(indicator.x + indicator.width, candidate.x + candidate.width);
	const int32_t bottom = std::min(indicator.y + indicator.height, candidate.y + candidate.height);
	if (right <= left || bottom <= top) {
		return 0.0;
	}
	const double overlap = static_cast<double>(right - left) * static_cast<double>(bottom - top);
	return overlap / (static_cast<double>(candidate.width) * static_cast<double>(candidate.height));
}

int64_t Distance(const Widgets::Rect& a, const Widgets::Rect& b) {
	const int64_t dx = (a.x + a.width / 2) - (b.x + b.width / 2);
	const int64_t dy = (a.y + a.height / 2) - (b.y + b.height / 2);
	return dx * dx + dy * dy;
}
}

std::string WidgetId(const Generated::PanelWidgets& catalog, const Generated::WidgetEntry& widget) {
	return std::string(catalog.panel) + "/" + widget.name;
}

std::optional<Widgets::Rect> IndicatorRect() {
	if (g_focusManagerName != nullptr) {
		return Widgets::AbsoluteRect(g_focusManagerName, FocusManagerRoot, FocusIndicatorPath);
	}
	for (const char* name : FocusManagerPanelNames) {
		auto rect = Widgets::AbsoluteRect(name, FocusManagerRoot, FocusIndicatorPath);
		if (rect) {
			g_focusManagerName = name;
			return rect;
		}
	}
	return std::nullopt;
}

const Generated::PanelWidgets* Catalog(std::string_view panel) {
	for (const auto& entry : Generated::PanelCatalog) {
		if (panel == entry.panel) {
			return &entry;
		}
	}
	return nullptr;
}

std::optional<Widgets::Rect> WidgetRect(const Generated::PanelWidgets& catalog, const Generated::WidgetEntry& widget) {
	const std::string id = WidgetId(catalog, widget);
	if (const auto cached = g_rectCache.find(id); cached != g_rectCache.end()) {
		return cached->second;
	}
	std::vector<Widgets::Step> steps;
	steps.reserve(widget.pathLength);
	for (uint32_t i = 0; i < widget.pathLength; ++i) {
		steps.push_back({ widget.path[i].name, widget.path[i].anchorX, widget.path[i].anchorY });
	}
	const Widgets::Step root { nullptr, catalog.rootAnchorX, catalog.rootAnchorY };
	const auto          rect = Widgets::AbsoluteRect(catalog.panel, root, steps);
	g_rectCache[id]          = rect;
	return rect;
}

void RefreshNear(const Widgets::Rect& indicator) {
	const int32_t band    = std::max<int32_t>(indicator.height, 1) * NearbyIndicatorHeights;
	const int32_t centerY = indicator.y + indicator.height / 2;
	for (auto it = g_rectCache.begin(); it != g_rectCache.end();) {
		const auto& rect = it->second;
		if (!rect || std::abs((rect->y + rect->height / 2) - centerY) <= band) {
			it = g_rectCache.erase(it);
		} else {
			++it;
		}
	}
}

std::string Describe(const std::optional<Widgets::Rect>& rect) {
	char text[64] {};
	if (rect) {
		std::snprintf(text, sizeof(text), "%d,%d %dx%d", rect->x, rect->y, rect->width, rect->height);
	} else {
		std::snprintf(text, sizeof(text), "unresolved (%s)", Widgets::LastError());
	}
	return text;
}

Match Resolve(const D2RL::PluginContext* context, const Widgets::Rect& indicator, bool diagnostics) {
	Match best;
	const auto& open = PanelState::OpenPanels();
	std::vector<const Generated::PanelWidgets*> order;
	// An open panel drawing nothing (the emote wheel, all game) cannot be under the highlight.
	const auto drawn = [](const Generated::PanelWidgets* catalog) {
		return !NativeUi::DrawsNothing(NativeWidgets::FindPanel(catalog->panel));
	};
	if (g_lastMatchedPanel != nullptr && std::find(open.begin(), open.end(), g_lastMatchedPanel->panel) != open.end()
		&& drawn(g_lastMatchedPanel)) {
		order.push_back(g_lastMatchedPanel);
	}
	for (auto it = open.rbegin(); it != open.rend(); ++it) {
		const Generated::PanelWidgets* catalog = Catalog(*it);
		if (catalog != nullptr && catalog != g_lastMatchedPanel && drawn(catalog)) {
			order.push_back(catalog);
		}
	}
	for (const Generated::PanelWidgets* catalog : order) {
		uint32_t                      resolved        = 0;
		const Generated::WidgetEntry* nearest         = nullptr;
		Widgets::Rect                 nearestRect {};
		int64_t                       nearestDistance = INT64_MAX;
		char                          firstError[160] {};
		for (uint32_t i = 0; i < catalog->count; ++i) {
			const Generated::WidgetEntry& widget = catalog->widgets[i];
			const auto                    rect   = WidgetRect(*catalog, widget);
			if (!rect) {
				if (firstError[0] == '\0') {
					std::snprintf(firstError, sizeof(firstError), "%s", Widgets::LastError());
				}
				continue;
			}
			++resolved;
			const int64_t distance = Distance(indicator, *rect);
			if (distance < nearestDistance) {
				nearestDistance = distance;
				nearest         = &widget;
				nearestRect     = *rect;
			}
			// A stacked layout (options table) lays out visible rows only:
			// when two siblings end up on the same spot, the earlier one was
			// hidden, so on a tie within a panel the later widget wins.
			const double score = Coverage(indicator, *rect);
			if (score > best.score || (score == best.score && score > 0.0 && best.panel == catalog)) {
				best = { catalog, &widget, score };
			}
		}
		if (diagnostics) {
			D2RAccess::AsyncLog::InfoF(context, "[focus]   %s (root %s, anchor %.1f,%.1f): %u/%u resolved; nearest %s at %d,%d %dx%d; first error: %s", catalog->panel,
				Describe(Widgets::PanelRect(catalog->panel)).c_str(), catalog->rootAnchorX, catalog->rootAnchorY, resolved, catalog->count,
				nearest != nullptr ? nearest->name : "-", nearestRect.x, nearestRect.y, nearestRect.width, nearestRect.height, firstError[0] != '\0' ? firstError : "none");
		}
		if (best.panel == catalog) {
			best.resolved = resolved;
			best.total    = catalog->count;
		}
		if (best.score >= MinimumCoverage) {
			break;
		}
	}
	return best;
}

void Answered(const D2RL::PluginContext* context, std::string_view panel, std::string_view place) {
	if (!g_answered.insert(std::string(panel) + "|" + std::string(place)).second) return;
	const auto focus = NativeUi::CurrentFocus();
	D2RAccess::AsyncLog::InfoF(context, "[focus] geometry answered: panel=\"%.*s\" place=\"%.*s\" (the game's focus: panel \"%s\", widget \"%s\")",
		static_cast<int>(panel.size()), panel.data(), static_cast<int>(place.size()), place.data(),
		NativeWidgets::ReadName(focus.panel).c_str(), NativeWidgets::ReadName(focus.widget).c_str());
}
void Found(const Generated::PanelWidgets* panel) { g_lastMatchedPanel = panel; }
void ForgetRects() { g_rectCache.clear(); }
size_t CachedRects() { return g_rectCache.size(); }
std::optional<Widgets::Rect> ScreenRoot() {
	return Widgets::PanelRect(g_focusManagerName != nullptr ? g_focusManagerName : FocusManagerPanelNames[0]);
}
}
