#include "tutorial_words.h"
#include "tutorial_service.h"

#include "controller_text.h"
#include "entity_cue_audio.h"
#include "ground_items.h"
#include "input_direction.h"
#include "item_audio.h"
#include "localization.h"
#include "native_entities.h"
#include "skill_bar_service.h"
#include "speech_strings.h"

#include <D2RLPlugin/item.h>

#include <array>
#include <cstdint>
#include <functional>
#include <string_view>
#include <utility>

namespace D2RAccess::TutorialService {
namespace {
using Tutorial::Step;
// game-data/global/excel/skills.txt Ids: TownPortal, the pseudo-skill a bar holds, and the
// scroll's and the tome's, which the bar's getter turns it into (docs/skill-bar.md).
constexpr int TownPortalSkill = 359, PortalScrollSkill = 219, PortalTomeSkill = 220;
// The game's own names (item-names.json, ui.json), so Spain's and Mexico's Spanish each read theirs.
constexpr std::string_view PortalTomeKey = "tbk", IdentifyTomeKey = "ibk", GeneralSkillsKey = "GeneralSkills";
// An NPC's menu entry for its shop (ui.json): "Comerciar" in Spain's Spanish, "Negociar" in Mexico's.
constexpr std::string_view TradeKey = "NPCMenuTrade";
// Items of the world's lesson, in the player's item sounds (misc.txt, weapons.txt): gold, a
// minor healing potion, a short sword.
constexpr uint32_t GoldCode = D2RL::Items::MakeItemCode("gld"), PotionCode = D2RL::Items::MakeItemCode("hp1"),
	SwordCode = D2RL::Items::MakeItemCode("ssd");

bool g_pad = false;

bool Pad() { return InputDirection::PadPlayed(); }
const TutorialText::Lines& StepLines(Step step) { return Texts().steps[static_cast<size_t>(step)]; }

std::function<void()> EntityCue(EntityCueAudio::Sound sound) { return [=] { EntityCueAudio::Play(sound, {}); }; }
std::function<void()> PlaceCue(GroundItems::Sound sound) { return [=] { ItemAudio::Preview(sound); }; }
// An item as it sounds in the item sounds chosen when it plays (a tester, 2026-10-21).
std::function<void()> ItemCue(uint32_t code, GroundItems::Base base) {
	return [=] { ItemAudio::Preview(GroundItems::Heard(code, static_cast<uint32_t>(D2RL::Items::Quality::Normal), base)); };
}

template <size_t N>
std::vector<Cue> Named(const char* const (&names)[N], std::array<std::function<void()>, N> sounds) {
	std::vector<Cue> cues;
	for (size_t at = 0; at < N; ++at) cues.push_back({names[at], std::move(sounds[at])});
	return cues;
}
bool HasSounds(Step step) { return step == Step::Sounds || step == Step::LeaveTown; }
}

const TutorialText::Texts& Texts() { return TutorialText::For(Strings::Selected()); }
void TakeDevice() { g_pad = Pad(); }
bool ForPad() { return g_pad; }
std::string PortalButton() { return SkillBarService::ButtonOf({TownPortalSkill, PortalScrollSkill, PortalTomeSkill}); }

std::string RenderFor(bool pad, const TutorialText::Lines& lines) {
	const std::string_view text = pad ? lines.pad : lines.keys;
	TutorialText::Names names{NativeEntities::LevelName(DenOfEvil), NativeEntities::LevelName(BloodMoor),
		NativeEntities::LevelName(ColdPlains), Localization::Text(PortalTomeKey), Localization::Text(IdentifyTomeKey),
		Localization::Text(GeneralSkillsKey), {}, Localization::Text(TradeKey)};
	if (text.find("{portal}") != std::string_view::npos) names.portal = PortalButton();
	return TutorialText::Render(text, Texts(), names,
		[](uint32_t glyph) { return std::string(ControllerText::Button(glyph)); });
}
std::string Render(const TutorialText::Lines& lines) { return RenderFor(Pad(), lines); }
std::string StepWords(Step step) { return RenderFor(g_pad, StepLines(step)); }
std::string StepText(Step step) {
	auto text = StepWords(step);
	if (HasSounds(step)) text += " " + RenderFor(g_pad, WaitForSounds() ? Texts().auditionWait : Texts().auditionAgain);
	return text;
}

std::vector<Cue> SoundsOf(Step step) {
	using E = EntityCueAudio::Sound;
	using G = GroundItems::Sound;
	using B = GroundItems::Base;
	const auto& texts = Texts();
	switch (step) {
	case Step::Sounds:
		return Named(texts.worldCues, std::array<std::function<void()>, TutorialText::WorldCueCount>{EntityCue(E::Npc),
			EntityCue(E::NpcAlert), PlaceCue(G::Stash), PlaceCue(G::Portal), PlaceCue(G::ZoneTransition),
			ItemCue(GoldCode, B::Gold), ItemCue(PotionCode, B::HealthPotion),
			ItemCue(SwordCode, B::Equipment)});
	case Step::LeaveTown:
		return Named(texts.enemyCues, std::array<std::function<void()>, TutorialText::EnemyCueCount>{EntityCue(E::Ordinary),
			EntityCue(E::Ranged), EntityCue(E::Resurrector), EntityCue(E::Important), EntityCue(E::Reach), EntityCue(E::Sight)});
	default: return {};
	}
}
const TutorialText::Lines* TaskAfterSounds(Step step) {
	const auto& texts = Texts();
	return step == Step::Sounds ? &texts.worldTask
		: step == Step::LeaveTown ? &texts.leaveTask : nullptr;
}
}
