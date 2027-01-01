#include "hire_news_service.h"

#include "async_log.h"
#include "game_session.h"
#include "hire_news.h"
#include "native_ground_items.h"
#include "native_status.h"
#include "native_ui.h"
#include "native_widgets.h"
#include "panel_state.h"
#include "phrase.h"
#include "screen_reader.h"
#include "speech_strings.h"
#include "ui_text.h"

#include <windows.h>
#include <algorithm>
#include <string>

namespace D2RAccess::HireNews {
namespace {
constexpr std::string_view List = "HireMenuPanel", Talk = "NpcDialogPanel";

Wait g_wait;
std::string g_kept; // the townsperson's line that waits
bool g_keptInterrupts = false;

bool Open(std::string_view panel) {
	const auto& open = PanelState::OpenPanels();
	return std::ranges::find(open, panel) != open.end();
}

Facts Read() {
	Facts facts;
	const int carried = NativeGroundItems::PlayerGold(), stashed = NativeGroundItems::PlayerStashGold();
	if (carried >= 0 && stashed >= 0) facts.gold = carried + stashed;
	const auto mercenary = NativeStatus::MercenaryLife();
	if (mercenary && mercenary->lifePercent != 0) facts.mercenary = mercenary->id;
	return facts;
}

std::string Text(uintptr_t row, const char* name) {
	const uintptr_t box = NativeWidgets::FindChild(row, name);
	return box ? UiText::Clean(NativeWidgets::ReadText(box)) : std::string{};
}

// The number a row draws as its cost, whatever separates its thousands.
std::optional<int> Number(const std::string& text) {
	int number = 0;
	bool any = false;
	for (const char c : text)
		if (c >= '0' && c <= '9' && number < 100000000) number = number * 10 + (c - '0'), any = true;
	return any ? std::optional<int>(number) : std::nullopt;
}

std::string Words(const Hired& hired) {
	const auto& strings = Strings::Current();
	std::string words = strings.hired;
	const auto add = [&](const std::string& more) { if (!more.empty()) words += strings.listSeparator + more; };
	add(hired.name);
	if (hired.price) add(Phrase::Formatted(strings.goldCarried, std::to_string(*hired.price)));
	return words;
}

// The line that was kept, once nothing is waited for any more.
void Release(bool behind) {
	if (g_kept.empty()) return;
	ScreenReader::Speak(g_kept, g_keptInterrupts && !behind);
	g_kept.clear();
}
}

void Chosen(const D2RL::PluginContext* context) {
	g_wait.Drop();
	const auto focus = NativeUi::CurrentFocus();
	if (!focus.widget || NativeWidgets::ReadName(focus.panel) != List) {
		AsyncLog::Warn(context, "[hire] a row was chosen and none is in focus: what comes of it is not told");
		return;
	}
	Hired row{.name = Text(focus.widget, "HireName"), .price = Number(Text(focus.widget, "HireCost"))};
	const auto facts = Read();
	AsyncLog::InfoF(context, "[hire] chosen \"%s\" for %d, with %d gold and mercenary %u", row.name.c_str(), row.price.value_or(-1),
		facts.gold, facts.mercenary.value_or(0));
	g_wait.Chose(std::move(row), facts);
}

void Listed() { g_wait.Drop(); }

void Tick(const D2RL::PluginContext* context) {
	if (!GameSession::Now().ready) { Reset(); return; }
	if (g_wait.Pending()) {
		const bool listed = Open(List);
		if (const auto hired = g_wait.Update(Read(), listed, listed || Open(Talk), GetTickCount64())) {
			const auto words = Words(*hired);
			AsyncLog::InfoF(context, "[hire] \"%s\"", words.c_str());
			ScreenReader::Urge(words);
			Release(true);
		}
	}
	if (!Holds()) Release(false);
}

bool Holds() { return g_wait.Holds(Open(List), GetTickCount64()); }

bool Keep(std::string_view line, bool interrupt) {
	if (!Holds()) return false;
	g_kept = line;
	g_keptInterrupts = interrupt;
	return true;
}

void Reset() {
	g_wait.Drop();
	g_kept.clear();
}
}
