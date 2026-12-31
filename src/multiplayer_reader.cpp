#include "multiplayer_reader.h"

#include "async_log.h"
#include "multiplayer_lists.h"
#include "multiplayer_status.h"
#include "multiplayer_window.h"
#include "native_memory.h"
#include "native_ui.h"
#include "native_widgets.h"
#include "mod_config.h"
#include "on_demand_reader.h"
#include "screen_reader.h"
#include "ui_text.h"

#include <windows.h>
#include <algorithm>
#include <cctype>
#include <iterator>
#include <string>
#include <string_view>
#include <vector>

namespace D2RAccess::MultiplayerReader {
namespace {
constexpr uint64_t PollMs = 160;
constexpr std::string_view DetailOwner = "multiplayer game "; // and its name
MultiplayerStatus::Reader g_reader;
uint64_t g_lastPoll = 0;
bool g_wasOpen = false;
std::string g_nodes; // the page of extensions last logged
bool g_enabled = true;

uintptr_t Child(uintptr_t parent, std::string_view name) {
	return parent ? NativeWidgets::FindChild(parent, name) : 0;
}

std::string VisibleText(uintptr_t widget) {
	if (!NativeUi::Visible(widget)) return {};
	return UiText::Clean(NativeWidgets::ReadText(widget));
}

bool SensitiveName(std::string_view name) {
	std::string lower(name);
	std::transform(lower.begin(), lower.end(), lower.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
	return lower.find("password") != std::string::npos || lower.find("address") != std::string::npos
		|| lower.find("publicip") != std::string::npos || lower.find("localip") != std::string::npos;
}

uintptr_t Details(uintptr_t panel) {
	const uintptr_t browse = Child(panel, "BrowseContainer");
	return NativeUi::Visible(browse) ? Child(browse, "SelectedGameDetails") : 0;
}

// What is told of the chosen game: its texts by name, and those of the page its tabs have open.
// `nodes` is the page of extensions node by node, for the log: why its headings come twice is not known.
struct Told { std::string name, summary, description, page, nodes; };
Told ReadDetails(uintptr_t details) {
	Told told;
	if (!NativeUi::Visible(details)) return told;
	constexpr std::string_view Extensions = "PluginsContainer", Pages[] = {"GameInfoContainer", "PlayersContainer", Extensions};
	std::vector<std::string> texts;
	bool extensions = false;
	const auto snapshot = NativeUi::Snapshot(details, 0);
	std::vector<bool> inPage(snapshot.nodes.size()), hidden(snapshot.nodes.size());
	for (size_t i = 0; i < snapshot.nodes.size(); ++i) {
		const auto& node = snapshot.nodes[i];
		const bool inside = node.parent >= 0;
		const size_t parent = inside ? static_cast<size_t>(node.parent) : 0;
		inPage[i] = (inside && inPage[parent]) || std::ranges::find(Pages, node.name) != std::end(Pages);
		extensions |= node.name == Extensions;
		hidden[i] = (inside && hidden[parent]) || SensitiveName(node.name);
		if (hidden[i] || node.kind != UiText::Kind::Text) continue;
		const auto text = UiText::Clean(node.text);
		if (text.empty()) continue;
		if (node.name == "SelectedGameEmptyText") return {};
		if (node.name == "SelectedGameName") told.name = text;
		else if (node.name == "SelectedGameSummary") told.summary = MultiplayerLists::Summary(text);
		else if (node.name == "GameDescriptionText") told.description = text;
		if (inPage[i]) texts.push_back(text);
		if (inPage[i] && extensions) told.nodes += (inside ? snapshot.nodes[parent].name + '/' : std::string{}) + node.name + "=\"" + text + "\" ";
	}
	told.page = MultiplayerLists::Page(texts, extensions);
	return told;
}
}

std::string DetailsPage() {
	const NativeMemory::ReadScope scope;
	return ReadDetails(Details(NativeWidgets::FindPanel(MultiplayerWindow::Panel))).page;
}

void Initialize(const D2RL::PluginContext* context) {
	Reset();
	g_enabled = ModConfig::ReadEnabled(context, "[multiplayer]").value_or(true);
}

void Tick(const D2RL::PluginContext* context) {
	if (!g_enabled || !NativeWidgets::SupportsTree()) return;
	const uint64_t now = GetTickCount64();
	if (now - g_lastPoll < PollMs) return;
	g_lastPoll = now;
	const NativeMemory::ReadScope readScope;
	const uintptr_t panel = NativeWidgets::FindPanel(MultiplayerWindow::Panel);
	if (!NativeUi::Visible(panel)) {
		if (g_wasOpen) {
			g_reader.Reset();
			OnDemandReader::OfferDetail(DetailOwner, {});
		}
		g_wasOpen = false;
		return;
	}
	g_wasOpen = true;
	const auto focus = NativeUi::CurrentFocus();
	if (focus.panel && focus.panel != panel) return;
	if (MultiplayerWindow::FrontOf(panel).widget) return;

	MultiplayerStatus::Snapshot snapshot;
	const uintptr_t status = Child(panel, "HostStatusStrip");
	snapshot.hostingLabel = VisibleText(Child(status, "HostingStatusLabel"));
	snapshot.hostingValue = VisibleText(Child(status, "HostingStatusText"));
	const uintptr_t browse = Child(panel, "BrowseContainer");
	const uintptr_t empty = Child(Child(browse, "BrowseLeftColumn"), "BrowseEmptyState");
	snapshot.browseEmpty = VisibleText(empty);
	// The row has said the name and how many play. The rest waits to be asked for: with J, or on the tabs of its details.
	if (auto told = ReadDetails(Details(panel)); !told.name.empty() || !told.summary.empty()) {
		if (told.nodes != g_nodes) {
			g_nodes = told.nodes;
			AsyncLog::InfoF(context, "[multiplayer] extensions: %s", g_nodes.c_str());
		}
		OnDemandReader::OfferDetail(std::string(DetailOwner) + told.name, std::move(told.page));
		snapshot.selectedName = std::move(told.name);
		for (auto* text : {&told.summary, &told.description})
			if (!text->empty()) snapshot.selectedDetails.push_back(std::move(*text));
	} else OnDemandReader::OfferDetail(DetailOwner, {});
	snapshot.onGame = NativeUi::Classify(focus.widget).kind == UiText::Kind::ListItem;
	for (const auto& phrase : g_reader.Update(snapshot, now)) {
		if (phrase.empty()) continue;
		AsyncLog::InfoF(context, "[multiplayer] %s", phrase.c_str());
		ScreenReader::Speak(phrase, false);
	}
}

void Reset() {
	g_reader.Reset();
	g_lastPoll = 0;
	g_wasOpen = false;
	g_nodes.clear();
}

}
