#include "text_field.h"

#include "async_log.h"
#include "close_cause.h"
#include "menu_keys.h"
#include "native_memory.h"
#include "native_pointer.h"
#include "native_text_box.h"
#include "native_ui.h"
#include "native_widgets.h"
#include "screen_reader.h"
#include "speech_strings.h"
#include "text_field_edit.h"
#include "typing_guard.h"

#include <windows.h>

#include <cstdint>
#include <iterator>
#include <optional>
#include <string>
#include <string_view>

namespace D2RAccess::TextField {

namespace {

// The editable archetypes. `ConsoleInput` is the loader's own console, which
// is classified the same way and must not be read back to the player.
constexpr const char* EditableTypes[]  = {"InputTextBoxWidget", "NumericInputTextBoxWidget", "AutocompleteInputTextBoxWidget"};
constexpr const char* IgnoredNames[]   = {"ConsoleInput"};
// The chat box (ChatPanelHD.json), said as it opens and closes: nothing on screen
// takes focus with it (a tester, 2026-10-14: "/players 8" typed blind).
constexpr std::string_view ChatInputBox = "InputBox"; // ChatPanelHD.json

uintptr_t   g_widget   = 0;
bool        g_editable = false;
bool        g_chat     = false;
bool        g_chatShown = false; // the chat panel is visible (a tester, 2026-10-14: Enter said nothing)
bool        g_chatSaid = false;  // "Text chat" said, its closing owed
std::string g_text;
// A password: how many characters it has, and nothing of them.
bool        g_masked   = false;
std::optional<NativeTextBox::Secret> g_secret;
uint32_t    g_changes  = 0;
CaretKeys   g_caret;

bool Matches(const std::string& value, const char* const* list, size_t count) {
	for (size_t at = 0; at < count; ++at) {
		if (value == list[at]) return true;
	}
	return false;
}

std::string Read(uintptr_t widget) {
	const NativeMemory::ReadScope scope;
	return NativeUi::InputText(widget);
}

}

Chat ReadChat() {
	const uintptr_t panel = NativeWidgets::IsAvailable() ? NativeWidgets::FindPanel(ChatPanel) : 0;
	if (!panel || !NativeUi::Visible(panel)) return {};
	const uintptr_t box = NativeWidgets::FindChild(panel, ChatInputBox);
	return {panel, box && NativeUi::Visible(box) ? box : 0};
}

uintptr_t EditedWidget() { return g_editable || g_masked ? g_widget : 0; }
uint32_t Changes() { return g_changes; }

void Reset() {
	g_widget   = 0;
	g_editable = false;
	g_chat     = false;
	g_masked   = false;
	g_secret.reset();
	g_text.clear();
	g_caret.Reset();
}

CaretKey NextKey(CaretKey pressed, bool changed) { return g_caret.Next({pressed, changed, NativeTextBox::CaretOf(g_widget)}, GetTickCount64()); }

// What a key came to in the text, nothing for one that found nothing to take. Of a password only the place: "3/8".
void SayCaret(const D2RL::PluginContext* context, CaretKey key) {
	const auto& strings = Strings::Current();
	const auto caret = NativeTextBox::CaretOf(g_widget);
	AsyncLog::InfoF(context, "[field] a key %s, at %d", key == CaretKey::Takes ? "took nothing" : "moved", caret ? static_cast<int>(*caret) : -1);
	std::string words = strings.textBlank;
	if (key == CaretKey::Moves) {
		if (!caret || (g_masked && !g_secret)) words = strings.unavailable;
		else if (!g_masked) words = At(g_text, *caret);
		else if (g_secret->characters) words = std::to_string(*caret) + "/" + std::to_string(g_secret->characters);
	}
	ScreenReader::Speak(words, true);
}

void SayChatClosed() {
	const char* words = Strings::Current().chatClosed;
	if (CloseCause::ByKey()) ScreenReader::Withhold(words, "window", "told by a key");
	else ScreenReader::Speak(words, false);
}

// The chat panel as it shows and hides, read from the panel itself: when the game
// gives nothing focus with it, the box is found as the panel's own InputBox.
void TrackChatPanel(const D2RL::PluginContext* context, NativeUi::Focus& focus) {
	const Chat chat = ReadChat();
	const bool shown = chat.panel != 0;
	if (shown != g_chatShown) {
		g_chatShown = shown;
		AsyncLog::InfoF(context, "[field] chat panel %s focus=%p", shown ? "shown" : "hidden", reinterpret_cast<void*>(focus.widget));
		if (shown && !g_chatSaid) ScreenReader::Speak(Strings::Current().chatOpened, true);
		if (!shown && g_chatSaid && !g_chat) SayChatClosed();
		g_chatSaid = shown || g_chat;
	}
	// Over the bag the menu's cursor holds the focus read here, and the letters still go into the chat.
	if (chat.box && (!focus.widget || TypingGuard::Active())) focus = {chat.panel, chat.box};
}

void Tick(const D2RL::PluginContext* context) {
	const CaretKey pressed = MenuKeys::TakeCaretKey();
	const CaretKey inText = MenuKeys::Typing() || TypingGuard::Active() ? pressed : CaretKey::None;
	NativeUi::Focus focus = NativeUi::CurrentFocus();
	uintptr_t owner = 0;
	if (const uintptr_t editor = NativePointer::ActiveTextInput(focus.panel)) focus.widget = editor;
	else if (const uintptr_t any = NativePointer::AnyActiveTextInput(owner)) focus = {owner, any};
	TrackChatPanel(context, focus);
	if (focus.widget != g_widget && g_chat) {
		AsyncLog::InfoF(context, "[field] chat closed panel_shown=%d", g_chatShown ? 1 : 0);
		// With the panel still showing, its hiding says so.
		if (!g_chatShown) SayChatClosed();
		g_chatSaid = g_chatShown;
	}
	if (focus.widget == 0) {
		Reset();
		return;
	}

	if (focus.widget != g_widget) {
		g_widget = focus.widget;
		g_caret.Reset();
		g_chat = false;
		const NativeUi::Type type = NativeUi::Classify(focus.widget);
		const std::string    name = NativeWidgets::ReadName(focus.widget);
		g_editable = Matches(type.name, EditableTypes, std::size(EditableTypes))
			&& !Matches(name, IgnoredNames, std::size(IgnoredNames));
		g_text = g_editable ? Read(focus.widget) : std::string {};
		g_masked = NativeTextBox::Masked(focus.widget);
		g_secret = g_masked ? NativeTextBox::SecretOf(focus.widget) : std::nullopt;
		// Arrival is silent: the focus tracker says "<label>, text field,
		// <contents>" as one phrase, so the contents can no longer race it.
		// Logged even when empty and even when not editable: "the box read
		// nothing" and "the box was never recognised" are different faults, and
		// silence cannot tell them apart.
		AsyncLog::InfoF(context, "[field] focus name=\"%s\" type=\"%s\" editable=%d text=\"%s\"",
			name.c_str(), type.name.c_str(), g_editable ? 1 : 0, g_text.c_str());
		if (g_editable && NativeWidgets::ReadName(focus.panel) == ChatPanel) {
			g_chat = true;
			// Said by the panel's own showing when the focus arrived after it.
			if (!g_chatSaid) ScreenReader::Speak(Strings::Current().chatOpened, true);
			g_chatSaid = true;
		}
		return;
	}
	if (g_masked) {
		const auto secret = NativeTextBox::SecretOf(g_widget);
		const bool changed = secret != g_secret;
		if (const auto key = NextKey(inText, changed); key != CaretKey::None) SayCaret(context, key);
		if (!changed) return;
		g_secret = secret;
		++g_changes;
		if (secret) ScreenReader::Speak(CountWords(secret->characters), true);
		return;
	}
	if (!g_editable) return;

	const std::string current = Read(g_widget);
	if (const auto key = NextKey(inText, current != g_text); key != CaretKey::None) SayCaret(context, key);
	if (current == g_text) return;
	++g_changes;

	const Edit edit = Classify(g_text, current);
	if (edit.kind == EditKind::Removed) {
		// Interrupting: what was just deleted matters more than the previous
		// announcement, and a backlog lags behind the cursor.
		AsyncLog::InfoF(context, "[field] removed \"%s\"", edit.text.c_str());
		ScreenReader::Speak(edit.text, true);
	} else if (edit.kind == EditKind::Added) {
		AsyncLog::InfoF(context, "[field] added \"%s\"", edit.text.c_str());
		ScreenReader::Speak(edit.text == " " ? Strings::Current().spaceKey : edit.text, true);
	} else {
		// The box was replaced wholesale: read the result, not the edit.
		AsyncLog::InfoF(context, "[field] now \"%s\"", current.c_str());
		ScreenReader::Speak(current, true);
	}
	g_text = current;
}

}
