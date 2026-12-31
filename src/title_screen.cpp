#include "title_screen.h"

#include "async_log.h"
#include "game_window.h"
#include "input_direction.h"
#include "localization.h"
#include "native_ui.h"
#include "native_widgets.h"
#include "news.h"
#include "screen_reader.h"
#include "ui_text.h"

#include <windows.h>

#include <cstdint>
#include <utility>

namespace D2RAccess::TitleScreen {
namespace {
// The title screen shows "Press Any Key to Begin" some time after the panel
// opens, so it is polled for until it appears or the panel changes.
constexpr std::string_view TitlePrompt = "InputPrompt";
constexpr const char* TitleKeyboardKey = "KeyboardTitleScreenPrompt";
constexpr std::string_view ControllerGlyph = "\xEE\x80\x93"; // U+E013, stripped by UiText::Clean
constexpr uint64_t TitlePollMs = 250;
constexpr uint64_t PromptWaitMs = 3000; // policy: the mod's own lines wait this long for the prompt
uint64_t g_opened = 0;
bool g_spoken = false;
uint64_t g_polled = 0;
// Said once, queued behind the title's prompt (the plugin's version).
std::string g_announcement;
// What the mod could not switch on, behind that. A phrase of its own, so that a key pressed over the first leaves it waiting.
std::string g_off;

// A tester: the title took only the keyboard, never the pad. A pad press the
// title has not answered within this long (a few frames) gets a key press in
// its place; one the game did take has changed the panel by then, and nothing
// is sent. docs/native-ui.md#the-title-and-the-pad
constexpr uint64_t TitlePadAnswerMs = 400;
uint64_t g_padPress = 0;
bool g_padHeld = false;

void PassPad(const D2RL::PluginContext* context, uint64_t now) {
	using InputDirection::FaceButton;
	bool held = false;
	for (const auto button : {FaceButton::A, FaceButton::B, FaceButton::X, FaceButton::Y})
		held |= InputDirection::FaceButtonHeld(button);
	if (held && !g_padHeld && !g_padPress) {
		g_padPress = now;
		AsyncLog::InfoF(context, "[modal] title: pad press seen (prompt spoken=%d)", g_spoken ? 1 : 0);
	}
	g_padHeld = held;
	if (!g_padPress || now - g_padPress < TitlePadAnswerMs) return;
	g_padPress = 0;
	if (!GameWindow::InFront()) return;
	INPUT keys[2]{};
	keys[0].type = keys[1].type = INPUT_KEYBOARD;
	keys[0].ki.wVk = keys[1].ki.wVk = VK_SPACE;
	keys[1].ki.dwFlags = KEYEVENTF_KEYUP;
	const UINT sent = GameWindow::Send(2, keys, sizeof(INPUT), "a key for a pad press at the title");
	AsyncLog::InfoF(context, "[modal] the title did not take a pad press in %llu ms: a key sent in its place (%u events)",
		static_cast<unsigned long long>(TitlePadAnswerMs), sent);
}

void Announce(const D2RL::PluginContext* context) {
	if (g_announcement.empty()) return;
	AsyncLog::InfoF(context, "[modal] title: plugin announcement \"%s\"", g_announcement.c_str());
	News::Note(News::Kind::Mod, std::exchange(g_announcement, {}));
	if (!g_off.empty()) News::Note(News::Kind::Mod, std::exchange(g_off, {}));
}

void PollPrompt(const D2RL::PluginContext* context) {
	const uint64_t now = GetTickCount64();
	if (now - g_polled < TitlePollMs) return;
	g_polled = now;
	const uintptr_t panel = NativeWidgets::FindPanel(Panel);
	const uintptr_t prompt = panel ? NativeWidgets::FindChild(panel, TitlePrompt) : 0;
	if (!prompt || !NativeUi::Visible(prompt)) return;
	const std::string raw = NativeWidgets::ReadText(prompt);
	std::string text = UiText::Clean(raw);
	if (text.empty()) return;
	// The controller prompt's button is a glyph the cleaner drops; the keyboard
	// string reads whole.
	if (raw.find(ControllerGlyph) != std::string::npos) {
		if (const std::string whole = UiText::Clean(Localization::Text(TitleKeyboardKey)); !whole.empty()) text = whole;
	}
	g_spoken = true;
	AsyncLog::InfoF(context, "[modal] %s/%s -> \"%s\"", std::string(Panel).c_str(), std::string(TitlePrompt).c_str(), text.c_str());
	ScreenReader::Speak(text, false);
	Announce(context);
}
}

void SetAnnouncement(std::string loaded, std::string off) {
	g_announcement = std::move(loaded);
	g_off = std::move(off);
}

void Opened(const D2RL::PluginContext*) {
	g_spoken = false;
	g_polled = g_padPress = 0;
	g_opened = GetTickCount64();
}

void Tick(const D2RL::PluginContext* context) {
	if (!g_spoken) PollPrompt(context);
	// A prompt that cannot be read must not take the mod's own lines with it.
	if (GetTickCount64() - g_opened >= PromptWaitMs) Announce(context);
	PassPad(context, GetTickCount64());
}

void Left(const D2RL::PluginContext* context, std::string_view now) {
	Announce(context);
	if (g_padPress)
		AsyncLog::InfoF(context, "[modal] title: the game took the pad press in %llu ms (now %.*s)",
			static_cast<unsigned long long>(GetTickCount64() - g_padPress), static_cast<int>(now.size()), now.data());
	g_padPress = 0;
}
bool Owes() { return g_padPress && GetTickCount64() < g_padPress + TitlePadAnswerMs; }
}
