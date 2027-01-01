#include "ground_item_service.h"
#include "act_watch.h"
#include "input_actions.h"
#include "service_keys.h"
#include "ground_items.h"
#include "ground_item_text.h"
#include "drops.h"
#include "entity_layout.h"
#include "native_entities.h"
#include "native_ground_items.h"
#include "news.h"
#include "native_world.h"
#include "entity_cue_audio.h"
#include "entity_model.h"
#include "inventory_cursor.h"
#include "item_audio.h"
#include "level_memory.h"
#include "doorways.h"
#include "own_drops_service.h"
#include "panel_state.h"
#include "mod_config.h"
#include "play_screen.h"
#include "secret_doors.h"
#include "screen_reader.h"
#include "speech_strings.h"
#include "step_counter.h"
#include "tutorial.h"
#include "async_log.h"
#include "game_session.h"
#include "zone_transitions.h"
#include <windows.h>
#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <limits>
#include <optional>
#include <string_view>
#include <unordered_set>

namespace D2RAccess::GroundItemService {
namespace {
enum class Command { None, SpeechOn, SpeechOff, SpeechToggle, SoundOn, SoundOff, ExitsOn, ExitsOff, ExitsToggle,
	ChestsOn, ChestsOff, ChestsDump, DoorsOn, DoorsOff, QuestsOn, QuestsOff, StashOn, StashOff, Status };
const D2RL::PluginContext* g_context = nullptr;
const D2RL::InputService* g_input = nullptr;
std::vector<D2RL::Input::ActionHandle> g_actions;
std::atomic<Command> g_command{Command::None};
GroundItems::Tracker g_tracker;
bool g_supported = false, g_exitsSupported = false, g_boundariesSupported = false;
// Speech for items walked past is off: the drop is said as it lands, and the jumps say what lies about.
bool g_speech = false, g_sound = true, g_exits = true, g_chests = true, g_doors = true, g_quests = true, g_stash = true, g_suspended = true, g_stashOpen = false;
int g_turns = 0;
uint64_t g_lastPoll = 0, g_entitiesRead = 0;
// Fixed sources share a slow unit read; the tracker updates listener-relative audio.
std::vector<GroundItems::Item> g_landmarks, g_containers, g_questObjects, g_shutDoors, g_shrines, g_doorways, g_pads;
std::atomic<bool> g_shrineSounds{true}, g_doorwaySounds{true}, g_openDoorSounds{false}, g_stepClicks{false}, g_stepBeep{false}, g_padSounds{true};
// Into StepCounter::Intervals: 5 units (a tester, 2026-10-21: 1 is spam, 10 too coarse indoors).
std::atomic<int> g_stepInterval{1};
std::atomic<bool> g_distanceSteps{false};
StepCounter::Odometer g_odometer;
// The Jail's secret doors, felt as a draft when walked past (docs/secret-doors.md).
std::atomic<bool> g_secretDrafts{true};
SecretDoors::Draft g_draft;
std::vector<std::string> g_nearbyLabels;
uint64_t g_labelsUpdated = 0;
// Every loaded ground item's name, for the pickup click, and the target last clicked for.
GroundItems::Purse g_purse;
int g_gold = 0; // picked up and not told yet; below 0 while what a key told of is not in the purse yet
Drops::Watch g_drops;
std::atomic<Drops::Level> g_dropSpeech{Drops::Level::RareUp};
std::atomic<bool> g_goldSpeech{true};
uint64_t g_loaderConfigChecked = 0;
std::filesystem::file_time_type g_loaderConfigStamp{};
// d2rloader.toml sits beside the plugin's own config; it is read only when it was saved again.
void RefreshLoaderLabels(const D2RL::PluginContext* context, uint64_t now) {
	if (now - g_loaderConfigChecked < GroundItems::LoaderConfigCheckMs || !context->pluginConfigPath) return;
	g_loaderConfigChecked = now;
	const auto file = std::filesystem::path(context->pluginConfigPath).replace_filename("d2rloader.toml");
	std::error_code error;
	const auto stamp = std::filesystem::last_write_time(file, error);
	if (error || stamp == g_loaderConfigStamp) return;
	g_loaderConfigStamp = stamp;
	std::ifstream in(file, std::ios::binary);
	const std::string config{std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>()};
	const auto labels = ModConfig::ParseLoaderLabels(config);
	GroundItemText::SetLoaderLabels(labels);
	AsyncLog::InfoF(context, "[items] loader labels: sockets=%d levels=%d", labels.sockets ? 1 : 0, labels.levels ? 1 : 0);
}
// At once, not with the next update: a loop of the place left behind must not outlast it.
void OnSession(const D2RL::PluginContext*, const GameSession::Event&) { ItemAudio::Silence(); }
auto Console(D2R::Game::Client*, const D2RL::ConsoleCommandContext* command, void*) noexcept -> D2RL::ConsoleCommandResult {
	if (!command) return D2RL::ConsoleCommandResult::Failed;
	const std::string_view arg(command->args ? command->args : "", command->args ? command->argsLength : 0);
	Command next = Command::None;
	if (arg == "status") next = Command::Status;
	else if (arg == "chests-dump") next = Command::ChestsDump;
	else return D2RL::ConsoleCommandResult::InvalidArguments;
	g_command = next;
	return D2RL::ConsoleCommandResult::Handled;
}
auto Action(const D2RL::PluginContext*, const D2RL::Input::ActionEvent* event, void* data) noexcept -> D2RL::Input::ActionResult {
	if (!D2RL::Input::HasActionEventField(event, D2RL::Input::ActionEventRequiredSize) || event->kind != D2RL::Input::ActionEventKind::Pressed)
		return D2RL::Input::ActionResult::Ignored;
	g_command = static_cast<Command>(reinterpret_cast<uintptr_t>(data));
	return D2RL::Input::ActionResult::Handled;
}
// The game's stash layouts, classic and expansion. While one is open the stash loop gives way.
constexpr std::string_view StashPanels[] = {"BankOriginalLayout", "BankExpansionLayout"};
bool StashOpen() {
	const auto& open = PanelState::OpenPanels();
	return std::any_of(open.begin(), open.end(), [](const std::string& name) {
		return std::find(std::begin(StashPanels), std::end(StashPanels), name) != std::end(StashPanels);
	});
}
// Level exits, portals, waypoints and the stash as loop-only landmarks for the item mixer.
// The stash has its own switch; exits share one.
std::vector<GroundItems::Item> Landmarks(const std::vector<EntityModel::Entity>& entities, bool exits, bool stashes) {
	std::vector<GroundItems::Item> result;
	std::unordered_set<uint64_t> fixedExits;
	std::unordered_set<uint32_t> unitExits;
	for (const auto& entity : entities) {
		const bool stash = entity.category == EntityModel::Category::Stash;
		if (stash ? !stashes : (entity.kind != EntityModel::Kind::Exit || !exits)) continue;
		if (entity.placeId) {
			if (!fixedExits.insert(entity.placeId).second) continue;
		} else if (!unitExits.insert(entity.id).second) continue;
		GroundItems::Item landmark;
		landmark.id = entity.id; landmark.position = {entity.position.x, entity.position.y};
		// Loaded exit units require interaction, including dungeon stairs.
		// Walkable crossings come separately from ZoneTransitions::Find.
		landmark.sound = stash ? GroundItems::Sound::Stash
			: entity.category == EntityModel::Category::Quest ? GroundItems::Sound::Quest : GroundItems::Sound::Portal;
		landmark.source = GroundItems::SourceKind::Object;
		result.push_back(std::move(landmark));
	}
	return result;
}
void AddTransitions(std::vector<GroundItems::Item>& landmarks, const std::vector<EntityModel::Entity>& entities,
	const std::vector<CollisionWorld::LevelExit>& transitions) {
	std::unordered_set<uint32_t> used;
	for (const auto& landmark : landmarks) used.insert(landmark.id);
	for (const auto& transition : transitions) {
		const bool knownWarp = std::any_of(entities.begin(), entities.end(), [&](const auto& entity) {
			return entity.kind == EntityModel::Kind::Exit && entity.category == EntityModel::Category::Exit
				&& entity.destinationLevel == transition.level
				&& entity.position.x == transition.position.x && entity.position.y == transition.position.y;
		});
		if (knownWarp) continue;
		uint32_t id = std::numeric_limits<uint32_t>::max() - transition.level;
		while (!used.insert(id).second) --id;
		GroundItems::Item landmark;
		landmark.id = id;
		landmark.position = {transition.position.x, transition.position.y};
		landmark.sound = GroundItems::Sound::ZoneTransition;
		landmark.source = GroundItems::SourceKind::Object;
		landmarks.push_back(std::move(landmark));
	}
}
// Native selection state removes used quest objects and opened containers; a read tome
// leaves its unread mode. Quest tomes join the quest share with the scroll cue.
std::vector<GroundItems::Item> ObjectSources(const std::vector<EntityModel::Entity>& entities, bool quests) {
	std::vector<GroundItems::Item> result;
	for (const auto& entity : entities) {
		if (entity.kind != EntityModel::Kind::Object) continue;
		if (quests ? !EntityModel::QuestSource(entity) : (!entity.container || entity.questObject)) continue;
		GroundItems::Item source;
		source.id = entity.id; source.position = {entity.position.x, entity.position.y};
		using GroundItems::Sound;
		source.sound = quests ? (entity.questObject ? Sound::Quest : Sound::Scroll)
			: entity.corpse ? Sound::Corpse : entity.weaponRack ? Sound::WeaponRack : Sound::Chest;
		source.source = GroundItems::SourceKind::Object;
		result.push_back(std::move(source));
	}
	return result;
}
// Shrines and wells the player can still use: a used one is no longer selectable
// and leaves the entity read (a tester: noticed only through the scanner).
std::vector<GroundItems::Item> ShrineSources(const std::vector<EntityModel::Entity>& entities) {
	std::vector<GroundItems::Item> result;
	for (const auto& entity : entities) {
		if (entity.kind != EntityModel::Kind::Object || entity.category != EntityModel::Category::Shrine) continue;
		GroundItems::Item source;
		source.id = entity.id; source.position = {entity.position.x, entity.position.y};
		source.sound = entity.well ? GroundItems::Sound::Well : GroundItems::Sound::Shrine;
		source.source = GroundItems::SourceKind::Object;
		result.push_back(std::move(source));
	}
	return result;
}
// Teleport pads by where each leads (LevelMemory::PadLeads): bright where the
// player has not stood (docs/keyboard-play.md#where-a-pad-leads-said).
std::vector<GroundItems::Item> PadSources(const CollisionWorld::World& world, const std::vector<EntityModel::Entity>& entities, size_t& been) {
	std::vector<GroundItems::Item> result;
	been = 0;
	for (const auto& entity : entities) {
		if (entity.kind != EntityModel::Kind::Object || !entity.padClass) continue;
		GroundItems::Item source;
		source.id = entity.id; source.position = {entity.position.x, entity.position.y};
		const bool back = LevelMemory::PadLeads(world, entity) == LevelRoute::Destination::Been;
		source.sound = back ? GroundItems::Sound::PadBeen : GroundItems::Sound::PadNew;
		source.source = GroundItems::SourceKind::Object;
		been += back;
		result.push_back(std::move(source));
	}
	return result;
}
// The user's door recordings for the game's five opening sounds: its "gate" sound belongs
// to the great wooden double doors (docs/ground-items.md#door-loops).
std::optional<GroundItems::Sound> DoorLoop(Generated::DoorSound sound) {
	switch (sound) {
	case Generated::DoorSound::Wood: case Generated::DoorSound::Gate: return GroundItems::Sound::WoodenDoor;
	case Generated::DoorSound::Metal: return GroundItems::Sound::MetalDoor;
	case Generated::DoorSound::Stone: return GroundItems::Sound::StoneDoor;
	case Generated::DoorSound::Slime: return GroundItems::Sound::SlimeDoor;
	case Generated::DoorSound::None: break;
	}
	return std::nullopt;
}
// Shut doors loop; one the player opens falls silent unless `opened` keeps it.
std::vector<GroundItems::Item> DoorSources(const std::vector<EntityModel::Entity>& entities, bool opened) {
	std::vector<GroundItems::Item> result;
	for (const auto& entity : entities) {
		const auto door = opened && entity.shutDoor == Generated::DoorSound::None ? entity.openedDoor : entity.shutDoor;
		const auto sound = entity.kind == EntityModel::Kind::Object ? DoorLoop(door) : std::nullopt;
		if (!sound) continue;
		GroundItems::Item source;
		source.id = entity.id; source.position = {entity.position.x, entity.position.y};
		source.sound = *sound;
		source.source = GroundItems::SourceKind::Object;
		result.push_back(std::move(source));
	}
	return result;
}
// The doorways in the walls, at their middle (Doorways::Find).
std::vector<GroundItems::Item> DoorwaySources(const CollisionWorld::World& world, const std::vector<EntityModel::Entity>& entities) {
	std::vector<GroundItems::Item> result;
	for (const auto& doorway : Doorways::Find(world, entities)) {
		GroundItems::Item source;
		source.id = (static_cast<uint32_t>(doorway.centre.x) << 16) | (static_cast<uint32_t>(doorway.centre.y) & 0xFFFF);
		source.position = {doorway.centre.x, doorway.centre.y};
		source.sound = GroundItems::Sound::Doorway;
		source.source = GroundItems::SourceKind::Object;
		result.push_back(std::move(source));
	}
	return result;
}
// A drop by where it lies from the player now: nothing once somebody has it, or it is off the screen.
std::string DropNow(uint32_t id) {
	const auto state = GameSession::Now();
	GroundItems::Snapshot snapshot;
	if (!NativeGroundItems::Read(state.player, state.session, snapshot)) return {};
	const auto item = std::ranges::find(snapshot.items, id, &GroundItems::Item::id);
	return item == snapshot.items.end() ? std::string{} : Drops::Say(*item, snapshot.player, Strings::Current());
}
// Those of the items walked past that still lie beside the player.
std::string NearbyNow(const std::vector<uint32_t>& ids) {
	const auto state = GameSession::Now();
	GroundItems::Snapshot snapshot;
	if (!NativeGroundItems::Read(state.player, state.session, snapshot)) return {};
	std::string names;
	for (const uint32_t id : ids) {
		const auto item = std::ranges::find(snapshot.items, id, &GroundItems::Item::id);
		if (item == snapshot.items.end()
			|| std::hypot(item->position.x - snapshot.player.x, item->position.y - snapshot.player.y) > GroundItems::RearmRadius) continue;
		names += (names.empty() ? "" : "; ") + item->name;
	}
	return names;
}
void Suspend(const D2RL::PluginContext* context, const char* reason) {
	g_drops.Missed();
	ItemAudio::Silence();
	g_nearbyLabels.clear();
	g_odometer.Reset();
	g_landmarks.clear(); g_containers.clear(); g_questObjects.clear(); g_shutDoors.clear(); g_shrines.clear(); g_doorways.clear(); g_pads.clear(); g_entitiesRead = 0;
	if (!g_suspended) AsyncLog::InfoF(context, "[items] suspended: %s", reason);
	g_suspended = true;
}
}
bool Register(const D2RL::PluginContext* context) {
	if (!context) return false;
	g_context = context;
	g_supported = NativeGroundItems::Initialize(context);
	g_exitsSupported = g_supported && NativeEntities::Initialize(context);
	g_boundariesSupported = g_exitsSupported && NativeWorld::Initialize(context);
	if (!GameSession::Subscribe("ground items", GameSession::PlacesAndLives, OnSession)) return false;
	if (context->QueryService(&g_input) == D2RL::ServiceQueryResult::Success
		&& D2RL::HasInputServiceField(g_input, D2RL::InputServiceRequiredSize)) {
		struct Shortcut { const KeyDefault& key; Command command; };
		for (const auto& shortcut : {Shortcut{ServiceKeys::ItemSpeech, Command::SpeechToggle}, Shortcut{ServiceKeys::ExitSounds, Command::ExitsToggle}}) {
			const auto action = Registration(shortcut.key, Action, reinterpret_cast<void*>(shortcut.command));
			D2RL::Input::ActionHandle handle = D2RL::Input::InvalidHandle;
			if (InputActions::Register(g_input, context, &action, &handle) == D2RL::Input::Result::Success) g_actions.push_back(handle);
		}
	}
	g_chests = ModConfig::ReadChests(context).enabled.value_or(g_chests);
	g_doors = ModConfig::ReadDoors(context).enabled.value_or(g_doors);
	AsyncLog::InfoF(context, "[items] containers enabled=%u doors enabled=%u", g_chests, g_doors);
	(void)context->RegisterConsoleCommand("access-items", Console,
		"Ground items: status|chests-dump."
		" Ctrl+I speech, Ctrl+P exit loops.");
	(void)ItemAudio::Start(context);
	return true;
}
void Tick(const D2RL::PluginContext* context, bool uiOwnsSpeech) {
	const auto command = g_command.exchange(Command::None);
	if (command == Command::SpeechOn || command == Command::SpeechOff || command == Command::SpeechToggle) {
		g_speech = command == Command::SpeechOn || (command == Command::SpeechToggle && !g_speech);
		ScreenReader::Speak(GroundItemText::Enabled(g_speech), true);
	}
	if (command == Command::SoundOn || command == Command::SoundOff) {
		g_sound = command == Command::SoundOn;
		if (!g_sound) ItemAudio::Silence();
		g_entitiesRead = 0;
		ScreenReader::Speak(GroundItemText::SoundEnabled(g_sound), true);
	}
	if (command == Command::ExitsOn || command == Command::ExitsOff || command == Command::ExitsToggle) {
		g_exits = command == Command::ExitsOn || (command == Command::ExitsToggle && !g_exits);
		if (!g_exits) g_landmarks.clear();
		g_entitiesRead = 0; // refresh on the next poll
		ScreenReader::Speak(GroundItemText::ExitSoundEnabled(g_exits), true);
	}
	if (command == Command::ChestsOn || command == Command::ChestsOff) {
		g_chests = command == Command::ChestsOn;
		if (!g_chests) g_containers.clear();
		g_entitiesRead = 0;
		ScreenReader::Speak(GroundItemText::ChestSoundEnabled(g_chests), true);
	}
	if (command == Command::DoorsOn || command == Command::DoorsOff) {
		g_doors = command == Command::DoorsOn;
		if (!g_doors) g_shutDoors.clear();
		g_entitiesRead = 0;
		ScreenReader::Speak(GroundItemText::DoorSoundEnabled(g_doors), true);
	}
	if (command == Command::QuestsOn || command == Command::QuestsOff) {
		g_quests = command == Command::QuestsOn;
		if (!g_quests) g_questObjects.clear();
		g_entitiesRead = 0;
		ScreenReader::Speak(GroundItemText::QuestSoundEnabled(g_quests), true);
	}
	if (command == Command::StashOn || command == Command::StashOff) {
		g_stash = command == Command::StashOn;
		g_entitiesRead = 0;
		ScreenReader::Speak(GroundItemText::StashSoundEnabled(g_stash), true);
	}
	const auto state = GameSession::Now();
	if (state.Turns() != g_turns) {
		g_turns = state.Turns();
		g_purse.Reset();
		g_gold = 0;
		g_drops.Reset();
		g_tracker.Reset(); g_nearbyLabels.clear(); g_landmarks.clear(); g_containers.clear(); g_questObjects.clear(); g_shutDoors.clear(); g_shrines.clear();
		g_entitiesRead = 0;
	}
	if (command == Command::Status) {
		ScreenReader::Speak(std::string(GroundItemText::Enabled(g_speech)) + ". " + GroundItemText::SoundEnabled(g_sound)
			+ ". " + GroundItemText::ExitSoundEnabled(g_exits) + ". " + GroundItemText::ChestSoundEnabled(g_chests)
			+ ". " + GroundItemText::DoorSoundEnabled(g_doors) + ". " + GroundItemText::QuestSoundEnabled(g_quests)
			+ ". " + GroundItemText::StashSoundEnabled(g_stash), true);
		AsyncLog::InfoF(context, "[items] status supported=%u exits_supported=%u ready=%u audio=%u speech=%u sound=%u exits=%u chests=%u doors=%u quests=%u stash=%u landmarks=%zu containers=%zu quest_objects=%zu shut_doors=%zu",
			g_supported, g_exitsSupported, state.ready, ItemAudio::Available(), g_speech, g_sound, g_exits, g_chests, g_doors, g_quests, g_stash,
			g_landmarks.size(), g_containers.size(), g_questObjects.size(), g_shutDoors.size());
	}
	// One-shot verdict list: what the container predicate says about every object
	// the player can currently see, so the offline derivation can be checked
	// against a room whose contents are known.
	if (command == Command::ChestsDump) {
		std::vector<EntityModel::Entity> entities;
		if (!g_exitsSupported || !state.ready || !NativeEntities::Read(state.player, state.session, entities))
			AsyncLog::Info(context, "[items] chests-dump unavailable");
		else {
			size_t objects = 0, containers = 0;
			for (const auto& entity : entities) {
				if (entity.kind != EntityModel::Kind::Object) continue;
				++objects;
				containers += entity.container;
				AsyncLog::InfoF(context, "[items] object id=%u at=%.0f,%.0f container=%u corpse=%u quest=%u shut_door=%u name=%s",
					entity.id, entity.position.x, entity.position.y, entity.container, entity.corpse, entity.questObject,
					static_cast<unsigned>(entity.shutDoor), entity.name.c_str());
			}
			AsyncLog::InfoF(context, "[items] chests-dump: %zu objects, %zu containers", objects, containers);
			// The tripwire the offline derivation left: a patch that renumbers
			// OperateFn changes this count before it changes any verdict.
			size_t rows = 0, total = 0;
			if (!NativeEntities::CountContainerRows(rows, total))
				AsyncLog::Info(context, "[items] chests-dump: objects.txt unreadable, container rows unchecked");
			else AsyncLog::InfoF(context, "[items] chests-dump: %zu of %zu objects.txt rows are containers, expected %zu of %zu%s",
				rows, total, EntityLayout::ContainerRowCount, EntityLayout::ObjectRowCount,
				rows == EntityLayout::ContainerRowCount && total == EntityLayout::ObjectRowCount
					? "" : " -- rerun tools/objects_containers.py");
		}
	}
	const uint64_t now = GetTickCount64();
	if (command == Command::None && now - g_lastPoll < GroundItems::PollMs) return;
	g_lastPoll = now;
	RefreshLoaderLabels(context, now);
	const bool playing = PlayScreen::InPlay();
	if (const int gold = g_purse.Update(g_supported && state.ready ? NativeGroundItems::PlayerGold() : -1, playing)) {
		AsyncLog::InfoF(context, "[items] gold picked up: %d%s", gold, g_goldSpeech ? "" : ", its speech switched off");
		g_gold = g_goldSpeech ? g_gold + gold : 0;
	}
	// Not while a pile is being gone for, whose own line tells the sum.
	if (g_gold > 0 && !News::Waits(News::Kind::Gold) && !ActWatch::PursuesGold())
		News::Note({.kind = News::Kind::Gold, .words = [] { return GoldText(g_gold > 0 && !ActWatch::PursuesGold() ? std::exchange(g_gold, 0) : 0); }});
	const auto dropSpeech = g_dropSpeech.load();
	const uint32_t held = g_supported && state.ready && dropSpeech != Drops::Level::Off ? InventoryCursor::HeldItemId(context).value_or(0) : 0;
	g_drops.Hold(held);
	const bool doorways = g_doorwaySounds.load(), steps = g_stepClicks.load(), pads = g_padSounds.load();
	const bool shrines = g_shrineSounds.load(), drafts = g_secretDrafts.load();
	// Any one of the switches is enough to keep its own loop going.
	const bool places = g_exits || g_chests || g_doors || g_quests || g_stash || shrines || doorways || pads, loops = g_sound || places;
	if (!g_supported || !state.ready || (!g_speech && dropSpeech == Drops::Level::Off && !loops && !steps && !drafts)) {
		Suspend(context, "lifecycle/disabled");
		return;
	}
	if (!playing) { Suspend(context, "UI/focus"); return; }
	GroundItems::Snapshot snapshot;
	if (!NativeGroundItems::Read(state.player, state.session, snapshot)) { Suspend(context, "world unavailable"); return; }
	if (g_suspended) AsyncLog::Info(context, "[items] resumed");
	g_suspended = false;
	if (!steps) g_odometer.Reset();
	else if (g_odometer.Walk(snapshot.player, snapshot.session, StepCounter::Intervals[g_stepInterval.load()]) > 0)
		ItemAudio::PlayStep(g_stepBeep.load() ? GroundItems::Sound::Step : GroundItems::Sound::StepClick);
	g_nearbyLabels.clear();
	g_labelsUpdated = now;
	// Fixed exits, containers, quest objects and doors share one slower unit read.
	if ((places || drafts) && g_exitsSupported && (!g_entitiesRead || now - g_entitiesRead >= GroundItems::ExitRefreshMs)) {
		g_entitiesRead = now;
		std::vector<EntityModel::Entity> entities;
		const bool read = NativeEntities::Read(state.player, state.session, entities, {.questBosses = g_quests});
		auto landmarks = read && (g_exits || g_stash) ? Landmarks(entities, g_exits, g_stash) : std::vector<GroundItems::Item>{};
		const bool borders = g_exits && g_boundariesSupported;
		CollisionWorld::World world;
		const bool worldRead = (borders || doorways || pads) && NativeWorld::Read(state.player, state.session, 0, world);
		if (borders && worldRead) {
			NativeLevelExits::Layout layout;
			if (NativeEntities::ReadLayout(state.player, true, layout)) AddTransitions(landmarks, entities, ZoneTransitions::Find(world, layout));
		}
		if (landmarks.size() != g_landmarks.size()) AsyncLog::InfoF(context, "[items] exits nearby: %zu", landmarks.size());
		g_landmarks = std::move(landmarks);
		auto containers = read && g_chests ? ObjectSources(entities, false) : std::vector<GroundItems::Item>{};
		if (containers.size() != g_containers.size()) AsyncLog::InfoF(context, "[items] containers nearby: %zu", containers.size());
		g_containers = std::move(containers);
		auto quests = read && g_quests ? ObjectSources(entities, true) : std::vector<GroundItems::Item>{};
		if (quests.size() != g_questObjects.size()) AsyncLog::InfoF(context, "[items] quest objects nearby: %zu", quests.size());
		g_questObjects = std::move(quests);
		auto doors = read && g_doors ? DoorSources(entities, g_openDoorSounds.load()) : std::vector<GroundItems::Item>{};
		if (doors.size() != g_shutDoors.size()) AsyncLog::InfoF(context, "[items] shut doors nearby: %zu", doors.size());
		g_shutDoors = std::move(doors);
		auto gaps = worldRead && doorways ? DoorwaySources(world, entities) : std::vector<GroundItems::Item>{};
		if (gaps.size() != g_doorways.size()) AsyncLog::InfoF(context, "[items] doorways nearby: %zu level=%d", gaps.size(), world.level);
		g_doorways = std::move(gaps);
		size_t been = 0;
		auto padLoops = worldRead && pads ? PadSources(world, entities, been) : std::vector<GroundItems::Item>{};
		if (padLoops.size() != g_pads.size()) AsyncLog::InfoF(context, "[items] teleport pads nearby: %zu, %zu leading where the player has stood", padLoops.size(), been);
		g_pads = std::move(padLoops);
		auto wells = read && shrines ? ShrineSources(entities) : std::vector<GroundItems::Item>{};
		if (wells.size() != g_shrines.size()) AsyncLog::InfoF(context, "[items] shrines and wells nearby: %zu", wells.size());
		g_shrines = std::move(wells);
		if (read && drafts) {
			std::vector<CollisionWorld::Position> secrets;
			for (const auto& entity : entities) if (entity.secretDoor) secrets.push_back(entity.position);
			if (g_draft.Felt(secrets, {snapshot.player.x, snapshot.player.y}) && !uiOwnsSpeech) {
				AsyncLog::InfoF(context, "[items] secret door felt: %zu shut loaded, one at %.0f,%.0f", secrets.size(),
					secrets.front().x, secrets.front().y);
				News::Note({.kind = News::Kind::SecretDoor, .words = [] { return g_draft.Feels() ? std::string(Strings::Current().secretDraft) : std::string{}; }});
			}
		}
	}
	snapshot.landmarks = g_landmarks;
	if (const bool stashOpen = StashOpen(); stashOpen != g_stashOpen) {
		g_stashOpen = stashOpen;
		AsyncLog::InfoF(context, "[items] stash %s: its loop %s", stashOpen ? "open" : "closed", stashOpen ? "paused" : "resumed");
	}
	if (g_stashOpen) std::erase_if(snapshot.landmarks, [](const GroundItems::Item& landmark) { return landmark.sound == GroundItems::Sound::Stash; });
	snapshot.containers = g_containers;
	snapshot.questObjects = g_questObjects;
	snapshot.doors = g_shutDoors;
	if (shrines) snapshot.shrines = g_shrines;
	if (doorways) snapshot.doorways = g_doorways;
	if (pads) snapshot.pads = g_pads;
	if (g_speech && !uiOwnsSpeech) for (const auto& item : snapshot.items)
		if (!item.name.empty() && std::hypot(item.position.x - snapshot.player.x, item.position.y - snapshot.player.y) <= GroundItems::SpeakRadius)
			g_nearbyLabels.push_back(item.baseName);
	// Ctrl with a click drops an item that was never in hand.
	for (const auto* lying : {&snapshot.falling, &snapshot.items})
		for (const auto& item : *lying) if (OwnDropsService::Had(item.id)) g_drops.Hold(item.id);
	const bool waited = g_drops.Waits();
	const auto drops = g_drops.Update(snapshot, dropSpeech, held);
	if (!waited && g_drops.Waits()) AsyncLog::InfoF(context, "[items] %zu falling, a drop among them", snapshot.falling.size());
	for (const auto& drop : drops) {
		AsyncLog::InfoF(context, "[items] landed: id=%u %s", drop.id, drop.baseName.c_str());
		News::Note({.kind = News::Kind::Drop, .words = [id = drop.id] { return DropNow(id); }, .about = drop.id, .rank = Drops::Rank(drop, dropSpeech)});
	}
	for (const uint32_t id : g_drops.Unseen()) AsyncLog::InfoF(context, "[items] not said, for it was never seen to fall: id=%u", id);
	auto update = g_tracker.Tick(snapshot, g_speech && !uiOwnsSpeech && command == Command::None && !News::Waits(News::Kind::Nearby), g_sound, g_chests, g_doors, g_quests, shrines);
	if (Tutorial::QuietWorld()) ItemAudio::Silence();
	else if (loops) ItemAudio::Update(std::move(update.voices));
	if (!update.speech.empty()) {
		AsyncLog::InfoF(context, "[items] nearby: %s", update.speech.c_str());
		News::Note({.kind = News::Kind::Nearby, .words = [ids = std::move(update.named)] { return NearbyNow(ids); }});
	}
}
void Unregister() {
	GameSession::Unsubscribe(OnSession);
	if (g_input && g_context)
		for (auto handle : g_actions) (void)InputActions::Unregister(g_input, g_context, handle);
	g_actions.clear();
	ItemAudio::Stop();
	g_tracker.Reset();
	g_draft.Reset();
	g_input = nullptr; g_context = nullptr;
	g_supported = g_exitsSupported = g_boundariesSupported = false;
	g_speech = false; g_sound = g_exits = g_chests = g_quests = g_stash = true;
	g_gold = 0; g_drops.Reset(); g_suspended = true; g_stashOpen = false;
	g_turns = 0;
	g_lastPoll = g_entitiesRead = 0; g_command = Command::None; g_landmarks.clear(); g_containers.clear(); g_questObjects.clear(); g_shutDoors.clear(); g_shrines.clear();
	g_nearbyLabels.clear(); g_labelsUpdated = 0;
	g_loaderConfigChecked = 0; g_loaderConfigStamp = {}; GroundItemText::SetLoaderLabels({});
}
bool ShrineSounds() { return g_shrineSounds.load(); }
void SetShrineSounds(bool enabled) { g_shrineSounds = enabled; }
bool SecretDrafts() { return g_secretDrafts.load(); }
void SetSecretDrafts(bool enabled) { g_secretDrafts = enabled; }
bool DoorwaySounds() { return g_doorwaySounds.load(); }
void SetDoorwaySounds(bool enabled) { g_doorwaySounds = enabled; }
bool PadSounds() { return g_padSounds.load(); }
void SetPadSounds(bool enabled) { g_padSounds = enabled; }
bool OpenDoorSounds() { return g_openDoorSounds.load(); }
void SetOpenDoorSounds(bool enabled) { g_openDoorSounds = enabled; }
bool StepClicks() { return g_stepClicks.load(); }
void SetStepClicks(bool enabled) { g_stepClicks = enabled; }
bool StepBeep() { return g_stepBeep.load(); }
void SetStepBeep(bool beep) { g_stepBeep = beep; }
int StepInterval() { return g_stepInterval.load(); }
void SetStepInterval(int interval) {
	g_stepInterval = std::clamp(interval, 0, static_cast<int>(std::size(StepCounter::Intervals)) - 1);
	EntityModel::SetUnitsPerStep(g_distanceSteps ? StepCounter::Intervals[static_cast<size_t>(g_stepInterval.load())] : 0);
}
bool DistanceSteps() { return g_distanceSteps.load(); }
void SetDistanceSteps(bool enabled) {
	g_distanceSteps = enabled;
	SetStepInterval(g_stepInterval.load());
}
int DropSpeech() { return static_cast<int>(g_dropSpeech.load()); }
void SetDropSpeech(int level) { if (level >= 0 && level < static_cast<int>(Drops::Level::Count)) g_dropSpeech = static_cast<Drops::Level>(level); }
bool GoldSpeech() { return g_goldSpeech.load(); }
std::string GoldText(int amount) {
	char phrase[100]{};
	if (amount > 0) std::snprintf(phrase, sizeof(phrase), Strings::Current().goldPickedUp, amount);
	return phrase;
}
void GoldTold(int amount) { g_gold -= amount; }
void SetGoldSpeech(bool enabled) { g_goldSpeech = enabled; }

bool OwnsWorldLabel(std::string_view label) {
	return g_speech && !g_suspended && GetTickCount64() - g_labelsUpdated <= GroundItems::SnapshotExpiryMs
		&& GroundItems::MatchesLabel(label, g_nearbyLabels);
}

// For the keyboard's settings list (settings_list.h): the switch as it stands,
// and the same change the console command makes.
bool Enabled(Switch which) {
	return which == Switch::Speech ? g_speech : which == Switch::Sounds ? g_sound
		: which == Switch::Exits ? g_exits : which == Switch::Chests ? g_chests
		: which == Switch::Quests ? g_quests : which == Switch::Stash ? g_stash : g_doors;
}
void SetEnabled(Switch which, bool enabled) {
	g_command = which == Switch::Speech ? (enabled ? Command::SpeechOn : Command::SpeechOff)
		: which == Switch::Sounds ? (enabled ? Command::SoundOn : Command::SoundOff)
		: which == Switch::Exits ? (enabled ? Command::ExitsOn : Command::ExitsOff)
		: which == Switch::Chests ? (enabled ? Command::ChestsOn : Command::ChestsOff)
		: which == Switch::Quests ? (enabled ? Command::QuestsOn : Command::QuestsOff)
		: which == Switch::Stash ? (enabled ? Command::StashOn : Command::StashOff)
		: (enabled ? Command::DoorsOn : Command::DoorsOff);
}
bool Owes() { return g_drops.Waits(); }
}
