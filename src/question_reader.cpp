#include "question_reader.h"

#include "async_log.h"
#include "control_hints.h"
#include "delete_countdown.h"
#include "dialog_answer.h"
#include "native_ui.h"
#include "native_widgets.h"
#include "panel_readers.h"
#include "panel_state.h"
#include "panel_text.h"
#include "screen_reader.h"
#include "speech_strings.h"

#include <windows.h>

#include <algorithm>
#include <string>
#include <utility>

namespace D2RAccess::QuestionReader {
namespace {
// Guess: with the pad on a button that button is named first, and the question and the buttons' hint follow it.
constexpr uint64_t FocusedDelayMs = 120;
constexpr std::string_view ConfirmationPanel = "ConfirmationModal"; // Confirm and Dismiss; DismissableModal has Dismiss only
const std::string PromptPath[] = {"Frame", "Prompt"}; // ConfirmationModalHD.json

struct Asked { std::string panel; uint64_t opened = 0; bool said = false, hinted = false; std::string text; };
Asked g_asked;

// Says the question, or answers false while there is none to say yet.
bool Say(const D2RL::PluginContext* context, uint64_t now, bool keyMenu) {
	const auto& panel = g_asked.panel;
	const uint64_t since = now - g_asked.opened;
	const bool focused = NativeUi::GameFocus().widget != 0;
	if (focused && since < FocusedDelayMs) return false;
	const uint64_t limit = NativeWidgets::SupportsTree() ? LimitMs : FocusedDelayMs;
	std::string text, legends;
	bool words = false;
	if (focused) {
		text = NativeWidgets::TextAt(panel, PromptPath);
		words = !text.empty();
	} else if (const uintptr_t tree = NativeWidgets::FindPanel(panel)) {
		auto read = PanelText::Whole(context, panel, NativeUi::Snapshot(tree, 0), !keyMenu);
		text = std::move(read.phrase);
		legends = std::move(read.legends);
		words = read.text;
	}
	if (!words && since < limit) return false;
	if (!words) AsyncLog::WarnF(context, "[modal] %s showed no question in %llu ms", panel.c_str(), static_cast<unsigned long long>(since));
	if (text.empty()) text = PanelText::Words(panel);
	AsyncLog::InfoF(context, "[modal] %s asks after %llu ms: \"%s\"", panel.c_str(), static_cast<unsigned long long>(since), text.c_str());
	g_asked.text = text;
	// It has no title before it, so it is what cuts in, and the first answer waits for it. A button the pad is on was
	// named already, and is not cut off.
	if (focused) {
		ScreenReader::Speak(text, false);
		return true;
	}
	ScreenReader::Urge(text);
	ControlHints::Offer(legends);
	ControlHints::SpeakAfter(context, legends);
	return true;
}
}

void Opened(std::string_view panel) { g_asked = {std::string(panel), GetTickCount64()}; }

void Told(std::string_view panel, std::string text) {
	g_asked = {.panel = std::string(panel), .opened = GetTickCount64(), .said = true, .hinted = true, .text = std::move(text)};
}

void Tick(const D2RL::PluginContext* context, bool keyMenu) {
	if (g_asked.panel.empty()) return;
	const auto& open = PanelState::OpenPanels();
	if (std::ranges::find(open, g_asked.panel) == open.end()) {
		if (!g_asked.said) AsyncLog::InfoF(context, "[modal] %s closed before it asked", g_asked.panel.c_str());
		g_asked = {};
		return;
	}
	const uint64_t now = GetTickCount64();
	if (!g_asked.said && PanelReaders::Of(g_asked.panel).body == PanelReaders::Body::Question) g_asked.said = Say(context, now, keyMenu);
	if (!g_asked.said || g_asked.hinted || now - g_asked.opened < FocusedDelayMs) return;
	g_asked.hinted = true;
	// The buttons are the pad's; deleting tells its own.
	if (keyMenu || g_asked.panel == DeleteCountdown::Panel) return;
	// Which button confirms is a control hint like any other: held for right stick down, and spoken unasked only last,
	// with autodetail and control tooltips on.
	const char* hint = g_asked.panel == ConfirmationPanel ? Strings::Current().modalConfirmHint : Strings::Current().modalDismissHint;
	ControlHints::Offer(hint);
	ControlHints::SpeakAfter(context, hint);
}

bool Said(std::string_view panel) { return g_asked.said && g_asked.panel == panel; }
std::string Text(std::string_view panel) { return Said(panel) ? g_asked.text : std::string{}; }
void Reset() { g_asked = {}; }
bool Owes() { return !g_asked.panel.empty() && !g_asked.said && GetTickCount64() < g_asked.opened + LimitMs; }
}
