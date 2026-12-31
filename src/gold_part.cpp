#include "gold_part.h"

#include "async_log.h"
#include "box_typing.h"
#include "control_phrase.h"
#include "menu_keys.h"
#include "menu_model.h"
#include "native_memory.h"
#include "native_ui.h"
#include "native_widgets.h"
#include "screen_reader.h"
#include "speech_strings.h"

#include <windows.h>

#include <algorithm>
#include <numeric>
#include <string>

namespace D2RAccess::GoldPart {
namespace {
struct Stepped { uintptr_t box = 0; std::string before; uint64_t until = 0; };
Stepped g_stepped;

uintptr_t Box() {
	for (const auto& entry : MenuModel::Entries())
		if (entry.name == Amount && NativeWidgets::ReadName(entry.panel) == Panel) return entry.widget;
	return 0;
}
std::string TextOf(uintptr_t box) {
	const NativeMemory::ReadScope scope;
	return NativeUi::InputText(box);
}
bool IsAmount(const MenuPart::At& at) { return at.controls[static_cast<size_t>(at.stop.control)].name == Amount; }
}

MenuPart::Layout Read(MenuPart::Controls controls, const MenuPart::Hand&) {
	constexpr std::string_view Order[] = {Amount, Accept, Back};
	const auto ids = MenuPart::Ids(controls);
	std::vector<size_t> all(controls.size());
	std::iota(all.begin(), all.end(), size_t{0});
	MenuPart::List list{.id = MenuPart::IdOf(Panel)};
	for (const size_t i : MenuPart::Ordered(controls, all, Order)) list.stops.push_back({.id = ids[i], .control = static_cast<int>(i)});
	MenuPart::Layout layout{.values = true};
	layout.lists.push_back(std::move(list));
	return layout;
}

// The dialog's title has said what the amount is for.
std::string Line(const MenuPart::At& at) {
	const uintptr_t box = IsAmount(at) ? Box() : 0;
	const std::string amount = box ? TextOf(box) : std::string{};
	return amount.empty() ? std::string{} : ControlPhrase::Say({.role = Strings::Current().roleTextField, .value = amount});
}

std::string Typed() {
	const uintptr_t box = Box();
	return box ? TextOf(box) : std::string{};
}

bool Step(const MenuPart::At& at, bool up, const MenuPart::Press& press) {
	const uintptr_t box = IsAmount(at) ? Box() : 0;
	if (!box) return false;
	g_stepped = {box, TextOf(box), press.now + BoxTyping::AnswerMs};
	if (!MenuKeys::GiveArrow(up)) AsyncLog::WarnF(press.context, "[gold] the key for the amount could not be given to the game: error %lu", GetLastError());
	return true;
}

void Tick(const D2RL::PluginContext* context) {
	if (!g_stepped.box) return;
	if (Box() != g_stepped.box) { g_stepped = {}; return; }
	const std::string text = TextOf(g_stepped.box);
	if (text == g_stepped.before) {
		if (GetTickCount64() < g_stepped.until) return;
		AsyncLog::InfoF(context, "[gold] the amount stays at \"%s\"", text.c_str());
		ScreenReader::Speak(text, true);
	} // one that changed is said by TextField
	g_stepped = {};
}
bool Owes() { return g_stepped.box && GetTickCount64() < g_stepped.until; }
}
