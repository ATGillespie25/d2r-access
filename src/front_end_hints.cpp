#include "front_end_hints.h"

#include "async_log.h"
#include "character_rows.h"
#include "character_saves.h"
#include "click_words.h"
#include "controller_text.h"
#include "panel_state.h"
#include "screen_reader.h"
#include "speech_strings.h"

#include <windows.h>

#include <algorithm>
#include <atomic>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <iterator>
#include <string_view>

namespace D2RAccess::FrontEndHints {
namespace {
using CharacterRows::CharacterSelectPanelName;

// Screen hints, spoken once per visit. The glyphs are font codes: the index in
// Strings::Table::controllerButtons ("Menu" 5, "Y" 18) added to the first one.
constexpr uint32_t FirstControlGlyph = 0xE000;
constexpr uint32_t MenuGlyph         = FirstControlGlyph + 5;
constexpr uint32_t AGlyph            = FirstControlGlyph + 15;
constexpr uint32_t XGlyph            = FirstControlGlyph + 17;
constexpr uint32_t YGlyph            = FirstControlGlyph + 18;
constexpr const char* CharacterCreatePanelName = "CharacterCreatePanel";
// The list's first row is announced as the panel opens; the hint waits behind it.
// After this long on one character (a tester, 2026-10-15: for players still deciding).
constexpr uint64_t SelectHintDelayMs = 5000;

std::atomic<bool> g_screenHints { true };
std::string       g_hintPanel;
uint64_t          g_selectHintAt = 0; // when the character-select hint falls due, 0 when none
bool              g_nameHintSpoken = false;
bool              g_selectOpen = false;   // the character list is among the open panels
bool              g_selectHintSpoken = false; // since the list last opened
// What may be in front of the list while its hint is due: the link bar and the ribbon open over it.
constexpr std::string_view SelectScreenPanels[] = { "CharacterSelectPanel", "MainMenuLinks", "MainMenuButtonRibbon" };

std::string HintText(const char* format, uint32_t glyph) {
	const std::string_view button = ControllerText::Button(glyph);
	char                   phrase[200] {};
	std::snprintf(phrase, sizeof(phrase), format, std::string(button).c_str());
	return button.empty() ? std::string {} : std::string(phrase);
}
}

std::string SelectControls(bool none) {
	const auto& strings = Strings::Current();
	std::string hint;
	const auto add = [&hint](std::string part) {
		if (part.empty()) return;
		if (!hint.empty()) hint += ". ";
		hint += part;
	};
	if (!none) add(HintText(strings.hintPlayCharacter, AGlyph));
	add(HintText(none ? strings.hintNoCharacters : strings.hintNewCharacter, MenuGlyph));
	if (!none) add(HintText(strings.hintDeleteCharacter, XGlyph));
	return hint;
}

void Tick(const D2RL::PluginContext* context) {
	const std::string active(PanelState::Active());
	if (active != g_hintPanel) {
		g_hintPanel = active;
		if (active != CharacterCreatePanelName) g_nameHintSpoken = false;
	}
	const auto& open = PanelState::OpenPanels();
	const bool selectOpen = std::find(open.begin(), open.end(), CharacterSelectPanelName) != open.end();
	if (selectOpen != g_selectOpen) {
		g_selectOpen = selectOpen;
		g_selectHintSpoken = false;
		g_selectHintAt = selectOpen && CharacterSaves::Load(context).empty() ? GetTickCount64() + SelectHintDelayMs : 0;
	}
	const bool inFront = std::find(std::begin(SelectScreenPanels), std::end(SelectScreenPanels), active) != std::end(SelectScreenPanels);
	if (g_selectHintAt && (!inFront || g_selectHintSpoken)) g_selectHintAt = 0;
	if (g_selectHintAt == 0 || GetTickCount64() < g_selectHintAt) return;
	g_selectHintAt = 0;
	// The screen hints name controller buttons; keyboard mode navigates directly.
	if (!g_screenHints.load() || !selectOpen || ClickWords::Keyboard()) return;
	g_selectHintSpoken = true;
	const bool none = CharacterSaves::Load(context).empty();
	const std::string hint = none ? SelectControls(true) : std::string(Strings::Current().hintMoreControls);
	if (!hint.empty()) {
		D2RAccess::AsyncLog::InfoF(context, "[hint] %s", hint.c_str());
		ScreenReader::Speak(hint, false);
	}
}

void NameFieldHint(const D2RL::PluginContext* context, const char* panel) {
	// The random name is the pad's Y alone; typed on the keyboard it is a letter of the name.
	if (g_nameHintSpoken || !g_screenHints.load() || ClickWords::Keyboard() || std::strcmp(panel, CharacterCreatePanelName) != 0) return;
	g_nameHintSpoken = true;
	if (const std::string hint = HintText(Strings::Current().hintRandomName, YGlyph); !hint.empty()) {
		D2RAccess::AsyncLog::InfoF(context, "[hint] %s", hint.c_str());
		ScreenReader::Speak(hint, false);
	}
}

void CharacterRead() {
	g_selectHintAt = GetTickCount64() + SelectHintDelayMs;
	g_selectHintSpoken = false; // each character the player rests on gets it (a tester, 2026-10-18)
}

bool Enabled() { return g_screenHints.load(); }
void SetEnabled(bool enabled) { g_screenHints.store(enabled); }

void Cancel() {
	g_selectHintAt = 0;
	g_selectHintSpoken = true; // until the next character row re-arms it
}
}
