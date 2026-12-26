#include "typing_guard.h"

#include "async_log.h"
#include "key_bindings.h"
#include "keyboard_menu.h"
#include "native_skill_navigation.h"
#include "panel_state.h"
#include "text_field.h"

#include <algorithm>
#include <atomic>

namespace D2RAccess::TypingGuard {
namespace {
std::atomic<const D2RL::PluginContext*> g_context{nullptr};
std::atomic<bool> g_typing{false};
std::atomic<bool> g_stopped{false}; // a key was stopped since the player began to type
Signs g_signs;

Signs Read() {
	// MEASURED: Enter opens and closes the panel by name (docs/keyboard-unbuilt.md).
	const auto& open = PanelState::OpenPanels();
	const auto chat = TextField::ReadChat();
	return {std::find(open.begin(), open.end(), TextField::ChatPanel) != open.end(), chat.panel != 0, chat.box != 0,
		NativeSkillNavigation::TextEditing()};
}
}

bool Typing(const Signs& signs) {
	return signs.editing.value_or(false) || (signs.open && signs.shown && signs.box);
}

void Sample(const D2RL::PluginContext* context, bool inPlay) {
	g_context = context;
	// Out of play the menu knows its own boxes; the signs keep their last value, so a menu
	// opened and shut again is not a change to log.
	if (!inPlay) {
		g_typing = false;
		return;
	}
	const Signs signs = Read();
	const bool typing = Typing(signs);
	if (typing && !g_typing) g_stopped = false;
	g_typing = typing;
	if (signs == g_signs) return;
	g_signs = signs;
	AsyncLog::InfoF(context, "[typing] %s: chat open=%d shown=%d box=%d editing=%s", typing ? "the keys are the text's" : "the keys are the mod's",
		signs.open ? 1 : 0, signs.shown ? 1 : 0, signs.box ? 1 : 0, !signs.editing ? "unreadable" : *signs.editing ? "1" : "0");
}

bool Active() { return g_typing.load(); }

bool Takes(D2RL::Input::Modifier modifier) {
	return KeyBindings::Types(modifier) && (g_typing.load() || KeyboardMenu::Typing());
}

void Stopped(const char* key) {
	if (!g_typing.load() || g_stopped.exchange(true)) return;
	if (const auto* context = g_context.load()) AsyncLog::InfoF(context, "[typing] the loader passed on %s; it did nothing", key);
}

void Reset() {
	g_context = nullptr;
	g_typing = false;
	g_stopped = false;
	g_signs = {};
}
}
