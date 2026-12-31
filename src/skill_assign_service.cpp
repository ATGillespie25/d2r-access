#include "skill_assign_service.h"

#include "async_log.h"
#include "input_actions.h"
#include "key_bindings.h"
#include "menu_cursor_service.h"
#include "native_skill_bar.h"
#include "native_skill_hotkeys.h"
#include "native_skill_icons.h"
#include "native_weapon_set.h"
#include "place_here.h"
#include "play_scene.h"
#include "screen_reader.h"
#include "skill_assign.h"
#include "skill_facts.h"
#include "speech_strings.h"
#include "tutorial.h"

#include <optional>

namespace D2RAccess::SkillAssignService {
namespace {
const D2RL::PluginContext* g_context = nullptr;
SkillAssign::Watch g_watch;
SkillAssign::Request g_request;
bool g_had = false; // the slot held the skill when it was asked for

// Nothing in controller mode, where the game has no keyboard slots to read.
std::optional<SkillAssign::Table> Slots() {
	if (!NativeSkillBar::Ready() || NativeSkillBar::ControllerSkills()) return std::nullopt;
	SkillAssign::Table slots;
	for (int slot = 0; slot < SkillAssign::Slots; ++slot) slots[static_cast<size_t>(slot)] = NativeSkillBar::KeyboardSkill(slot).value_or(SkillAssign::NoSkill);
	return slots;
}

std::string KeyOf(int slot) {
	for (const auto& row : KeyBindings::Rows())
		if (row.command == Play::SkillOf(slot) && !row.inPlace) return InputActions::SpokenKey(g_context, row.key.id);
	return {};
}

std::string Say(int slot, int skill) {
	const auto& strings = Strings::Current();
	return (skill < 0 ? std::string(strings.slotEmpty) : NativeSkillBar::SkillName(skill)) + strings.listSeparator + KeyOf(slot);
}

void Assign(int slot, uint64_t now) {
	const auto& strings = Strings::Current();
	const uintptr_t icon = MenuCursorService::At().widget;
	const auto skill = NativeSkillIcons::InList(icon) ? NativeSkillIcons::Skill(icon) : std::nullopt;
	if (!skill) { ScreenReader::Speak(strings.unavailable, true); return; }
	if (!NativeSkillHotkeys::CanAssign()) { ScreenReader::Speak(strings.actionsUnavailable, true); return; }
	const auto slots = Slots();
	g_had = slots && SkillFacts::Same((*slots)[static_cast<size_t>(slot)], *skill);
	const bool taken = NativeSkillHotkeys::AssignSlot(icon, slot);
	AsyncLog::InfoF(g_context, "[skill-assign] slot=%d skill=%d had=%u taken=%u", slot, *skill, g_had ? 1u : 0u, taken ? 1u : 0u);
	g_request.Ask(slot, *skill, now);
}
}

void Tick(const D2RL::PluginContext* context, bool open, Play::Command command, uint64_t now) {
	g_context = context;
	if (!open) {
		g_watch.Clear();
		g_request.Clear();
		return;
	}
	if (const int slot = Play::AssignSlot(command); slot >= 0) Assign(slot, now);
	const auto slots = Slots();
	std::string said;
	for (const auto& change : g_watch.Look(slots, NativeWeaponSet::SecondSet().value_or(false))) {
		AsyncLog::InfoF(context, "[skill-assign] slot %d: %d instead of %d", change.slot, change.skill, change.before);
		if (change.skill >= 0) Tutorial::Post(Tutorial::Signal::SkillAssigned);
		if (!said.empty()) said += ". ";
		said += Say(change.slot, change.skill);
		if (change.skill >= 0 && change.before >= 0)
			said += ". " + Play::Format(Strings::Current().slotReplaced, NativeSkillBar::SkillName(change.before).c_str());
	}
	const int slot = g_request.Slot(), skill = g_request.Skill();
	switch (g_request.Tick(slots, g_had, now)) {
	case SkillAssign::Request::Answer::Already:
		said = Say(slot, skill);
		Tutorial::Post(Tutorial::Signal::SkillAssigned);
		break;
	case SkillAssign::Request::Answer::Refused:
		AsyncLog::InfoF(context, "[skill-assign] slot %d did not take %d", slot, skill);
		said = Play::Format(Strings::Current().outcomeRefused, NativeSkillBar::SkillName(skill).c_str());
		break;
	case SkillAssign::Request::Answer::Made:
	case SkillAssign::Request::Answer::None: break;
	}
	if (said.empty()) return;
	ScreenReader::Speak(said, true);
	PlaceSpeech::Shared().SpokenFor(PlaceSpeech::Here()); // the skill's own words follow, and would cut it off
}

void Reset() noexcept {
	g_watch.Clear();
	g_request.Clear();
}

std::string KeyFor(int skill) {
	if (!g_context || skill < 0) return {};
	for (int slot = 0; slot < SkillAssign::Slots; ++slot)
		if (SkillFacts::Same(NativeSkillBar::KeyboardSkill(slot).value_or(SkillAssign::NoSkill), skill)) return KeyOf(slot);
	return {};
}
bool Owes() { return g_request.Active(); }
}
