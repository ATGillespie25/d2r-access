#include "place_words.h"

#include "menu_parts.h"
#include "native_ui.h"
#include "place_here.h"
#include "speech_strings.h"

namespace D2RAccess::PlaceWords {
using UiText::Kind;

std::string Called(const MenuModel::Entry& entry, const MenuCursor::Place& place) {
	std::string name = MenuModel::Name(entry, place);
	// In a set order an unavailable control keeps its stop.
	if (!name.empty() && MenuParts::Holds() && (NativeUi::Enabled(entry.widget) == false || NativeUi::ButtonDisabled(entry.widget) == true))
		name += std::string(", ") + Strings::Current().unavailable;
	return name;
}

std::string Again(const MenuModel::Entry& entry, const MenuCursor::Place& place) {
	if (auto line = MenuParts::Line(place); !line.empty()) return line;
	// By what is there now: a quest's objective without its name is no answer, and a box can have been emptied.
	if (entry.kind == Kind::QuestButton || entry.kind == Kind::TextInput) return MenuModel::Name(entry, place);
	const auto said = PlaceSpeech::Shared().Words(PlaceSpeech::PlaceOf({0, place.widget}));
	return said.empty() ? MenuModel::Name(entry, place) : std::string(said);
}
}
