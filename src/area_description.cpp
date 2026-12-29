#include "area_description.h"

#include "async_log.h"
#include "audio_description.h"
#include "descriptions.h"
#include "keyboard_service.h"
#include "native_entities.h"
#include "quest_service.h"
#include "screen_reader.h"
#include "speech_strings.h"

#include <cstdio>
#include <string>

namespace D2RAccess::AreaDescription {
namespace { int g_revision = 0; }

void Tick(const D2RL::PluginContext* context) {
	const auto state = KeyboardService::State();
	if (state.revision == g_revision) return;
	g_revision = state.revision;
	Descriptions::NoteLevel(state.level);
	AudioDescription::NoteLevel(context, state.level);
}

void Speak(const D2RL::PluginContext* context, int level) {
	const auto name = level > 0 ? NativeEntities::LevelName(static_cast<uint32_t>(level)) : std::string{};
	std::string text = Descriptions::FindArea(level);
	if (text.empty()) {
		char none[300]{};
		std::snprintf(none, sizeof none, Strings::Current().noAreaDescription, name.c_str());
		text = none;
	}
	// While the Tainted Sun runs, Act II lies in darkness; the words written for its sunlit land
	// do not say so (a tester, 2026-11-02).
	const bool eclipsed = QuestService::Eclipsed(level);
	if (eclipsed) {
		const char last = text.empty() ? '.' : text.back();
		text += last == '.' || last == '!' || last == '?' || (last & 0x80) ? " " : ". ";
		text += Strings::Current().questEclipse;
	}
	AsyncLog::InfoF(context, "[descriptions] BACK+up in \"%s\" (level %d)%s", name.c_str(), level, eclipsed ? ", eclipse" : "");
	ScreenReader::Speak(text, true);
}

void Reset() { g_revision = 0; }
}
