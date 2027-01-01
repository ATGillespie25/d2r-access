#include "native_tooltips.h"
#include "feature_report.h"
#include "native_memory.h"
#include "native_ui.h"
#include "native_widgets.h"
#include "test_mode.h"
#include "update_count.h"

#include <windows.h>
#include <atomic>
#include <mutex>
#include <optional>

namespace D2RAccess::NativeTooltips {
namespace {
// D2R 3.3.93787: TooltipsPanel::Draw (0x880550) draws 0x2E8-byte
// records, then destroys their strings and clears the count every frame.
// The primary record is always index zero; comparisons and button glyphs
// follow it. See docs/native-tooltips.md for live stash verification, widget_layout.h for the code.
constexpr uintptr_t DrawTooltipRva = 0x8DA7E0;
constexpr uint8_t DrawTooltipBytes[] = {
	0x40, 0x56, 0x48, 0x81, 0xEC, 0x10, 0x01, 0x00, 0x00,
	0x48, 0x8B, 0x05, 0xD8, 0x0A, 0x0F, 0x02,
};
constexpr size_t RecordsOffset = 0x168, FooterOffset = 0x28, RecordStride = 0x2E8;
constexpr uint64_t MaxRecords = 32; // corruption guard
constexpr uint64_t CaptureMs = 40;
// Policy. A tooltip that is up is drawn in every update, and one of those can be longer than the time.
constexpr uint64_t ExpiryMs = 180, ExpiryUpdates = 2;
constexpr uint64_t ReshownMs = 1000; // policy: a longer gap is another showing of the tooltip
std::atomic<uint64_t> g_longestGap{0};
std::atomic<uintptr_t> g_panel{0};
std::mutex g_mutex;
Snapshot g_latest;
uint64_t g_lastCopy = 0, g_seenUpdate = 0;
std::atomic<bool> g_away{false}, g_madeBefore{false};
std::atomic<unsigned> g_drawn{0};
std::string g_drawnText; // under g_mutex; test mode only
void* g_original = nullptr;
bool g_installed = false;

void NoteDrawn(uintptr_t tooltip) {
	std::string body;
	if (!NativeMemory::ReadEngineString(tooltip, body)) return;
	std::lock_guard lock(g_mutex);
	if (body == g_drawnText) return;
	g_drawnText = std::move(body);
	++g_drawn;
}

void DrawTooltip(uintptr_t tooltip) {
	Capture(tooltip);
	if (g_original) reinterpret_cast<void(*)(uintptr_t)>(g_original)(tooltip);
}
}

bool Initialize(const D2RL::PluginContext* context) {
	g_installed = false;
	if (!context || !NativeWidgets::Verified(NativeWidgets::Part::Tooltips)) return false;
	const bool installed = context->InstallInlineHook(DrawTooltipRva, DrawTooltipBytes,
		static_cast<uint32_t>(sizeof(DrawTooltipBytes)), reinterpret_cast<void*>(&DrawTooltip), &g_original);
	if (installed) context->LogInfo("[tooltip] Verified native tooltip draw hook installed.");
	else {
		FeatureReport::Note("tooltip");
		context->LogWarn("[tooltip] Native tooltip hook unavailable; tooltips are not read.");
	}
	g_installed = installed;
	return installed;
}

bool Available() { return g_installed; }

void Track(uintptr_t panel) {
	if (g_panel.exchange(panel) != panel) {
		std::lock_guard lock(g_mutex);
		g_latest = {};
		g_lastCopy = 0;
	}
}

void Reset() { Track(0); }

namespace {
struct Records { uintptr_t data = 0; uint64_t count = 0; };
std::optional<Records> Made() {
	Records records;
	const uintptr_t panel = g_panel.load();
	return panel && NativeMemory::Peek(panel + RecordsOffset, records) ? std::optional(records) : std::nullopt;
}

void Drop() {
	std::lock_guard lock(g_mutex);
	g_latest = {};
	g_lastCopy = 0;
}
}

void Landed() {
	const auto made = Made();
	g_madeBefore = made && made->count;
	g_away = false;
	Drop();
}

void Away() {
	g_away = true;
	Drop();
}

bool Elsewhere() { return g_away.load(); }

void Capture(uintptr_t tooltip) noexcept {
	try {
		const uintptr_t panel = g_panel.load();
		const auto made = tooltip ? Made() : std::nullopt;
		if (!made || !made->count || made->count > MaxRecords || made->data != tooltip) return;
		const Records records = *made;
		const uint64_t now = GetTickCount64();
		if (TestMode::On()) NoteDrawn(tooltip);
		if (g_madeBefore.exchange(false) || g_away.load()) return;
		const NativeMemory::ReadScope readScope;
		const auto focus = NativeUi::CurrentFocus();
		const auto selection = NativeUi::FocusSelection(focus.widget);
		std::lock_guard lock(g_mutex);
		if (g_panel.load() != panel) return;
		const bool samePlace = g_latest.panel == focus.panel && g_latest.widget == focus.widget && g_latest.selection == selection;
		if (samePlace && g_latest.seenAt && now - g_latest.seenAt < ReshownMs && now - g_latest.seenAt > g_longestGap.load())
			g_longestGap = now - g_latest.seenAt;
		if (g_lastCopy && now - g_lastCopy < CaptureMs && samePlace) {
			g_latest.seenAt = now;
			g_seenUpdate = UpdateCount::Now();
			return;
		}
		Snapshot next;
		if (!NativeMemory::ReadEngineString(tooltip, next.body)) return;
		(void)NativeMemory::ReadEngineString(tooltip + FooterOffset, next.footer);
		for (uint64_t index = 1; index < records.count; ++index) {
			std::string extra;
			if (NativeMemory::ReadEngineString(tooltip + index * RecordStride, extra) && !extra.empty())
				next.extras.push_back(std::move(extra));
		}
		next.panel = focus.panel;
		next.widget = focus.widget;
		next.selection = selection;
		next.seenAt = now;
		g_latest = std::move(next);
		g_seenUpdate = UpdateCount::Now();
		g_lastCopy = now;
	} catch (...) { /* An accessibility copy must never prevent stock drawing. */ }
}

unsigned Drawn() { return g_drawn.load(); }

uint64_t LongestGapMs() { return g_longestGap.load(); }

Snapshot Latest(uint64_t now) {
	std::lock_guard lock(g_mutex);
	if (!g_panel.load() || !g_latest.seenAt || now < g_latest.seenAt
		|| UpdateCount::Passed({g_latest.seenAt, g_seenUpdate}, now, ExpiryMs + 1, ExpiryUpdates)) return {};
	return g_latest;
}
}
