#include "widget_words.h"

#include "generated/panel_widgets.h"
#include "localization.h"
#include "native_memory.h"
#include "native_ui.h"
#include "native_widgets.h"
#include "panel_state.h"
#include "test_support.h"

#include <string>
#include <vector>

namespace {
std::string caption, tooltip;
}

namespace D2RAccess::NativeMemory {
ReadScope::ReadScope() noexcept {}
ReadScope::~ReadScope() {}
}
namespace D2RAccess::NativeUi {
std::string ButtonCaption(uintptr_t) { return caption; }
std::string DropdownText(uintptr_t) { return {}; }
std::string SelectedTabText(uintptr_t) { return {}; }
std::vector<uintptr_t> Children(uintptr_t) { return {}; }
uintptr_t Parent(uintptr_t) { return 0; }
}
namespace D2RAccess::NativeWidgets { std::string ReadText(uintptr_t) { return tooltip; } }
namespace D2RAccess::Localization { std::string Text(std::string_view key) { return key == "strOk" ? "OK" : std::string{}; } }
namespace D2RAccess::PanelState { std::string TitleOf(std::string_view) { return {}; } }

int main() {
	using namespace D2RAccess;
	const auto button = [](const char* name, const char* key = nullptr) {
		return Generated::WidgetEntry{name, "ButtonWidget", key, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, 0, nullptr, 0};
	};
	caption = "YES";
	Check(WidgetWords::Label(button("Confirm"), 1) == "YES", "the exit question's button is named by the words drawn on it");
	caption = "NO";
	Check(WidgetWords::Label(button("Dismiss"), 1) == "NO", "and so is the other");
	Check(WidgetWords::Label(button("Cancel", "strOk"), 1) == "OK", "a button with words in its layout keeps them");
	caption.clear(); tooltip = "a tooltip";
	Check(WidgetWords::Label(button("CommunityLinkButton"), 1).empty(), "one with nothing drawn on it is called neither by the game's name for it nor by its tooltip");
	Passed();
}
