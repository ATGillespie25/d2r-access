#include "map_survey_service.h"
#include "map_survey_catalogue.h"
#include "game_session.h"
#include "input_actions.h"
#include "service_keys.h"
#include "input_direction.h"

#include "async_log.h"
#include "current_target.h"
#include "detour_service.h"
#include "entity_cue_service.h"
#include "ground_item_layout.h"
#include "keyboard_menu.h"
#include "kill_notice.h"
#include "list_pass.h"
#include "map_survey.h"
#include "native_pets.h"
#include "native_world.h"
#include "news.h"
#include "play_scene.h"
#include "quest_seals.h"
#include "play_screen.h"
#include "screen_reader.h"
#include "speech_strings.h"
#include "target_service.h"
#include "tutorial_service.h"
#include "typing_guard.h"

#include <D2RLPlugin/input.h>

#include <windows.h>

#include <algorithm>
#include <atomic>
#include <cstdio>
#include <string>
#include <vector>

// The scanner's commands and what it says. What there is to list is the catalogue's (map_survey_catalogue.h).
namespace D2RAccess::MapSurveyService {

namespace {

using Play::Format;
using Play::Lifecycle;

// The registry is fed from the ordinary update, which must stay cheap.
constexpr uint64_t ObserveIntervalMs = 500;
const D2RL::PluginContext* g_context = nullptr;
const D2RL::InputService*  g_input = nullptr;
std::vector<D2RL::Input::ActionHandle> g_actions;
uint64_t                   g_nextObserve = 0;

// The category the scanner pages through. Where it stands in it is the current target.
EntityModel::Category g_category = EntityModel::Category::Unknown;
// The mode the category was chosen in: the other one has another list.
bool g_categoryAssisted = true;
// Where the player last chose from a list. Once that is off the screen, paging starts again at the nearest.
ListPass::Spot        g_spot;

enum class Request : int { None, Repeat, PreviousObject, NextObject, PreviousCategory, NextCategory, ReachFilter };
std::atomic<Request> g_request{ Request::None };
std::atomic<bool>    g_unexploredSpread{ true }; // unexplored areas one per direction in turn
// The reach filter's key is a switch and works out of play too.
std::atomic<bool>    g_reachToggle{ false };

void KeepCategoryToMode() {
	if (g_categoryAssisted == FullAssistance()) return;
	g_categoryAssisted = FullAssistance();
	g_category = EntityModel::Category::Unknown;
}

const char* CategoryName(EntityModel::Category category) {
	const auto& names = Strings::Current().surveyCategories;
	// MapSurvey::Categories only ever yields real categories; the table is
	// indexed by this switch, so a new category appends to the table.
	switch (category) {
	case EntityModel::Category::Exit:         return names[0];
	case EntityModel::Category::Portal:       return names[1];
	case EntityModel::Category::Waypoint:     return names[2];
	case EntityModel::Category::Npc:          return names[3];
	case EntityModel::Category::Stash:        return names[4];
	case EntityModel::Category::Enemy:        return names[5];
	case EntityModel::Category::Treasure:     return names[6];
	case EntityModel::Category::Shrine:       return names[7];
	case EntityModel::Category::Interactable: return names[8];
	case EntityModel::Category::Item:         return names[9];
	case EntityModel::Category::Room:         return names[10];
	case EntityModel::Category::Player:       return names[11];
	case EntityModel::Category::UnexploredRoom: return names[12];
	case EntityModel::Category::Corpse:       return names[13];
	case EntityModel::Category::Quest:        return names[14];
	default:                                  return names[8];
	}
}

std::string Describe(const MapSurvey::Landmark& landmark, bool asked = false) {
	// Nothing here is called out of reach. The grid only covers the collision window
	// the game keeps around the player, so a landmark it cannot route to is
	// almost always one the catalogue can see and the grid cannot. Its straight
	// line understates a way round a wall, but can be acted on. For a reachable
	// one it is the walking distance.
	const bool onFoot = landmark.reachable && (FullAssistance() || landmark.alongWay);
	return Play::Describe(landmark.entity, landmark.offset, onFoot ? static_cast<double>(landmark.steps) : landmark.straightLine, landmark.detail, asked);
}

// In the level a detour passes through: the crossing back in, as it is listed.
std::optional<MapSurvey::Landmark> Onward(const CollisionWorld::World& world) {
	const auto onward = DetourService::Onward(world);
	if (!onward) return std::nullopt;
	const Navigation::Grid grid = Navigation::Build(world, SurveyRadius, CollisionWorld::Layer::Movement, false);
	const auto landmarks = MapSurvey::Survey(world, grid, {*onward}, FullAssistance());
	return landmarks.empty() ? std::nullopt : std::optional(landmarks.front());
}

// From where the player is when it is told; empty once the room is got to or the choice is another.
std::string OnwardNow() {
	const auto state = GameSession::Now();
	CollisionWorld::World world;
	if (!NativeWorld::Read(state.player, state.session, state.level, world)) return {};
	DetourService::ForgetReached(world);
	const auto landmark = Onward(world);
	return landmark ? Describe(*landmark) : std::string{};
}

// Come into the level a detour passes through: the way on is said and offered to guidance and walks.
void SayOnward(const D2RL::PluginContext* context, const Lifecycle& state) {
	if (!DetourService::Due(state.session, state.level)) return;
	CollisionWorld::World world;
	if (!NativeWorld::Read(state.player, state.session, state.level, world)) return;
	DetourService::ForgetReached(world);
	if (!DetourService::Look(world)) return;
	const auto landmark = Onward(world);
	if (!landmark) return;
	DetourService::Found();
	if (!TargetService::Held().Get()) TargetService::Choose(landmark->entity, CurrentTarget::Source::Route);
	AsyncLog::InfoF(context, "[survey] detour onward: %s", Describe(*landmark).c_str());
	News::Note({.kind = News::Kind::WayOn, .words = OnwardNow});
}

bool PressedElsewhere() {
	const auto state = GameSession::Now();
	return g_spot.Pressed(state.session, state.level, NativePets::PositionOf(state.player, GroundItemLayout::PlayerType));
}

// A listed thing as it is said; a seal with how many are left to open, the count the quest waits on.
std::string Said(const MapSurvey::Landmark& landmark, bool asked = false) {
	std::string text = Describe(landmark, asked);
	if (landmark.entity.seal) text += ". " + QuestSeals::LeftText(QuestSeals::Left(GameSession::Now().session), Strings::Current());
	return text;
}

// A thing that stays where it is can still be pointed at when the scanner no longer lists it.
std::optional<std::string> LastSeen(const EntityModel::Entity& entity) {
	using EntityModel::Kind;
	if (entity.kind != Kind::Room && entity.kind != Kind::Exit && entity.kind != Kind::Object && entity.kind != Kind::Item) return std::nullopt;
	const auto state = GameSession::Now();
	CollisionWorld::World world;
	if (!NativeWorld::Read(state.player, state.session, state.level, world)) return std::nullopt;
	const Navigation::Grid grid = Navigation::Build(world, SurveyRadius, CollisionWorld::Layer::Movement, false);
	const auto landmarks = MapSurvey::Survey(world, grid, {entity}, FullAssistance());
	return landmarks.empty() ? std::nullopt : std::optional(Describe(landmarks.front()));
}

// Home and backslash with a target chosen: what it is and where, or that it is lost. False when
// there is none, and the scanner answers for itself.
bool SayTarget(const D2RL::PluginContext* context, const std::vector<MapSurvey::Landmark>& landmarks) {
	const auto* target = TargetService::Held().Get();
	if (!target) return false;
	const std::string name = Play::NameOf(target->entity);
	const auto loss = target->loss;
	std::string text;
	const bool enemy = target->entity.kind == EntityModel::Kind::Enemy;
	if (enemy && loss == CurrentTarget::Loss::Dead) {
		const auto dead = target->entity;
		TargetService::Clear("lost, and said so");
		KillNotice::Died(dead, true);
		return true;
	}
	if (loss != CurrentTarget::Loss::None) {
		text = TargetService::LossText(loss, name);
		if (enemy) KillNotice::Said(target->entity.id);
		TargetService::Clear("lost, and said so");
	} else {
		const auto listed = std::find_if(landmarks.begin(), landmarks.end(), [](const auto& landmark) { return TargetService::Held().Holds(landmark.entity); });
		if (listed == landmarks.end()) {
			const auto seen = LastSeen(target->entity);
			text = seen ? *seen : Format(Strings::Current().targetOutOfReach, name.c_str());
		}
		else {
			DetourService::Chosen(listed->entity);
			TutorialService::Scanned(listed->entity);
			text = Said(*listed, true);
			if (listed->entity.npcAlert) EntityCueService::PlayNpcAlert();
		}
	}
	AsyncLog::InfoF(context, "[survey] the target -> %s", text.c_str());
	ScreenReader::Speak(text, true);
	if (const auto* still = TargetService::Held().Get()) TargetService::Named(still->entity);
	return true;
}

void Answer(const D2RL::PluginContext* context, Request request) {
	const Strings::Table& strings = Strings::Current();
	std::vector<MapSurvey::Landmark> landmarks;
	const bool surveyed = CurrentSurvey(landmarks);
	KeepCategoryToMode();
	if (surveyed && request == Request::Repeat && SayTarget(context, landmarks)) return;
	if (!surveyed || landmarks.empty()) {
		ScreenReader::Speak(surveyed ? strings.surveyNothing : strings.worldUnread, true);
		return;
	}
	// Paging goes on from what the player last pointed at, by whichever key.
	const auto* target = TargetService::Held().Get();
	if (target && CurrentTarget::Deliberate(target->source) && std::any_of(landmarks.begin(), landmarks.end(),
			[&](const auto& landmark) { return landmark.entity.category == target->entity.category; }))
		g_category = target->entity.category;

	if (request == Request::PreviousCategory || request == Request::NextCategory) {
		g_category = MapSurvey::StepCategory(landmarks, g_category, request == Request::NextCategory ? 1 : -1);
	} else if (g_category == EntityModel::Category::Unknown) {
		g_category = MapSurvey::StepCategory(landmarks, g_category, 0);
	}

	auto members = MapSurvey::OfCategory(landmarks, g_category);
	if (g_category == EntityModel::Category::UnexploredRoom && g_unexploredSpread) members = MapSurvey::SpreadByDirection(members);
	if (members.empty()) {
		ScreenReader::Speak(MapSurvey::NoneOf(g_category, strings), true);
		return;
	}

	// Once the player has walked on, a flick starts again from the nearest (a tester). Where that is the target
	// already, it goes on from there.
	const bool flick = request == Request::NextObject || request == Request::PreviousObject;
	std::vector<const EntityModel::Entity*> things;
	for (const auto& member : members) things.push_back(&member.entity);
	const bool elsewhere = PressedElsewhere() && !(target && CurrentTarget::Same(target->entity, *things.front()));
	const size_t index = !flick ? 0 : CurrentTarget::Step(things, elsewhere ? nullptr : target, request == Request::NextObject ? 1 : -1);
	// The category name first when the category changed, so the player knows
	// which list they are in before hearing the object itself. The name only:
	// how many it holds is a count, and counts are not spoken.
	const bool category = request == Request::PreviousCategory || request == Request::NextCategory;
	const std::string text = ChooseAndSay(members[index], CurrentTarget::Source::Scanner,
		category ? std::string(CategoryName(g_category)) + ". " : std::string{});
	AsyncLog::InfoF(context, "[survey] category=%s %zu/%zu -> %s",
		CategoryName(g_category), index + 1, members.size(), text.c_str());
}

auto __cdecl OnAction(const D2RL::PluginContext*, const D2RL::Input::ActionEvent* event, void* userData) noexcept
	-> D2RL::Input::ActionResult {
	if (!D2RL::Input::HasActionEventField(event, D2RL::Input::ActionEventRequiredSize)
		|| event->kind != D2RL::Input::ActionEventKind::Pressed) {
		return D2RL::Input::ActionResult::Ignored;
	}
	const auto request = static_cast<Request>(reinterpret_cast<intptr_t>(userData));
	if (request == Request::ReachFilter) { g_reachToggle = true; return D2RL::Input::ActionResult::Handled; }
	// A backslash typed into a text is the text's.
	if (request == Request::Repeat && TypingGuard::Takes(event->binding.modifier)) return D2RL::Input::ActionResult::Ignored;
	// In a menu backslash says again what the keyboard's cursor is on.
	if (request == Request::Repeat && KeyboardMenu::Active()) KeyboardMenu::Deliver(KeyboardMenu::Act::SayAgain);
	else g_request.store(request);
	return D2RL::Input::ActionResult::Handled;
}

}

// The right stick always drives the scanner during play: left/right through
// the objects in a category, up/down through categories. TakeRightStickPush
// resolves one dominant axis per push, so a slightly diagonal push cannot
// change the category and the object at once. In a menu the stick belongs to
// the menu (the user, 2026-09-21: "pathfinder should only work when menu is closed").
void PollStick() {
	// Peek before the gate: it walks the panel tree, and the stick is idle on
	// all but a few of these ticks. A push left unclaimed stays pending for the
	// reader that does want it -- in a menu, the menu's own.
	if (InputDirection::PeekRightStickPush() == InputDirection::StickPush::None || !PlayScreen::InPlay()) return;
	// Character select has no menu panel, so out of a game the stick is the front end's (its row's controls).
	if (!GameSession::Now().ready) return;
	switch (InputDirection::TakeRightStickPush("scanner")) {
	case InputDirection::StickPush::Left:  g_request.store(Request::PreviousObject); break;
	case InputDirection::StickPush::Right: g_request.store(Request::NextObject); break;
	case InputDirection::StickPush::Up:    g_request.store(Request::PreviousCategory); break;
	case InputDirection::StickPush::Down:  g_request.store(Request::NextCategory); break;
	default: break;
	}
}

void Repeat() { g_request.store(Request::Repeat); }

std::string ChooseAndSay(const MapSurvey::Landmark& landmark, CurrentTarget::Source source, const std::string& before) {
	(void)PressedElsewhere();
	if (landmark.entity.kind == EntityModel::Kind::Enemy) KillNotice::Alive(landmark.entity.id);
	TargetService::Choose(landmark.entity, source);
	DetourService::Chosen(landmark.entity);
	TutorialService::Scanned(landmark.entity);
	const std::string text = before + Said(landmark);
	ScreenReader::Speak(text, true);
	TargetService::Named(landmark.entity);
	for (const auto kind : {News::Kind::Drop, News::Kind::Townsfolk}) News::Told(kind, landmark.entity.id);
	if (landmark.entity.placeId) News::Told(News::Kind::PlaceFound, News::About(landmark.entity.placeId));
	if (landmark.entity.npcAlert) EntityCueService::PlayNpcAlert();
	return text;
}

std::string Worded(const MapSurvey::Landmark& landmark) { return Said(landmark); }

bool UnexploredSpread() { return g_unexploredSpread.load(); }
void SetUnexploredSpread(bool on) { g_unexploredSpread = on; }

bool Register(const D2RL::PluginContext* context) {
	if (!context) return false;
	g_context = context;
	const bool supported = StartCatalogue(context);

	if (!GameSession::Available()) return false;

	if (context->QueryService(&g_input) == D2RL::ServiceQueryResult::Success
		&& D2RL::HasInputServiceField(g_input, D2RL::InputServiceRequiredSize)) {
		struct Entry { const KeyDefault& key; Request request; };
		// Ctrl+Numpad mirrors the right stick for testing without a controller.
		for (const Entry& entry : {
			Entry{ServiceKeys::SurveyRepeat, Request::Repeat},
			Entry{ServiceKeys::SurveyStickUp, Request::PreviousCategory},
			Entry{ServiceKeys::SurveyStickDown, Request::NextCategory},
			Entry{ServiceKeys::SurveyStickLeft, Request::PreviousObject},
			Entry{ServiceKeys::SurveyStickRight, Request::NextObject},
			Entry{ServiceKeys::SurveyReachFilter, Request::ReachFilter}}) {
			const auto action = Registration(entry.key, OnAction, reinterpret_cast<void*>(static_cast<intptr_t>(entry.request)));
			D2RL::Input::ActionHandle handle = D2RL::Input::InvalidHandle;
			if (InputActions::Register(g_input, context, &action, &handle) == D2RL::Input::Result::Success) {
				g_actions.push_back(handle);
			}
		}
	}
	return supported;
}

void Tick(const D2RL::PluginContext* context, bool uiOwnsSpeech) {
	if (!CatalogueSupported()) {
		// The keys and the stick are still answered.
		PollStick();
		if (g_request.exchange(Request::None) != Request::None && PlayScreen::InPlay()) ScreenReader::Speak(Strings::Current().unavailable, true);
		return;
	}
	ApplyMode();
	KeepCategoryToMode();

	if (g_reachToggle.exchange(false)) {
		const bool on = !ReachFilter();
		SetReachFilter(on);
		const Strings::Table& strings = Strings::Current();
		AsyncLog::InfoF(context, "[survey] reach filter %s", on ? "on" : "off");
		ScreenReader::Speak(on ? strings.reachFilterOn : strings.reachFilterOff, true);
	}

	PollStick();

	if (const Request request = g_request.exchange(Request::None); request != Request::None && !uiOwnsSpeech) {
		// The backslash key goes through the same gate as the stick.
		if (!PlayScreen::InPlay()) {
			AsyncLog::Info(context, "[survey] request ignored: not in play");
			return;
		}
		Answer(context, request);
		return;
	}

	// Not in a menu, where the scanner cannot be asked.
	const uint64_t now = GetTickCount64();
	if (now < g_nextObserve) return;
	g_nextObserve = now + ObserveIntervalMs;

	const Lifecycle state = GameSession::Now();
	if (!state.ready || state.level == 0 || !PlayScreen::InPlay()) return;
	SayOnward(context, state);
	Keep(state, now);
}

void Unregister() {
	if (g_context && g_input) {
		for (const auto handle : g_actions) (void)InputActions::Unregister(g_input, g_context, handle);
	}
	g_actions.clear();
	g_input = nullptr;
	g_context = nullptr;
	g_request = Request::None;
	g_reachToggle = false;
	g_nextObserve = 0;
	EndCatalogue();
}

}
