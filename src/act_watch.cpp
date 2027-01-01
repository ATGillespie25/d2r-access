#include "act_watch.h"

#include "async_log.h"
#include "body_state.h"
#include "cast_sign.h"
#include "current_target.h"
#include "game_window.h"
#include "ground_item_service.h"
#include "inventory_cursor.h"
#include "look_cost.h"
#include "native_actions.h"
#include "native_entities.h"
#include "native_ground_items.h"
#include "native_object_use.h"
#include "movement_service.h"
#include "native_status.h"
#include "news.h"
#include "panel_state.h"
#include "phrase.h"
#include "play_scene.h"
#include "play_reach.h"
#include "screen_reader.h"
#include "speech_strings.h"
#include "target_service.h"
#include "teleport_aim.h"
#include "world_label_reader.h"
#include "way_out.h"

#include <D2RLPlugin/item.h>
#include <windows.h>
#include <algorithm>
#include <string>
#include <utility>
#include <vector>

namespace D2RAccess::ActWatch {
namespace {
using ActOutcome::Answer;
using ActOutcome::Kind;
using EntityModel::Entity;

// How often a look is taken for an item or a way out. Such a look reads the items with their names, or the exits of the whole
// level, and what that costs was not measured. Anything else is looked at in every update (docs/answer-times.md#the-cost-of-a-look).
constexpr uint64_t DearLookMs = 100;

const D2RL::PluginContext* g_context = nullptr;
ActOutcome::Watch g_watch;
struct Order {
	Entity entity;
	uint64_t session = 0, nextLook = 0, at = 0; // `at`: when it was given
	int level = 0;
	uint32_t code = 0; // an item's
	int gold = -1;     // the player's, before
	std::optional<int> stacked; // how many of a stacking item the player had
	bool jumped = false;
	CollisionWorld::Position stood; // where the player was as it was given, and doing what
	BodyState::Body stance = BodyState::Body::Unknown;
	CollisionWorld::Position from; // of a hop, and what is said when it moved the player nowhere
	std::string still;
	bool cast = false; // at the thing from afar, not a use of it
	uint64_t taken = 0; // NativeActions::Skills, as the order was given
	bool struck = false;
	CastSign::Mana mana;
	ActOutcome::Sight sight; // as last read
};
Order g_order;
unsigned g_refusals = 0;

bool IsGold(uint32_t code) { return code == D2RL::Items::MakeItemCode("gld"); }
// What goes into a stack or a tome already carried, and is then no item of its own.
bool Merges(uint32_t code) {
	using D2RL::Items::MakeItemCode;
	for (const uint32_t other : {MakeItemCode("tsc"), MakeItemCode("isc"), MakeItemCode("key"), MakeItemCode("aqv"), MakeItemCode("cqv")})
		if (code == other) return true;
	return false;
}
// How many the player carries of what `code` stacks into, a scroll's tome with it.
std::optional<int> Stacked(uint32_t code) {
	using D2RL::Items::MakeItemCode;
	if (!Merges(code)) return std::nullopt;
	const uint32_t tome = code == MakeItemCode("tsc") ? MakeItemCode("tbk") : code == MakeItemCode("isc") ? MakeItemCode("ibk") : code;
	return tome == code ? InventoryCursor::Count(g_context, {code}) : InventoryCursor::Count(g_context, {code, tome});
}
uint32_t CodeOf(const Play::Lifecycle& state, uint32_t id) {
	GroundItems::Snapshot ground;
	if (!NativeGroundItems::ReadLevel(state.player, state.session, ground)) return 0;
	const auto item = std::ranges::find(ground.items, id, &GroundItems::Item::id);
	return item == ground.items.end() ? 0 : item->code;
}
bool Alone(const Play::Lifecycle& state) {
	std::vector<CorpseMemory::Owner> roster;
	return NativeEntities::ReadRosterCorpses(state.player, roster)
		&& std::ranges::none_of(roster, [&](const CorpseMemory::Owner& owner) { return owner.id != state.player; });
}
// Whether the item gone from the ground is the player's now.
bool Ours() {
	const uint32_t id = g_order.entity.id;
	if (InventoryCursor::Find(g_context, id) || InventoryCursor::HeldItemId(g_context).value_or(0) == id) return true;
	if (IsGold(g_order.code)) return g_order.gold >= 0 && NativeGroundItems::PlayerGold() > g_order.gold;
	if (!g_order.stacked) return false;
	const auto now = Stacked(g_order.code);
	return now && *now > *g_order.stacked;
}

std::optional<int> ManaNow() {
	const auto orbs = NativeStatus::PlayerOrbs();
	return orbs ? std::optional(orbs->mana) : std::nullopt;
}
// Any one sign is enough: a wrong "Refused" is worse than none.
bool Struck() {
	const bool fell = g_order.mana.Fell(ManaNow());
	return g_order.struck || NativeActions::Skills().taken != g_order.taken || fell;
}

bool Differs(const Entity& now, const Entity& before) {
	return now.shutDoor != before.shutDoor || now.openedDoor != before.openedDoor || now.secretDoor != before.secretDoor
		|| now.questObject != before.questObject || now.category != before.category || now.name != before.name
		|| now.destinationLevel != before.destinationLevel;
}

void LookAt(const Play::Lifecycle& state, ActOutcome::Sight& sight) {
	const Entity& known = g_order.entity;
	sight.there.reset();
	sight.falls = false;
	if (known.kind == EntityModel::Kind::Item) {
		const auto items = TargetService::Items(state.player, state.session, true);
		if (!items) return;
		sight.there = std::ranges::find(*items, known.id, &Entity::id) != items->end();
		if (*sight.there) return;
		sight.ours = Ours();
		sight.falls = !*sight.ours && NativeGroundItems::LiesOnGround(known.id).value_or(false);
		// A pile is the player's only when the purse says so, where it can be read.
		sight.alone = !(IsGold(g_order.code) && g_order.gold >= 0) && Alone(state);
		return;
	}
	std::vector<Entity> entities;
	const bool exits = known.kind == EntityModel::Kind::Exit;
	if (!NativeEntities::Read(state.player, state.session, entities, {.distantExits = exits, .levelBearings = exits})) return;
	const auto found = std::ranges::find_if(entities, [&](const Entity& entity) { return CurrentTarget::Same(entity, known); });
	sight.there = found != entities.end();
	sight.changed = *sight.there && Differs(*found, known);
	const auto dead = NativeEntities::LastDeadMonsters();
	sight.dead = std::ranges::find(dead, known.id) != dead.end();
}

// What the player really got of a pile they went for: "4 gold", or "Picked up" when its name has just said as much.
void SayGold() {
	const int got = NativeGroundItems::PlayerGold() - g_order.gold;
	if (g_order.gold < 0 || got <= 0) return TargetService::NoteOutcome(g_order.entity, Strings::Current().outcomePickedUp, News::Kind::PickedUp);
	GroundItemService::GoldTold(got);
	News::Note({.kind = News::Kind::PickedUp, .words = [pile = g_order.entity, got] {
		return pile.gold == got && TargetService::JustNamed(pile) ? Phrase::Bare(Strings::Current().outcomePickedUp) : GroundItemService::GoldText(got);
	}, .about = g_order.entity.id});
}

bool Object(const Entity& thing) { return thing.unit == static_cast<uint8_t>(NativeActions::Unit::Object); }

// What the last look showed of a thing that gave no sign of its use, and of an object what the game says of using it.
void LogRefusal(const Play::Lifecycle& state) {
	const auto& body = BodyState::Now();
	const auto& sight = g_order.sight;
	const auto& thing = g_order.entity;
	AsyncLog::InfoF(g_context, "[act] refused id=%u after %llu ms: body=%d at=%.0f,%.0f, %.1f from it now, %.1f as ordered with body=%d, there=%d level=%d",
		thing.id, static_cast<unsigned long long>(sight.now - g_order.at), static_cast<int>(body.body), body.at.x, body.at.y,
		Play::Distance(body.at, thing.position), Play::Distance(g_order.stood, thing.position), static_cast<int>(g_order.stance),
		sight.there ? static_cast<int>(*sight.there) : -1, state.level);
	if (Object(thing)) NativeObjectUse::Note("refused", thing.id);
}
// With a key the use would have taken the lock off.
bool StillLocked() { return Object(g_order.entity) && NativeObjectUse::Locked(g_order.entity.id); }

void Say(Answer answer) {
	const auto& strings = Strings::Current();
	const std::string name = Play::NameOf(g_order.entity);
	const auto said = [&](const char* format) { TargetService::NoteOutcome(g_order.entity, format); };
	switch (answer) {
	case Answer::Used:
		// A shrine's own line says what it gave. It may come after this: then it is the newer outcome (interaction_reader.cpp).
		if (g_order.entity.category == EntityModel::Category::Shrine)
			News::Note({.kind = News::Kind::Outcome, .words = [shrine = g_order.entity, name, at = g_order.at] {
				return WorldLabelReader::GameSaid(name, at) ? std::string{} : TargetService::OutcomeText(shrine, Strings::Current().outcomeUsed);
			}, .about = g_order.entity.id});
		else said(strings.outcomeUsed);
		break;
	case Answer::Refused:
		if (g_order.still.empty()) said(StillLocked() ? strings.outcomeLocked : strings.outcomeRefused);
		else News::Note(News::Kind::Outcome, g_order.still);
		break;
	case Answer::Blocked:  said(strings.walkBlocked); break;
	case Answer::Reached:  said(strings.walkArrived); break;
	case Answer::PickedUp:
		if (IsGold(g_order.code)) SayGold();
		else TargetService::NoteOutcome(g_order.entity, strings.outcomePickedUp, News::Kind::PickedUp);
		break;
	case Answer::Gone:
		// Where the player's own stack can't be counted it may have gone there: only that they got there is sure.
		if (Merges(g_order.code) && !(g_order.stacked && Stacked(g_order.code))) said(strings.walkArrived);
		else said(strings.targetGone);
		break;
	case Answer::TookOver: ScreenReader::Withhold(name, "outcome", "player took over"); break;
	case Answer::Quiet:
	case Answer::Waiting:  break;
	}
}

const char* Word(Answer answer) {
	static constexpr const char* Words[] = {"waiting", "done, and speaks for itself", "used", "picked up", "gone, not known to be the player's",
		"no sign in time", "no other level in time", "no sign it need give", "the player took over"};
	return Words[static_cast<size_t>(answer)];
}
}

void Register(const D2RL::PluginContext* context) { g_context = context; }

void Start(const Play::Lifecycle& state, const Entity& entity, uint64_t now, bool cast, int gold) {
	Cancel("replaced");
	g_order = {};
	g_order.entity = entity;
	g_order.cast = cast;
	g_order.session = state.session;
	g_order.at = now;
	g_order.stood = BodyState::Now().at;
	g_order.stance = BodyState::Now().body;
	g_order.level = state.level;
	if (entity.kind == EntityModel::Kind::Item) {
		// A pile the game has taken already is off the ground, and its code with it.
		g_order.code = entity.gold ? D2RL::Items::MakeItemCode("gld") : CodeOf(state, entity.id);
		g_order.gold = gold >= 0 ? gold : NativeGroundItems::PlayerGold();
		g_order.stacked = Stacked(g_order.code);
	}
	// The blow has just been given, so the last skill order is its own.
	const auto orders = NativeActions::Skills();
	g_order.taken = orders.taken;
	g_order.struck = orders.last;
	g_order.mana.Start(ManaNow());
	g_watch.Start(ActOutcome::KindOf(entity), now);
}

void StartHop(const Play::Lifecycle& state, std::string name, std::string still, CollisionWorld::Position from, uint64_t now) {
	if (OwesHop()) {
		if (Play::Distance(from, g_order.from) < TeleportAim::MinHop) {
			g_order.entity.name = std::move(name);
			g_order.still = std::move(still);
			return;
		}
		g_watch.Cancel(); // that one did move the player
	}
	Cancel("replaced");
	g_order = {};
	g_order.entity.name = std::move(name);
	g_order.still = std::move(still);
	g_order.from = from;
	g_order.session = state.session;
	g_order.at = now;
	g_order.level = state.level;
	g_watch.Start(Kind::Hop, now);
}

void Cancel(const char* reason) noexcept {
	if (g_watch.Owes()) {
		try { ScreenReader::Withhold(Play::NameOf(g_order.entity), "outcome", reason); } catch (...) {}
	}
	g_watch.Cancel();
}

void CancelForWalk(const char* reason) noexcept { if (!OwesHop()) Cancel(reason); }

bool PursuesGold() { return (g_watch.Owes() && IsGold(g_order.code)) || MovementService::HeadsForGold(); }
bool OwesHop() { return g_watch.Owes() && g_watch.What() == Kind::Hop; }
bool Owes() { return g_watch.Owes() && !OwesHop(); }
unsigned Refusals() { return g_refusals; }
bool Owes(const Entity& entity) { return Owes() && CurrentTarget::Same(g_order.entity, entity); }
void Jumped() { g_order.jumped = true; }

void Tick(const Play::Lifecycle& state, bool inPlay, uint64_t now) {
	if (!g_watch.Active()) return;
	if (!state.ready || state.session != g_order.session) { Cancel("game left"); return; }
	if (!inPlay && !GameWindow::InFront()) { Cancel("player took over"); return; }
	auto& sight = g_order.sight;
	sight.now = now;
	sight.level = state.level != g_order.level;
	sight.panel = !inPlay && !PanelState::MoviePlaying();
	sight.jumped = g_order.jumped;
	sight.body = BodyState::Now().body;
	const Kind kind = g_watch.What();
	sight.moved.reset();
	if (const auto& body = BodyState::Now(); kind == Kind::Hop && body.read) sight.moved = Play::Distance(body.at, g_order.from) >= TeleportAim::MinHop;
	const bool counted = NativeActions::Skills().counted, out = (kind == Kind::Strike || g_order.cast) && Struck();
	sight.struck = kind == Kind::Strike && out;
	sight.counted = kind != Kind::Strike || counted;
	const bool looks = kind != Kind::Opens && kind != Kind::Pad && kind != Kind::Border && kind != Kind::Hop;
	const bool dear = g_order.entity.kind == EntityModel::Kind::Item || g_order.entity.kind == EntityModel::Kind::Exit;
	sight.fresh = looks && !sight.level && !sight.panel && (!dear || now >= g_order.nextLook);
	if (sight.fresh) {
		g_order.nextLook = now + DearLookMs;
		const LookCost::Timer timer(LookCost::Part::Outcome);
		LookAt(state, sight);
	}
	const Answer answer = g_watch.Tick(sight);
	if (answer == Answer::Waiting) return;
	AsyncLog::InfoF(g_context, "[act] id=%u kind=%d: %s%s", g_order.entity.id, static_cast<int>(kind), Word(answer),
		sight.falls ? ", thrown back on the ground" : "");
	if (ActOutcome::FreesWay(kind, answer)) WayOut::Forget();
	if (ActOutcome::DoneWith(kind, answer)) TargetService::Finish(g_order.entity, "done with");
	const Answer said = g_order.cast ? ActOutcome::OfCast(answer, out, counted) : answer;
	if (said == Answer::Refused) {
		++g_refusals;
		LogRefusal(state);
	}
	if (said != answer && said == Answer::Quiet) ScreenReader::Withhold(Play::NameOf(g_order.entity), "outcome", "no change");
	Say(said);
}

void Reset() noexcept {
	g_watch.Cancel();
	g_order = {};
}
}
