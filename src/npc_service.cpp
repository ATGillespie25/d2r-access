#include "npc_service.h"
#include "input_actions.h"
#include "news.h"
#include "service_keys.h"
#include "entity_model.h"
#include "async_log.h"
#include "combat_target.h"
#include "native_entities.h"
#include "native_hover.h"
#include "native_world.h"
#include "npc_proximity.h"
#include "mod_config.h"
#include "play_screen.h"
#include "screen_reader.h"
#include "entity_cue_service.h"
#include "game_session.h"
#include "speech_strings.h"
#include "tutorial.h"

#include <windows.h>
#include <algorithm>
#include <atomic>
#include <charconv>
#include <cmath>
#include <string>
#include <initializer_list>
#include <string_view>

namespace D2RAccess::NpcService {
namespace {
enum class Command { None, NpcOn, NpcOff, NpcToggle, NpcStatus, NpcRange };
using Play::Lifecycle;
const D2RL::PluginContext* g_context = nullptr;
const D2RL::InputService* g_input = nullptr;
std::vector<D2RL::Input::ActionHandle> g_actions;
std::atomic<Command> g_command{Command::None};
std::atomic<double> g_requestedRange{0};
EntityModel::Settings g_settings;
NpcProximity::Settings g_npcSettings;
NpcProximity::Tracker g_npcTracker;
TargetSight::Settings g_sightSettings;
// Naming whoever comes near is off: the jump to townsfolk says it when it is wanted.
bool g_supported = false, g_units = false, g_npcEnabled = false;
int g_turns = 0;
uint64_t g_npcNextPoll = 0;
// One world + unit read serves every label asked about in the same handful of
// frames. The player moves at most about one subtile in that window, which no
// line of sight turns on.
constexpr uint64_t SightCacheMs = 120;
struct SightCache {
	uint64_t taken = 0;
	int turns = -1;
	bool valid = false;
	CollisionWorld::World world;
	std::vector<EntityModel::Entity> entities;
};
SightCache g_sight;

struct Word { std::string_view text; Command command; };
// A bare word, or "range <subtiles>".
auto Console(const D2RL::ConsoleCommandContext* command, std::initializer_list<Word> words, Command range) noexcept -> D2RL::ConsoleCommandResult {
	if (!command) return D2RL::ConsoleCommandResult::Failed;
	std::string_view arg(command->args ? command->args : "", command->args ? command->argsLength : 0);
	for (const auto& word : words)
		if (arg == word.text) { g_command = word.command; return D2RL::ConsoleCommandResult::Handled; }
	constexpr std::string_view RangeWord = "range ";
	if (arg.starts_with(RangeWord)) {
		double value = 0;
		const auto text = arg.substr(RangeWord.size());
		if (std::from_chars(text.data(), text.data() + text.size(), value).ec == std::errc{} && value > 0) {
			g_requestedRange = value;
			g_command = range;
			return D2RL::ConsoleCommandResult::Handled;
		}
	}
	return D2RL::ConsoleCommandResult::InvalidArguments;
}
auto NpcConsole(D2R::Game::Client*, const D2RL::ConsoleCommandContext* command, void*) noexcept -> D2RL::ConsoleCommandResult {
	return Console(command, {Word{"status", Command::NpcStatus}}, Command::NpcRange);
}
auto Action(const D2RL::PluginContext*, const D2RL::Input::ActionEvent* event, void* data) noexcept -> D2RL::Input::ActionResult {
	if (!D2RL::Input::HasActionEventField(event, D2RL::Input::ActionEventRequiredSize) || event->kind != D2RL::Input::ActionEventKind::Pressed)
		return D2RL::Input::ActionResult::Ignored;
	g_command = static_cast<Command>(reinterpret_cast<uintptr_t>(data));
	return D2RL::Input::ActionResult::Handled;
}
// Only while the local player is in the world with no panel, dialogue or pause open.
bool Playing(const Lifecycle& state) {
	return g_supported && state.ready && PlayScreen::InPlay();
}
// "Warriv, down left, 7", from where the player stands now; nothing once they are out of range.
std::string TownsfolkNow(uint32_t id) {
	const auto state = GameSession::Now();
	CollisionWorld::World world;
	std::vector<EntityModel::Entity> entities;
	if (!NativeWorld::Read(state.player, state.session, state.level, world) || !NativeEntities::Read(state.player, state.session, entities)) return {};
	const auto npc = std::ranges::find(entities, id, &EntityModel::Entity::id);
	if (npc == entities.end()) return {};
	const CollisionWorld::Position offset{npc->position.x - world.player.x, npc->position.y - world.player.y};
	const double distance = std::hypot(offset.x, offset.y);
	if (distance > g_npcSettings.range + g_npcSettings.releaseMargin) return {};
	return NpcProximity::Describe({*npc, distance, offset}, Strings::Current());
}
// Periodic friendly-NPC poll: names the nearest talk-to NPC once it is in
// range, without interrupting whatever is being read. Silent whenever the UI
// owns speech or the player is not simply playing; the tracker keeps its
// memory across those gaps so nothing repeats when they end.
void Proximity(const D2RL::PluginContext* context, const Lifecycle& state, uint64_t now, bool uiOwnsSpeech) {
	// The tutorial's words first: the NPC is named once they are over (the user, 2026-10-21).
	if (!g_units || uiOwnsSpeech || Tutorial::Busy() || now < g_npcNextPoll) return;
	g_npcNextPoll = now + g_npcSettings.intervalMs;
	if (!Playing(state)) return;
	CollisionWorld::World world;
	std::vector<EntityModel::Entity> entities;
	if (!NativeWorld::Read(state.player, state.session, state.level, world) || !NativeEntities::Read(state.player, state.session, entities)) return;
	const auto announcement = g_npcTracker.Update(world, entities, g_npcSettings);
	// A "!" appearing over an NPC already named rings here too; the cue service reads the
	// same tracker, so each mark rings once whoever sees it first (docs/npc-proximity.md).
	const auto raised = EntityCueService::RaisedAlerts(world, entities);
	if (!announcement) {
		if (!raised.empty()) EntityCueService::RingAlert(raised.front());
		return;
	}
	const auto text = NpcProximity::Describe(*announcement, Strings::Current());
	AsyncLog::InfoF(context, "[npc] position=%.0f,%.0f id=%u at=%.0f,%.0f distance=%.1f text=%s", world.player.x, world.player.y,
		announcement->entity.id, announcement->entity.position.x, announcement->entity.position.y, announcement->distance, text.c_str());
	// A quest mark rings all the same: nothing else tells of one that was there on arrival.
	if (!g_npcEnabled) ScreenReader::Withhold(text, "townsfolk", "switched off");
	else News::Note({.kind = News::Kind::Townsfolk, .words = [id = announcement->entity.id] { return TownsfolkNow(id); }, .about = announcement->entity.id});
	if (announcement->entity.npcAlert) EntityCueService::PlayNpcAlert();
}
}

TargetSight::Sight LabelSight(std::string_view label) { return LabelTarget(label).sight; }

std::string NearestNpc() {
	if (!g_units) return {};
	const Lifecycle state = GameSession::Now();
	CollisionWorld::World world;
	std::vector<EntityModel::Entity> entities;
	if (!state.ready || !NativeWorld::Read(state.player, state.session, state.level, world)
		|| !NativeEntities::Read(state.player, state.session, entities)) return {};
	const EntityModel::Entity* nearest = nullptr;
	double best = 0;
	for (const auto& entity : entities) {
		if (entity.kind != EntityModel::Kind::Npc || entity.name.empty()) continue;
		const double distance = std::hypot(entity.position.x - world.player.x, entity.position.y - world.player.y);
		if (!nearest || distance < best) { nearest = &entity; best = distance; }
	}
	return nearest ? nearest->name : std::string{};
}

namespace {
bool RefreshSight(const Lifecycle& state) {
	const auto now = GetTickCount64();
	// A failed read is cached like a good one: without that, `valid` being false
	// bypassed the interval and every UI poll re-copied the collision rooms.
	if (state.Turns() != g_sight.turns || now - g_sight.taken >= SightCacheMs) {
		g_sight.taken = now;
		g_sight.turns = state.Turns();
		g_sight.entities.clear();
		g_sight.valid = NativeWorld::Read(state.player, state.session, state.level, g_sight.world)
			&& NativeEntities::Read(state.player, state.session, g_sight.entities);
	}
	return g_sight.valid;
}
}

std::optional<SummonTarget::Target> AimedSummon() {
	const Lifecycle state = GameSession::Now();
	if (!g_units || !state.ready) return std::nullopt;
	auto target = SummonTarget::Read(state.player);
	if (!target || !Playing(state)) return std::nullopt;
	if (g_sightSettings.enabled && RefreshSight(state)
		&& !EntityModel::LineOfSight(g_sight.world, g_sight.world.player, target->position)) target->name.clear();
	return target;
}

TargetSight::Bearer LabelTarget(std::string_view label) {
	if (!g_sightSettings.enabled || !g_units || label.empty()) return {};
	const Lifecycle state = GameSession::Now();
	if (!state.ready || !RefreshSight(state)) return {};
	std::optional<TargetSight::Aim> aim;
	if (const auto hovered = NativeHover::Read()) aim = TargetSight::Aim{static_cast<uint8_t>(hovered->type), hovered->id};
	return TargetSight::Find(g_sight.world, g_sight.entities, label, g_sightSettings, aim);
}

std::optional<bool> EnemyShown(std::string_view label) {
	const Lifecycle state = GameSession::Now();
	if (!g_units || !state.ready || !RefreshSight(state)) return std::nullopt;
	return std::ranges::any_of(g_sight.entities, [&](const EntityModel::Entity& entity) {
		return entity.kind == EntityModel::Kind::Enemy && TargetSight::Names(label, entity.worldName.empty() ? entity.name : entity.worldName)
			&& CombatTarget::OnScreen(g_sight.world.player, entity.position); });
}

bool Register(const D2RL::PluginContext* context) {
	if (!context) return false;
	g_context = context;
	g_supported = NativeWorld::Initialize(context);
	g_units = g_supported && NativeEntities::Initialize(context);
	const auto npc = ModConfig::ReadNpc(context);
	g_npcEnabled = npc.enabled.value_or(g_npcEnabled);
	g_npcSettings.range = npc.range.value_or(g_npcSettings.range);
	g_npcSettings.requireLineOfSight = npc.lineOfSight.value_or(g_npcSettings.requireLineOfSight);
	AsyncLog::InfoF(context, "[npc] enabled=%u range=%.1f lineOfSight=%u units=%u", g_npcEnabled, g_npcSettings.range, g_npcSettings.requireLineOfSight, g_units);
	const auto target = ModConfig::ReadTarget(context);
	g_sightSettings.enabled = target.lineOfSight.value_or(g_sightSettings.enabled);
	g_sightSettings.reach = target.reach.value_or(g_sightSettings.reach);
	AsyncLog::InfoF(context, "[target] lineOfSight=%u reach=%.1f", g_sightSettings.enabled, g_sightSettings.reach);
	if (!GameSession::Available()) return false;
	if (context->QueryService(&g_input) == D2RL::ServiceQueryResult::Success
		&& D2RL::HasInputServiceField(g_input, D2RL::InputServiceRequiredSize)) {
		const auto action = Registration(ServiceKeys::NpcToggle, Action, reinterpret_cast<void*>(Command::NpcToggle));
		D2RL::Input::ActionHandle handle = D2RL::Input::InvalidHandle;
		if (InputActions::Register(g_input, context, &action, &handle) == D2RL::Input::Result::Success) g_actions.push_back(handle);
	}
	(void)context->RegisterConsoleCommand("access-npc", NpcConsole,
		"Friendly NPC announcer: status|range <subtiles>. Names the nearest NPC in range while playing; Ctrl+N toggles.");
	return true;
}

void Tick(const D2RL::PluginContext* context, bool uiOwnsSpeech) {
	const auto command = g_command.exchange(Command::None);
	const auto now = GetTickCount64();
	const auto& strings = Strings::Current();
	const Lifecycle state = GameSession::Now();
	if (state.Turns() != g_turns) { g_turns = state.Turns(); g_npcTracker.Reset(); }
	if (command == Command::NpcOn || command == Command::NpcOff || command == Command::NpcToggle) {
		g_npcEnabled = command == Command::NpcOn || (command == Command::NpcToggle && !g_npcEnabled);
		g_npcTracker.Reset();
		ScreenReader::Speak(g_npcEnabled ? strings.npcEnabled : strings.npcDisabled, true);
	}
	if (command == Command::NpcRange) {
		g_npcSettings.range = g_requestedRange;
		AsyncLog::InfoF(context, "[npc] range=%.1f subtiles", g_npcSettings.range);
	}
	if (command == Command::NpcStatus) {
		ScreenReader::Speak(g_npcEnabled ? strings.npcEnabled : strings.npcDisabled, true);
		AsyncLog::InfoF(context, "[npc] status enabled=%u units=%u ready=%u range=%.1f lineOfSight=%u", g_npcEnabled, g_units, state.ready,
			g_npcSettings.range, g_npcSettings.requireLineOfSight);
	}
	Proximity(context, state, now, uiOwnsSpeech);
}

void Unregister() {
	if (g_input && g_context)
		for (auto handle : g_actions) (void)InputActions::Unregister(g_input, g_context, handle);
	g_actions.clear();
	g_npcTracker.Reset();
	g_input = nullptr; g_context = nullptr;
	g_supported = g_units = g_npcEnabled = false;
	g_turns = 0; g_command = Command::None; g_npcNextPoll = 0;
	g_settings = {}; g_npcSettings = {}; g_sightSettings = {}; g_sight = {};
}

// For the keyboard's settings list (settings_list.h): the switch as it stands,
// and the same change the console command makes.
bool NpcEnabled() { return g_npcEnabled; }
void SetNpcEnabled(bool enabled) { g_command = enabled ? Command::NpcOn : Command::NpcOff; }
}
