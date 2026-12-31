#include "failure_reader.h"

#include "async_log.h"
#include "failure_notice.h"
#include "game_session.h"
#include "localization.h"
#include "native_ui.h"
#include "native_widgets.h"
#include "panel_state.h"
#include "panel_text.h"
#include "screen_change.h"
#include "screen_reader.h"
#include "speech_strings.h"

#include <windows.h>

#include <algorithm>
#include <functional>
#include <string>

namespace D2RAccess::FailureReader {
namespace {
FailureNotice::Watch g_watch;
bool g_described = false; // what the panel holds was logged

// Everything in the panel, shown or not, for the log: which of it has the words.
void Describe(const D2RL::PluginContext* context, uintptr_t panel) {
	constexpr int Most = 40;
	std::string line;
	int count = 0;
	const std::function<void(uintptr_t, int)> walk = [&](uintptr_t widget, int depth) {
		if (++count > Most) return;
		line += " | " + std::string(static_cast<size_t>(depth), '-') + NativeWidgets::ReadName(widget) + " (" + NativeUi::Classify(widget).name
			+ (NativeUi::ShownItself(widget) ? ") \"" : ", hidden) \"") + NativeWidgets::ReadText(widget) + '"';
		for (const uintptr_t child : NativeUi::Children(widget)) walk(child, depth + 1);
	};
	walk(panel, 0);
	AsyncLog::InfoF(context, "[failure] no words in the panel, %d widgets:%s", count, line.c_str());
}

void Look(const D2RL::PluginContext* context) {
	const uintptr_t panel = g_watch.Looks() ? NativeWidgets::FindPanel(FailureNotice::Panel) : 0;
	if (!panel) return;
	const auto words = PanelText::Whole(context, FailureNotice::Panel, NativeUi::Snapshot(panel, 0), false).phrase;
	if (words.empty() && !g_described && !NativeUi::Children(panel).empty()) {
		g_described = true;
		Describe(context, panel);
	}
	if (const auto say = g_watch.Found(words); !say.empty()) ScreenReader::Urge(say); // before the main menu's name
}
}

void Note(const D2RL::PluginContext* context, std::string_view target, std::string_view command, std::string_view text) {
	if (target == "FrontEndNavigation" && command == ScreenChange::ToGame) g_watch.Asked();
	if (target != "PanelManager") return;
	if (text == FailureNotice::Panel && command.starts_with("Open")) g_watch.Opened(GetTickCount64());
	else Look(context);
}

void Tick(const D2RL::PluginContext* context) {
	if (GameSession::Now().ready) g_watch.Played();
	if (!g_watch.Open()) return;
	const auto& open = PanelState::OpenPanels();
	const bool gone = std::ranges::find(open, FailureNotice::Panel) == open.end();
	if (!gone) Look(context);
	if (g_watch.Owes(GetTickCount64(), gone)) {
		const std::string key(FailureNotice::Key(g_watch.Joined()));
		std::string line = Localization::Text(key);
		AsyncLog::WarnF(context, "[failure] its words could not be read; the game's own line %s: \"%s\"", key.c_str(), line.c_str());
		if (line.empty()) line = Strings::Current().unavailable;
		ScreenReader::Urge(line);
		g_watch.Said(std::move(line));
	}
	if (!gone) return;
	g_watch.Shut();
	g_described = false;
}
bool Owes() { return g_watch.Waits(GetTickCount64()); }
}
