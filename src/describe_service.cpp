#include "describe_service.h"

#include "native_skill_bar.h"
#include "play_scene.h"
#include "screen_reader.h"
#include "speech_strings.h"
#include "target_service.h"

#include <atomic>

namespace D2RAccess::DescribeService {
namespace {
std::atomic<bool> g_enabled{true};
}

bool Enabled() { return g_enabled; }
void SetEnabled(bool on) { g_enabled = on; }

bool Handle(const Play::Lifecycle&, bool, Play::Command command) {
	const int slot = Play::DescribeSlot(command);
	if (command != Play::Command::Describe && slot < 0) return false;
	if (slot >= 0) ScreenReader::Speak(NativeSkillBar::SkillName(NativeSkillBar::KeyboardSkill(slot).value_or(-1)), true);
	else if (const auto* target = TargetService::Held().Get()) ScreenReader::Speak(Play::NameOf(target->entity), true);
	else ScreenReader::Speak(Strings::Current().targetMissing, true);
	return true;
}
}
