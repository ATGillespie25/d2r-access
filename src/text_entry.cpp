#include "text_entry.h"

#include "async_log.h"
#include "box_typing.h"
#include "menu_keys.h"
#include "native_text_box.h"
#include "native_ui.h"
#include "native_widgets.h"
#include "screen_reader.h"
#include "speech_strings.h"
#include "text_field.h"

#include <windows.h>

#include <string>

namespace D2RAccess::TextEntry {
namespace {
BoxTyping::Session g_session;
bool g_hinted = false;       // how a box is left was said once
uintptr_t g_padBox = 0;      // the box a pad has the focus on
bool g_padLeft = false;      // and Enter or Escape gave its keys back to the menu

void Focus(const D2RL::PluginContext* context, uintptr_t box) {
	if (!NativeTextBox::TakeFocus(box)) AsyncLog::WarnF(context, "[text-box] %s could not be selected", NativeWidgets::ReadName(box).c_str());
}

void Say(const D2RL::PluginContext* context, uintptr_t box, BoxTyping::Say say) {
	using BoxTyping::Say;
	const auto& strings = Strings::Current();
	const std::string name = NativeWidgets::ReadName(box);
	const char* words = nullptr;
	switch (say) {
	case Say::Nothing: return;
	case Say::Typing:
		words = g_hinted ? strings.textBoxTyping : strings.textBoxTypingHint;
		g_hinted = true;
		AsyncLog::InfoF(context, "[text-box] typing in %s: the game says it takes keys", name.c_str());
		break;
	case Say::Refused:
	case Say::Stopped: {
		const auto focus = NativeUi::GameFocus();
		words = say == Say::Refused ? strings.textBoxRefused : strings.textBoxStopped;
		AsyncLog::WarnF(context, "[text-box] %s %s: the game's focus is on %s/%s, enabled %d", name.c_str(),
			say == Say::Refused ? "does not take keys" : "lost the keys", NativeWidgets::ReadName(focus.panel).c_str(),
			NativeWidgets::ReadName(focus.widget).c_str(), NativeUi::Enabled(box).value_or(false) ? 1 : 0);
		break;
	}
	case Say::NotTaken:  words = strings.textBoxNotTaken; break;
	case Say::NotPasted: words = strings.textBoxNotPasted; break;
	}
	ScreenReader::Speak(words, true);
}
}

void Begin(const D2RL::PluginContext* context, uint64_t now, uintptr_t box) {
	if (NativeUi::Enabled(box) == false) { ScreenReader::Speak(Strings::Current().unavailable, true); return; }
	if (!NativeTextBox::Available()) {
		AsyncLog::Warn(context, "[text-box] no typing: the game's code for it is not the one known");
		ScreenReader::Speak(Strings::Current().textBoxRefused, true);
		return;
	}
	if (g_session.Begin(box, now).focus) Focus(context, box);
}

void Tick(const D2RL::PluginContext* context, uint64_t now, uintptr_t box, bool cursor) {
	const uint32_t typed = MenuKeys::TakeTyped(), pasted = MenuKeys::TakePasted();
	if (!cursor) {
		g_session.End();
		if (box != g_padBox) g_padLeft = false;
		g_padBox = box;
		return;
	}
	g_padBox = 0;
	const uintptr_t before = g_session.Box();
	if (!before && box && pasted) ScreenReader::Speak(Strings::Current().textBoxEnterFirst, true);
	if (!before) return;
	const bool takes = box == before && NativeTextBox::TakesKeys(box).value_or(false);
	const auto step = g_session.Next({
		.box = box,
		.takesKeys = takes,
		.readable = !NativeTextBox::Masked(box) || NativeTextBox::SecretOf(box),
		.changes = TextField::Changes(),
		.typed = typed,
		.pasted = pasted,
		.now = now,
	});
	if (step.focus) Focus(context, box);
	if (takes && g_session.Typing()) MenuKeys::ReturnHeld();
	Say(context, before, step.say);
	if (!g_session.Box() && step.say == BoxTyping::Say::Nothing) AsyncLog::Info(context, "[text-box] the cursor left the box");
}

bool Leave(const D2RL::PluginContext* context) {
	const unsigned key = MenuKeys::TakeLeaveBox();
	if (!key || !Typing()) return false;
	const bool cursor = g_session.Typing();
	AsyncLog::InfoF(context, "[text-box] left by %s: its keys are the menu's again", key == VK_RETURN ? "Enter" : "Escape");
	if (cursor) g_session.End();
	else g_padLeft = true;
	if (cursor && key == VK_RETURN) return true;
	ScreenReader::Speak(Strings::Current().textBoxLeft, true);
	return false;
}

uintptr_t Box() { return g_session.Typing() ? g_session.Box() : 0; }
bool Typing() { return g_session.Typing() || (g_padBox && !g_padLeft); }

void Reset() {
	g_session.End();
	g_padBox = 0;
	g_padLeft = false;
}
bool Owes() { return g_session.Waits(GetTickCount64()); }
}
