#include "describe_service.h"

#include "async_log.h"
#include "body_state.h"
#include "describe_words.h"
#include "map_survey_service.h"
#include "native_entities.h"
#include "native_skill_bar.h"
#include "native_status.h"
#include "play_scene.h"
#include "quest_seals.h"
#include "screen_reader.h"
#include "settings_menu.h"
#include "skill_cast_plan.h"
#include "skill_description.h"
#include "skill_key_service.h"
#include "speech_strings.h"
#include "target_service.h"
#include "terrain_service.h"

#include <algorithm>
#include <atomic>

namespace D2RAccess::DescribeService {
namespace {
using EntityModel::Kind;

std::atomic<bool> g_enabled{true};
const D2RL::PluginContext* g_context = nullptr;

void Speak(const std::string& text) {
	AsyncLog::InfoF(g_context, "[describe] %s", text.c_str());
	ScreenReader::Speak(text, true);
}

// A player's life and area, which the party roster has; a life is there for those of our party.
void AddPlayer(const Play::Lifecycle& state, uint32_t id, DescribeWords::Thing& thing) {
	std::vector<CorpseMemory::Owner> roster;
	if (!NativeEntities::ReadRosterCorpses(state.player, roster)) return;
	const auto member = std::ranges::find(roster, id, &CorpseMemory::Owner::id), self = std::ranges::find(roster, state.player, &CorpseMemory::Owner::id);
	if (member == roster.end()) return;
	if (member->partyMember && member->life > 0) thing.life = static_cast<int>(member->life);
	if (self != roster.end() && member->level != self->level) thing.area = NativeEntities::LevelName(member->level);
}

// What the scanner adds to a thing it lists, as where a teleport pad leads.
std::string Detail(const EntityModel::Entity& entity) {
	std::vector<MapSurvey::Landmark> landmarks;
	if (!MapSurveyService::Known(landmarks)) return {};
	const auto listed = std::ranges::find_if(landmarks, [&](const auto& landmark) { return CurrentTarget::Same(entity, landmark.entity); });
	return listed == landmarks.end() ? std::string{} : listed->detail;
}

DescribeWords::Thing Read(const Play::Lifecycle& state, const EntityModel::Entity& entity) {
	DescribeWords::Thing thing{.kind = entity.kind, .name = Play::RankedName(entity)};
	switch (entity.kind) {
	case Kind::Enemy:
		thing.life = NativeStatus::MonsterLife(entity.id);
		thing.boss = entity.enemy.boss;
		thing.nature = entity.enemy.nature;
		thing.traits = entity.enemy.details;
		break;
	case Kind::Player: AddPlayer(state, entity.id, thing); break;
	case Kind::Exit:
		if (!entity.destinationLevel) break;
		thing.unexplored = !TerrainService::Known(static_cast<int>(entity.destinationLevel));
		thing.leads = NativeEntities::LevelName(entity.destinationLevel);
		break;
	case Kind::Npc: thing.quest = entity.npcAlert; break;
	case Kind::Object:
	case Kind::Room: thing.detail = Detail(entity); break;
	case Kind::Item: // its label is all a sighted player has of it before picking it up
	case Kind::Corpse: break;
	}
	if (entity.seal) thing.seals = QuestSeals::LeftText(QuestSeals::Left(state.session), Strings::Current());
	return thing;
}

void Target(const Play::Lifecycle& state) {
	const auto* chosen = TargetService::Held().Get();
	if (!chosen) return Speak(Strings::Current().targetMissing);
	Play::Scene scene;
	if (!Play::Look(state, scene, chosen->entity.kind == Kind::Exit, true)) return Speak(Strings::Current().worldUnread);
	const auto* target = Play::TargetNow(state, scene);
	if (!target) return Speak(Strings::Current().targetMissing);
	// The words and the letting go of one that is lost are everybody's. One merely not placed is a player elsewhere.
	if (target->loss != CurrentTarget::Loss::None) {
		(void)Play::SayAbsent(*target);
		return;
	}
	const auto entity = target->entity;
	Speak(DescribeWords::Say(Read(state, entity), Strings::Current()));
	TargetService::Named(entity);
}

void Skill(int slot) {
	const int skill = NativeSkillBar::KeyboardSkill(slot).value_or(SkillCastPlan::NoSkill);
	if (skill == SkillCastPlan::NoSkill) return SkillKeyService::SayEmpty();
	Speak(DescribeWords::Skill(NativeSkillBar::SkillName(skill), SkillWords::Of(skill), Strings::Current()));
}
}

void Register(const D2RL::PluginContext* context) { g_context = context; }

bool Enabled() { return g_enabled; }
void SetEnabled(bool on) { g_enabled = on; }

bool Handle(const Play::Lifecycle& state, bool inPlay, Play::Command command) {
	const int slot = Play::DescribeSlot(command);
	if (command != Play::Command::Describe && slot < 0) return false;
	const auto& strings = Strings::Current();
	// Out of play it is the settings list over a menu that was asked, or a menu that came up first: nothing further to read.
	if (!inPlay) Speak(strings.detailNone);
	else if (BodyState::Now().body == BodyState::Body::Down) Speak(strings.playerDead);
	else if (!g_enabled) Speak(strings.unavailable);
	else if (slot >= 0) Skill(slot);
	else Target(state);
	return true;
}
}
