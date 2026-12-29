#include "tab_highlight.h"

#include "native_memory.h"
#include "native_ui.h"
#include "place_speech.h"
#include "screen_reader.h"
#include "tab_reader.h"
#include "test_support.h"

#include <windows.h>

#include <string>
#include <vector>

namespace {
using namespace D2RAccess;
constexpr uintptr_t Strip = 7;
std::vector<std::string> speech;
std::string tab = "Video";
NativeUi::Focus focus{1, Strip};
void Tick(bool owned = false) { TabHighlight::Tick(nullptr, owned); }
}

namespace D2RAccess::NativeMemory {
ReadScope::ReadScope() noexcept {}
ReadScope::~ReadScope() {}
}
namespace D2RAccess::NativeUi {
Focus CurrentFocus() { return focus; }
Type Classify(uintptr_t widget) { return {"TabBarWidget", widget == Strip ? UiText::Kind::Tabs : UiText::Kind::Button, {}}; }
std::string SelectedTabText(uintptr_t) { return tab; }
int SelectedTab(uintptr_t) { return 0; }
}
namespace D2RAccess::TabReader { std::string PageName(int) { return {}; } }
namespace D2RAccess::ScreenReader {
void Speak(std::string_view text, bool) { speech.emplace_back(text); }
}
namespace D2RAccess::AsyncLog { void InfoF(const D2RL::PluginContext*, const char*, ...) noexcept {} }

int main() {
	Tick();
	Check(speech.empty(), "landing on the strip is the focus tracker's to say");
	tab = "Audio"; Tick();
	Check(speech == std::vector<std::string>{"Audio"}, "the highlight moving along it is said");
	Tick();
	Check(speech.size() == 1, "once");
	tab = "Controls"; PlaceSpeech::Shared().Tab("Controls", 1); Tick();
	Check(speech.size() == 1, "a tab the keyboard's cursor has just named is not said again");
	tab = "Gameplay"; Tick();
	Check(speech.size() == 2 && speech.back() == "Gameplay", "the next one is");
	tab = "Video"; Tick(true);
	Check(speech.size() == 2, "in a game the strip is another reader's");
	tab = "Controls"; Tick();
	Check(speech.back() == "Controls", "and that tab too, come back to later");
	speech.resize(2);
	focus = {1, 8}; Tick();
	focus = {1, Strip}; Tick();
	Check(speech.size() == 2, "coming back to the strip is a landing again");
	Passed();
}
