#include "async_log.h"
#include "keyboard_menu.h"
#include "native_pointer.h"
#include "panel_state.h"
#include "test_support.h"
#include "text_field.h"
#include "typing_guard.h"

#include <D2RLPlugin/api.h>

#include <cstdarg>
#include <cstdio>
#include <string>
#include <vector>

namespace {
std::vector<std::string> g_open, g_log;
D2RAccess::TextField::Chat g_chat;
std::optional<bool> g_editing;
bool g_menuTyping = false;
}

namespace D2RAccess {
namespace PanelState { const std::vector<std::string>& OpenPanels() { return g_open; } }
namespace TextField { Chat ReadChat() { return g_chat; } }
namespace NativePointer { std::optional<bool> TextEditing() { return g_editing; } }
namespace KeyboardMenu { bool Typing() { return g_menuTyping; } }
namespace AsyncLog {
void InfoF(const D2RL::PluginContext*, const char* format, ...) noexcept {
	char line[512];
	va_list arguments;
	va_start(arguments, format);
	std::vsnprintf(line, sizeof line, format, arguments);
	va_end(arguments);
	g_log.push_back(line);
}
}
}

using namespace D2RAccess;
using D2RL::Input::Modifier;

int main() {
	D2RL::PluginContext context{};
	const auto sample = [&](bool inPlay = true) { TypingGuard::Sample(&context, inPlay); return TypingGuard::Active(); };

	// All that is unknown is not typing: no sign alone takes the keys away.
	Check(!TypingGuard::Typing({}), "nothing readable is not typing");
	Check(!TypingGuard::Typing({.open = true}) && !TypingGuard::Typing({.shown = true, .box = true})
		&& !TypingGuard::Typing({.open = true, .shown = true}), "chat needs all of its signs");
	Check(!TypingGuard::Typing({.open = true, .editing = false}), "nor do the messages alone hold the keys against the panel");
	Check(TypingGuard::Typing({.open = true, .shown = true, .box = true, .editing = false}), "chat up is typing, whatever the edited box says");
	Check(TypingGuard::Typing({.editing = true}), "a box the game edits is typing");

	Check(!sample() && g_log.empty(), "nothing known is where it starts");
	g_editing = false;
	Check(!sample() && g_log.size() == 1, "the first signs are logged");
	Check(!sample() && g_log.size() == 1, "and not again");
	Check(!TypingGuard::Takes(Modifier::None), "the keys are the mod's");

	// Enter opens the chat.
	g_open = {"ChatPanel"};
	g_chat = {1, 2};
	Check(sample() && g_log.size() == 2, "chat opened: the guard blocks, logged once");
	Check(TypingGuard::Takes(Modifier::None) && TypingGuard::Takes(Modifier::Shift), "a letter alone or with Shift is the text's");
	Check(!TypingGuard::Takes(Modifier::Control) && !TypingGuard::Takes(Modifier::Alt), "one with Ctrl or Alt types nothing");
	TypingGuard::Stopped("keyboard-attack");
	TypingGuard::Stopped("keyboard-cast");
	Check(sample() && g_log.size() == 3 && g_log.back().find("keyboard-attack") != std::string::npos, "the first key stopped is logged, the rest are not");

	// And shuts it: any one sign gone gives the keys back.
	g_chat.box = 0;
	Check(!sample() && !TypingGuard::Takes(Modifier::None) && g_log.size() == 4, "chat shut: the guard releases, though a message was missed");
	TypingGuard::Stopped("keyboard-attack");
	Check(g_log.size() == 4, "nothing is stopped outside a text");
	g_open.clear();
	g_chat = {};
	(void)sample();
	const size_t before = g_log.size();
	g_open = {"ChatPanel"};
	g_chat = {1, 2};
	(void)sample();
	TypingGuard::Stopped("vitals-life");
	Check(g_log.size() == before + 2, "each text logs its own first key");

	// A menu's box is the menu's to know.
	g_open.clear();
	g_chat = {};
	(void)sample();
	const size_t shut = g_log.size();
	g_editing = true;
	Check(!sample(false) && !TypingGuard::Takes(Modifier::None) && g_log.size() == shut, "a menu's box is no chat, and leaves no line");
	g_editing = false;
	// The chat Enter opens over the bag, where every letter was the bag's key too (2026-12-30).
	g_open = {"PlayerInventoryExpansionLayout", "ChatPanel"};
	g_chat = {1, 2};
	Check(sample(false) && TypingGuard::Takes(Modifier::None) && g_log.size() == shut + 1, "chat over a menu takes the letters, logged once");
	Check(sample(false) && g_log.size() == shut + 1, "and not again");
	g_open.pop_back();
	g_chat = {};
	Check(!sample(false) && g_log.size() == shut + 2, "and gives them back");
	g_menuTyping = true;
	Check(TypingGuard::Takes(Modifier::None) && !TypingGuard::Takes(Modifier::Control), "a box in a menu takes the letters too");
	g_menuTyping = false;
	Check(!sample() && !TypingGuard::Takes(Modifier::None), "back in play the keys are the mod's");
	TypingGuard::Reset();
	Check(!TypingGuard::Active(), "a reset lets go");
	Passed();
}
