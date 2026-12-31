#include "vitals_parts.h"
#include "vitals_service.h"
#include "async_log.h"
#include "corpse_memory.h"
#include "entity_layout.h"
#include "game_session.h"
#include "ground_item_layout.h"
#include "localization.h"
#include "native_entities.h"
#include "native_ground_items.h"
#include "native_memory.h"
#include "native_pets.h"
#include "news.h"
#include "phrase.h"
#include "screen_reader.h"
#include "speech_strings.h"
#include "vitals_text.h"

#include <algorithm>
#include <windows.h>
#include <cstdio>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace D2RAccess::VitalsService {
namespace Party {
namespace {
bool g_partyAlerts = true;
// BACK+RT's party members before the mercenary and the summons (a tester, 2026-10-30).
bool g_partyFirst = true;
std::string_view g_lastMercSource;
uint32_t g_lastMercId = 0;
Vitals::PartyMeter g_party;
uint64_t g_nextParty = 0;
MinionReport::Stepper g_companions;
Vitals::MercenaryMeter g_mercenary;
constexpr uint64_t PartySampleMs = 500;       // the server sends a friend's life in steps, not every blow

MinionReport::Kind PetKind(int type) {
	const auto shown = NativePets::KindOf(type);
	if (!shown || shown->iconType < 0 || shown->iconType > static_cast<int>(MinionReport::IconType::Each)) return {};
	return {static_cast<MinionReport::IconType>(shown->iconType), shown->drawHp, shown->name};
}

std::optional<CollisionWorld::Position> From(std::optional<CollisionWorld::Position> player, std::optional<CollisionWorld::Position> at) {
	if (!at || !player) return std::nullopt;
	return CollisionWorld::Position{at->x - player->x, at->y - player->y};
}

// The friends in the party, whose life the game shows on their portraits.
std::vector<Vitals::PartyMeter::Member> PartyLife() {
	std::vector<Vitals::PartyMeter::Member> party;
	std::vector<CorpseMemory::Owner> roster;
	uint32_t id = 0;
	if (!LocalPlayer(id) || !NativeEntities::ReadRosterCorpses(id, roster)) return party;
	for (const auto& member : roster)
		if (member.partyMember && member.id != id && !member.name.empty()) party.push_back({member.id, member.name, static_cast<int>(member.life)});
	return party;
}

// "Raine, life 23", while they are near enough to help and still that low.
std::string LowLife(uint32_t friendly) {
	std::vector<CorpseMemory::Owner> roster;
	uint32_t id = 0;
	if (!LocalPlayer(id) || !NativeEntities::ReadRosterCorpses(id, roster)) return {};
	const auto self = std::ranges::find(roster, id, &CorpseMemory::Owner::id), member = std::ranges::find(roster, friendly, &CorpseMemory::Owner::id);
	if (member == roster.end() || !member->partyMember || (self != roster.end() && member->level != self->level)) return {};
	const auto life = static_cast<int>(member->life);
	if (life <= 0 || life > Vitals::PartySteps[0]) return {};
	char text[300]{};
	std::snprintf(text, sizeof(text), Strings::Current().minionLife, member->name.c_str(), life);
	return text;
}

void AnnounceParty() {
	for (const auto& member : g_party.Update(PartyLife()))
		if (g_partyAlerts) News::Note({.kind = News::Kind::Party, .words = [id = member.id] { return LowLife(id); }, .about = member.id});
}

// Where each party member stands, or the area it is in, and its life.
std::vector<std::string> PartyMembers(uint32_t id, std::optional<CollisionWorld::Position> here) {
	constexpr uint32_t PlayerUnit = GroundItemLayout::PlayerType;
	std::vector<std::string> entries;
	std::vector<CorpseMemory::Owner> roster;
	if (!NativeEntities::ReadRosterCorpses(id, roster)) return entries;
	const auto& strings = Strings::Current();
	const auto self = std::find_if(roster.begin(), roster.end(), [&](const auto& member) { return member.id == id; });
	for (const auto& member : roster) {
		if (!member.partyMember || member.name.empty()) continue;
		VitalsText::Companion friendly{.name = member.name, .life = static_cast<int>(member.life)};
		if (self != roster.end() && member.level != self->level) friendly.area = NativeEntities::LevelName(member.level);
		else {
			auto at = NativePets::PositionOf(member.id, PlayerUnit);
			if (!at && member.located) at = member.position;
			friendly.offset = From(here, at);
		}
		entries.push_back(VitalsText::Say(friendly, strings));
	}
	return entries;
}

// What BACK+RT steps through (a tester, 2026-10-14): the mercenary, each summon
// entry, each party member, with life and where each stands when known.
std::vector<std::string> Companions() {
	constexpr uint32_t PlayerUnit = GroundItemLayout::PlayerType, MonsterUnit = EntityLayout::MonsterType;
	std::vector<std::string> entries;
	uint32_t id = 0;
	if (!LocalPlayer(id)) return entries;
	const auto& strings = Strings::Current();
	const auto here = NativePets::PositionOf(id, PlayerUnit);
	if (const auto mercenary = StatusSupported() ? NativeStatus::MercenaryLife() : std::nullopt; mercenary && mercenary->lifePercent >= 0) {
		// Its level too, as the full report has it (a tester, 2026-10-14).
		VitalsText::Companion hired{.name = MercenaryName(), .offset = From(here, NativePets::PositionOf(mercenary->id, MonsterUnit)),
			.life = mercenary->lifePercent};
		if (mercenary->level > 0) hired.level = LevelWords(mercenary->level);
		if (hired.name.empty()) {
			hired.name = VitalsText::Percent(strings.mercenaryLife, mercenary->lifePercent);
			hired.life = -1;
		}
		entries.push_back(VitalsText::Say(hired, strings));
	}
	std::vector<uint32_t> ids;
	for (const auto& entry : Summons(id, ids))
		entries.push_back(entry.pet < 0 ? entry.text
			: VitalsText::Say({.name = entry.name, .offset = From(here, NativePets::PositionOf(ids[static_cast<size_t>(entry.pet)], MonsterUnit)),
				.life = entry.life}, strings));
	const auto party = PartyMembers(id, here);
	entries.insert(g_partyFirst ? entries.begin() : entries.end(), party.begin(), party.end());
	return entries;
}
}

// "Level 12", in the game's own words; "" when the label cannot be read.
std::string LevelWords(int level) {
	const auto levelLabel = Localization::Text("strchrlvl");
	return levelLabel.empty() ? std::string{} : levelLabel + " " + std::to_string(level);
}

std::string MercenaryName() { return Localization::Text("MiniPanelHireinv"); }

std::string MercenaryLevel(int level) {
	const auto mercenary = MercenaryName();
	const auto words = LevelWords(level);
	if (mercenary.empty() || words.empty()) return {};
	return mercenary + ". " + words;
}

bool LocalPlayer(uint32_t& id) {
	uintptr_t player = 0, tables = 0;
	return NativeGroundItems::RuntimeRoots(player, tables) && NativeMemory::Peek(player + GroundItemLayout::UnitId, id);
}

// The local player's summons as the party portraits show them, each with the
// pet it names; `ids` holds the pets' unit ids. docs/summons-and-corpses-re.md
std::vector<MinionReport::Entry> Summons(uint32_t player, std::vector<uint32_t>& ids) {
	ids.clear();
	const auto all = NativePets::All();
	if (!all) return {};
	std::vector<MinionReport::Pet> pets;
	for (const auto& pet : *all) if (pet.owner == player && !pet.deadHireling) {
		pets.push_back({pet.classId, pet.type, pet.life});
		ids.push_back(pet.id);
	}
	const auto& strings = Strings::Current();
	return MinionReport::Entries(pets, PetKind, NativePets::ClassName, {strings.minionCount, strings.minionLife, strings.minionNumbered});
}

void StepCompanions(const D2RL::PluginContext* context) {
	const NativeMemory::ReadScope scope;
	const auto entries = Companions();
	const auto state = GameSession::Now();
	const int at = g_companions.Next(entries.size(), state.session, state.level, NativePets::PositionOf(state.player, GroundItemLayout::PlayerType));
	const std::string text = at < 0 ? Strings::Current().noCompanions : entries[static_cast<size_t>(at)];
	AsyncLog::InfoF(context, "[vitals] BACK+RT %d of %zu -> \"%s\"", at + 1, entries.size(), text.c_str());
	ScreenReader::Speak(text, true);
	for (const auto kind : {News::Kind::Mercenary, News::Kind::Party}) News::Told(kind);
}

void WatchMercenary(const D2RL::PluginContext* context) {
	if (!StatusSupported()) return;
	const auto mercenary = NativeStatus::MercenaryLife();
	const std::string_view source = !mercenary ? "unavailable"
		: mercenary->lifePercent < 0 ? "life-unreadable" : "ready";
	const uint32_t id = mercenary ? mercenary->id : 0;
	if (source != g_lastMercSource || id != g_lastMercId) {
		g_lastMercSource = source;
		g_lastMercId = id;
		AsyncLog::InfoF(context, "[vitals] mercenary source=%s id=%u life_percent=%d level=%d",
			source.data(), mercenary ? mercenary->id : 0,
			mercenary ? mercenary->lifePercent : -1, mercenary ? mercenary->level : -1);
	}
	const auto alert = g_mercenary.Update(mercenary ? std::optional<uint32_t>(mercenary->id) : std::nullopt,
		mercenary ? mercenary->lifePercent : -1, mercenary ? mercenary->level : -1);
	const auto& strings = Strings::Current();
	if (alert.life == 0) {
		// Without the game's word for one, the number still tells.
		const auto name = MercenaryName();
		News::Note(News::Kind::Mercenary, name.empty() ? VitalsText::Percent(strings.mercenaryLife, 0) : Phrase::Formatted(strings.targetDead, name));
	} else if (alert.life > 0) {
		News::Note({.kind = News::Kind::Mercenary, .words = [format = strings.mercenaryLife, fell = alert.life] {
			const auto now = NativeStatus::MercenaryLife();
			return VitalsText::Fallen(format, Vitals::MercenarySteps, fell, now ? now->lifePercent : -1);
		}});
	}
	if (alert.level > 0) News::Note(News::Kind::MercenaryLevel, MercenaryLevel(alert.level));
}

void Watch(uint64_t now) {
	if (!StatusSupported() || now < g_nextParty) return;
	g_nextParty = now + PartySampleMs;
	AnnounceParty();
}

void HudGone() {
	g_mercenary.Reset();
	g_lastMercSource = {};
	g_lastMercId = 0;
}

void Reset() {
	HudGone();
	g_party.Reset();
	g_nextParty = 0;
}
}

bool PartyAlerts() { return Party::g_partyAlerts; }
void SetPartyAlerts(bool enabled) { Party::g_partyAlerts = enabled; }
bool PartyFirst() { return Party::g_partyFirst; }
void SetPartyFirst(bool enabled) { Party::g_partyFirst = enabled; }
}
