#include "area_description.h"
#include "audio_description.h"
#include "descriptions.h"
#include "keyboard_service.h"
#include "native_entities.h"
#include "quest_service.h"
#include "screen_reader.h"
#include "speech_strings.h"
#include "async_log.h"
#include "test_support.h"

#include <string>
#include <vector>

using namespace D2RAccess;
namespace {
Play::Lifecycle game;
std::vector<int> described, scripted; // the levels the two description parts were told
std::string words;
bool eclipse = false;
std::vector<std::string> speech;
}
namespace D2RAccess::KeyboardService { Play::Lifecycle State() { return game; } }
namespace D2RAccess::Descriptions {
void NoteLevel(int level) { described.push_back(level); }
std::string FindArea(int) { return words; }
}
namespace D2RAccess::AudioDescription { void NoteLevel(const D2RL::PluginContext*, int level) { scripted.push_back(level); } }
namespace D2RAccess::NativeEntities { std::string LevelName(uint32_t) { return "Blood Moor"; } }
namespace D2RAccess::QuestService { bool Eclipsed(int) { return eclipse; } }
namespace D2RAccess::ScreenReader { void Speak(std::string_view text, bool) { speech.emplace_back(text); } }
namespace D2RAccess::AsyncLog { void InfoF(const D2RL::PluginContext*, const char*, ...) noexcept {} }

int main() {
	Strings::Select(Strings::Language::enUS);
	AreaDescription::Tick(nullptr);
	Check(described.empty(), "nothing is noted before a game");
	game.level = 2;
	game.revision = 1;
	AreaDescription::Tick(nullptr);
	AreaDescription::Tick(nullptr);
	Check(described == std::vector<int>{2} && scripted == described, "an area come into is told once to both");
	game.level = 0;
	++game.revision;
	AreaDescription::Tick(nullptr);
	Check(described.back() == 0 && scripted.back() == 0, "and so is leaving");

	words = "A wide moor.";
	AreaDescription::Speak(nullptr, 2);
	Check(speech.back() == "A wide moor.", "the area's words are said on request");
	eclipse = true;
	AreaDescription::Speak(nullptr, 2);
	Check(speech.back() == std::string("A wide moor. ") + Strings::Current().questEclipse, "with the darkness, while it lasts");
	eclipse = false;
	words.clear();
	AreaDescription::Speak(nullptr, 2);
	Check(speech.back().find("Blood Moor") != std::string::npos, "an area without words is named in the answer");
	Passed();
}
