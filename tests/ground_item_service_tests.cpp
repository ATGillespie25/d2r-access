#include "ground_item_service.h"
#include "input_actions.h"
#include "doorways.h"
#include "drops.h"
#include "entity_cue_audio.h"
#include "ground_items.h"
#include "entity_layout.h"
#include "game_session.h"
#include "item_audio.h"
#include "level_memory.h"
#include "native_entities.h"
#include "native_ground_items.h"
#include "native_world.h"
#include "news_stand_in.h"
#include "act_watch.h"
#include "play_screen.h"
#include "screen_reader.h"
#include "test_support.h"
#include "zone_transitions.h"
#include <windows.h>
#include <vector>

using namespace D2RAccess;
namespace {
std::vector<D2RL::Lifecycle::GameplayEventListener> listeners;
D2RL::ConsoleCommandCallback console = nullptr;
std::vector<std::string> speech;
bool interrupted = false, supported = true, readable = true;
int removed = 0, reads = 0;
PlayScreen::State ui = PlayScreen::State::Playing;
GroundItems::Snapshot snapshot{1, {}, {{.id = 9, .position = {1, 1}, .name = "Poción", .baseName = "Poción"}}};
std::vector<GroundItems::Voice> voices;
std::vector<EntityModel::Entity> entities{{7, EntityModel::Kind::Npc, {2, 2}, "Kashya"},
	{20, EntityModel::Kind::Exit, {3, 3}, "Portal", 0, false, EntityModel::Category::Portal}};
bool includeBoundaries = false;
const std::vector<CollisionWorld::LevelExit> boundaries{{{4, 4}, 2}, {{80, 80}, 3}};
// A casket the predicate flagged, and a shrine it did not.
const EntityModel::Entity casket{30, EntityModel::Kind::Object, {2, 3}, "Ataúd", 0, true};
const EntityModel::Entity shrine{31, EntityModel::Kind::Object, {2, 4}, "Santuario", 0, false};
size_t Portals() { size_t n = 0; for (const auto& v : voices) n += v.sound == GroundItems::Sound::Portal; return n; }
size_t Zones() { size_t n = 0; for (const auto& v : voices) n += v.sound == GroundItems::Sound::ZoneTransition; return n; }
size_t Chests() { size_t n = 0; for (const auto& v : voices) n += v.sound == GroundItems::Sound::Chest; return n; }
size_t Count(GroundItems::Sound sound) { size_t n = 0; for (const auto& v : voices) n += v.sound == sound; return n; }
size_t Quests() { size_t n = 0; for (const auto& v : voices) n += v.sound == GroundItems::Sound::Quest; return n; }
auto RegisterListener(const D2RL::PluginContext*, const D2RL::Lifecycle::GameplayEventListener* listener, D2RL::Lifecycle::ListenerHandle* handle) noexcept -> D2RL::Lifecycle::Result {
	listeners.push_back(*listener); *handle = listeners.size(); return D2RL::Lifecycle::Result::Success;
}
auto UnregisterListener(const D2RL::PluginContext*, D2RL::Lifecycle::ListenerHandle) noexcept -> D2RL::Lifecycle::Result {
	++removed; return D2RL::Lifecycle::Result::Success;
}
const D2RL::LifecycleService lifecycle{.serviceSize = D2RL::LifecycleServiceSize, .serviceVersion = D2RL::LifecycleService::AbiVersion,
	.registerGameplayEventListener = RegisterListener, .unregisterGameplayEventListener = UnregisterListener};
auto Query(const D2RL::PluginContext*, D2RL::ServiceId id, uint32_t, const void** service) noexcept -> D2RL::ServiceQueryResult {
	if (id != D2RL::ServiceId::Lifecycle) return D2RL::ServiceQueryResult::Unavailable;
	*service = &lifecycle; return D2RL::ServiceQueryResult::Success;
}
bool RegisterCommand(const D2RL::PluginContext*, const D2RL::ConsoleCommandRegistration* command) noexcept { console = command->callback; return true; }
const D2RL::PluginApi api{.apiSize = D2RL::PluginApiSize, .registerConsoleCommand = RegisterCommand, .queryService = Query};
const D2RL::PluginContext context{.contextSize = sizeof(D2RL::PluginContext), .api = &api};
void Event(D2RL::Lifecycle::GameplayEventKind kind) {
	const D2RL::Lifecycle::GameplayEvent event{.structSize = D2RL::Lifecycle::GameplayEventSize, .kind = kind, .playerId = 42, .sessionGeneration = snapshot.session};
	for (const auto& listener : listeners) if (listener.kind == kind) listener.callback(&context, &event, nullptr);
}
void Tick(bool owns = false) {
	// Sleep's timer resolution can wake before the service's GetTickCount64 deadline.
	const uint64_t deadline = GetTickCount64() + GroundItems::PollMs;
	while (GetTickCount64() < deadline) Sleep(1);
	GroundItemService::Tick(&context, owns);
}
// Flips a switch as the settings list does: "on" and "off" are the item speech, "exits-off" the exit loops.
void Command(const std::string& text) {
	using Switch = GroundItemService::Switch;
	const auto dash = text.rfind('-');
	const std::string name = dash == std::string::npos ? "" : text.substr(0, dash);
	const Switch which = name == "sound" ? Switch::Sounds : name == "exits" ? Switch::Exits : name == "chests" ? Switch::Chests
		: name == "doors" ? Switch::Doors : name == "quests" ? Switch::Quests : name == "stash" ? Switch::Stash : Switch::Speech;
	GroundItemService::SetEnabled(which, text.ends_with("on")); Tick();
}
}
namespace { int purse = -1; }
namespace D2RAccess::InputActions {
D2RL::Input::Result Register(const D2RL::InputService* input, const D2RL::PluginContext* plugin, const D2RL::Input::ActionRegistration* action, D2RL::Input::ActionHandle* handle) { return input->registerAction(plugin, action, handle); }
D2RL::Input::Result Unregister(const D2RL::InputService* input, const D2RL::PluginContext* plugin, D2RL::Input::ActionHandle handle) { return input->unregisterAction(plugin, handle); }
}
namespace D2RAccess::NativeGroundItems {
bool Initialize(const D2RL::PluginContext*) { return supported; }
bool Read(uint32_t player, uint64_t session, GroundItems::Snapshot& result) {
	++reads; Check(player == 42 && session == snapshot.session, "reader uses active lifecycle identity"); result = snapshot; return readable;
}
int PlayerGold() noexcept { return purse; }
}
namespace D2RAccess::NativeEntities {
bool Initialize(const D2RL::PluginContext*) { return supported; }
bool Read(uint32_t player, uint64_t session, std::vector<EntityModel::Entity>& result, const Reach& reach) {
	Check(!reach.distantExits, "proximity loops never request unloaded exit presets");
	Check(!reach.wholeLevel, "proximity loops keep to the rooms around the player");
	Check(!reach.levelBearings, "proximity loops do not use approximate area bearings");
	Check(player == 42 && session == snapshot.session, "exit reader uses active lifecycle identity");
	result = entities;
	return readable;
}
bool ReadLayout(uint32_t player, bool neighbours, NativeLevelExits::Layout& layout) {
	Check(player == 42 && neighbours, "boundary reader requests neighbouring level rooms");
	layout.level = 1;
	return readable;
}
bool CountContainerRows(size_t& rows, size_t& total) {
	rows = EntityLayout::ContainerRowCount;
	total = EntityLayout::ObjectRowCount;
	return readable;
}
}
namespace D2RAccess::NativeWorld {
bool Initialize(const D2RL::PluginContext*) { return true; }
bool Read(uint32_t player, uint64_t session, int level, CollisionWorld::World& result, Diagnostics*) {
	Check(player == 42 && session == snapshot.session && level == 0,
		"boundary reader uses active player and bootstraps the native level");
	result.level = 1;
	result.player = {snapshot.player.x, snapshot.player.y};
	return readable;
}
}
namespace D2RAccess::ZoneTransitions {
std::vector<CollisionWorld::LevelExit> Find(const CollisionWorld::World& world, const NativeLevelExits::Layout& layout, double, const std::vector<CollisionWorld::LevelExit>&) {
	Check(world.level == static_cast<int>(layout.level), "boundary finder receives matching world and layout");
	return includeBoundaries ? boundaries : std::vector<CollisionWorld::LevelExit>{};
}
}
namespace D2RAccess::InventoryCursor { std::optional<uint32_t> HeldItemId(const D2RL::PluginContext*) { return 0; } }
namespace D2RAccess::EntityCueAudio { void Play(Sound, Placement) {} }
namespace D2RAccess::ItemAudio {
bool Start(const D2RL::PluginContext*) { return true; }
void Update(std::vector<GroundItems::Voice> value) { voices = std::move(value); }
void Silence() { voices.clear(); }
void Stop() { voices.clear(); }
bool Available() { return true; }
void PlayStep(GroundItems::Sound) {}
}
namespace D2RAccess::LevelMemory {
LevelRoute::Destination PadLeads(const CollisionWorld::World&, const EntityModel::Entity&) { return LevelRoute::Destination::Unknown; }
}
namespace D2RAccess::Doorways { std::vector<Rooms::Doorway> Find(const CollisionWorld::World&, const std::vector<EntityModel::Entity>&) { return {}; } }
namespace D2RAccess::PlayScreen { bool InPlay() { return ui == State::Playing; } }
bool pursuing = false;
namespace D2RAccess::OwnDropsService { bool Had(uint32_t) { return false; } }
namespace D2RAccess::ActWatch { bool PursuesGold() { return pursuing; } }
std::vector<std::string> openPanels;
namespace D2RAccess::PanelState { const std::vector<std::string>& OpenPanels() { return openPanels; } }
namespace D2RAccess::News { void Heard(Kind, const std::string& text) { speech.push_back(text); interrupted = false; } }
namespace D2RAccess::ScreenReader {
void Speak(std::string_view text, bool interrupt) { speech.emplace_back(text); interrupted = interrupt; }
void Lead(std::string_view text) { Speak(text, false); }
}
// What a player with no settings of their own hears of what lies about, without pressing a key (the owner, 2026-12-29:
// the sounds for enemies and loot stay).
void Defaults() {
	using GroundItemService::Switch;
	for (const auto which : {Switch::Sounds, Switch::Exits, Switch::Chests, Switch::Doors, Switch::Quests, Switch::Stash})
		Check(GroundItemService::Enabled(which), "loot, exits, chests, doors, quest objects and the stash sound by default");
	Check(!GroundItemService::Enabled(Switch::Speech), "and items walked past are not said");
	Check(GroundItemService::ShrineSounds() && GroundItemService::PadSounds() && GroundItemService::DoorwaySounds() && GroundItemService::SecretDrafts(),
		"so do shrines, teleport pads, doorways and secret doors");
}

int main() {
	Defaults();
	using K = D2RL::Lifecycle::GameplayEventKind;
	Check(GameSession::Register(&context) && GroundItemService::Register(&context), "loot service subscribes to the game session");
	Tick(); Check(reads == 0 && voices.empty(), "front end never reads world pointers");
	Event(K::GameJoined); Tick(); Check(reads == 0, "loading waits for local player ready");
	Event(K::LocalPlayerReady); Tick();
	Check(voices.size() == 2 && Portals() == 1 && speech.empty(), "as it starts, items walked past are heard, not said");
	Command("on"); speech.clear(); Event(K::LevelChanged); Tick();
	Check(voices.size() == 2 && Portals() == 1 && speech.size() == 1 && !interrupted, "nearby item and exit create spatial sources and noninterrupting speech");
	Check(speech[0] == "Poción", "exits are never spoken by the proximity reader");
	Check(GroundItemService::OwnsWorldLabel("Poción"), "nearby world tooltip defers to the proximity announcement");
	Check(!GroundItemService::OwnsWorldLabel("Charsi"), "NPC labels are not suppressed");
	speech.clear(); Tick(); Check(speech.empty(), "continuous updates do not repeat the item");
	EntityModel::Entity tree{70, EntityModel::Kind::Object, {3, 4}, "Árbol de Inifuss"};
	tree.questObject = true;
	EntityModel::Entity questChest{71, EntityModel::Kind::Object, {4, 4}, "Cofre", 0, true};
	questChest.questObject = true;
	entities.push_back(tree); entities.push_back(questChest);
	Command("sound-on"); speech.clear(); Tick();
	Check(Quests() == 2 && Chests() == 0 && speech.empty(), "tree and quest chest use quest audio without duplicate chest sound or speech");
	Command("chests-off"); Check(Quests() == 2, "quest interactables remain audible with container sounds disabled");
	Command("exits-off"); Check(Quests() == 2 && Portals() == 0, "quest interactables remain audible with exit sounds disabled");
	Command("sound-off"); Check(Quests() == 2, "quest objects keep sounding with item sounds disabled");
	Command("quests-off"); Check(voices.empty(), "quest object switch silences both quest objects");
	Command("quests-on"); Check(Quests() == 2, "enabling quest object sounds refreshes them without items, exits or containers");
	Command("sound-on");
	for (auto state : {PlayScreen::State::Dialogue, PlayScreen::State::Paused, PlayScreen::State::Inactive, PlayScreen::State::Unavailable}) {
		ui = state; Tick(); Check(voices.empty(), "quest sounds obey dialogue, pause, focus and unavailable UI gates");
	}
	ui = PlayScreen::State::Playing; Tick(true);
	Check(Quests() == 2, "nonpausing menus retain quest sounds");
	Event(K::LevelChanged); Check(voices.empty(), "level transition immediately silences quest audio");
	entities.pop_back(); entities.pop_back(); Tick();
	Check(Quests() == 0, "used or unloaded quest objects leave no cached voices after a level transition");
	entities.push_back(tree); Command("sound-on"); Check(Quests() == 1, "unused tree can be found again");
	entities.pop_back(); Sleep(static_cast<DWORD>(GroundItems::ExitRefreshMs)); Tick();
	Check(Quests() == 0, "using a tree removes its sound on the native refresh");
	Command("exits-on"); Command("chests-on"); speech.clear();
	for (auto state : {PlayScreen::State::Dialogue, PlayScreen::State::Paused, PlayScreen::State::Inactive, PlayScreen::State::Unavailable}) {
		ui = state; Tick(); Check(voices.empty() && !GroundItemService::OwnsWorldLabel("Poción"), "dialogue, pause, lost focus and missing UI silence loot cues");
	}
	ui = PlayScreen::State::Playing; Tick(); Check(voices.size() == 2 && speech.empty(), "resume restores audio without repeating stationary loot");
	snapshot.items[0].id = 10; Tick(true);
	Check(voices.size() == 2 && speech.empty(), "nonpausing inventory retains cues but does not compete with menu speech");
	Tick(); Check(speech.size() == 1, "closing nonpausing menu permits newly nearby speech");
	Command("sound-off"); Check(voices.size() == 1 && Portals() == 1, "sound toggle immediately cancels item sources but keeps the exit loop");
	speech.clear(); snapshot.items[0].id = 11; News::waits = true; Tick();
	Check(speech.empty(), "the next one waits while the last is still to be said");
	News::waits = false; Tick();
	Check(voices.size() == 1 && speech.size() == 1, "speech works with item loops disabled");
	Command("sound-on"); Check(voices.size() == 2, "loops can be reenabled");
	Command("exits-off"); Check(voices.size() == 1 && Portals() == 0, "exit loops toggle independently of item loops");
	Command("exits-on"); Check(voices.size() == 2 && Portals() == 1, "exit loops can be reenabled");
	// Containers: the same unit read feeds them, they never speak, and they have
	// their own switch.
	entities.push_back(casket); entities.push_back(shrine);
	Sleep(static_cast<DWORD>(GroundItems::ExitRefreshMs)); speech.clear(); Tick();
	Check(voices.size() == 3 && Chests() == 1, "a container loops, and the shrine beside it does not");
	Check(speech.empty(), "containers are never spoken");
	const int beforeContainers = reads;
	Command("chests-off");
	Check(Chests() == 0 && Portals() == 1 && voices.size() == 2, "the container switch leaves items and exits alone");
	Command("chests-on"); Sleep(static_cast<DWORD>(GroundItems::ExitRefreshMs)); Tick();
	Check(Chests() == 1, "container loops can be reenabled");
	Check(reads > beforeContainers, "and the world is still read");
	Command("sound-off"); Command("exits-off"); Command("off");
	Sleep(static_cast<DWORD>(GroundItems::ExitRefreshMs)); speech.clear(); Tick();
	Check(voices.size() == 1 && Chests() == 1 && speech.empty(), "container loops survive on their own with everything else off");
	Command("chests-off"); Tick();
	Check(voices.empty(), "with every cue off the service falls silent");
	Command("on"); Command("sound-on"); Command("exits-on"); Command("chests-on");
	entities.pop_back(); entities.pop_back();
	Sleep(static_cast<DWORD>(GroundItems::ExitRefreshMs)); Tick();
	Check(Chests() == 0, "an opened container disappears from the unit read and its loop stops");
	// Shut doors loop by the sound the game gives them, under their own switch;
	// a dead body the player can loot uses the corpse loop, not the chest one.
	EntityModel::Entity gate{34, EntityModel::Kind::Object, {3, 2}, "Puerta"};
	gate.shutDoor = Generated::DoorSound::Metal;
	EntityModel::Entity rogue{35, EntityModel::Kind::Object, {3, 4}, "Arpía muerta", 0, true};
	rogue.corpse = true;
	entities.push_back(gate); entities.push_back(rogue);
	Sleep(static_cast<DWORD>(GroundItems::ExitRefreshMs)); speech.clear(); Tick();
	Check(Count(GroundItems::Sound::MetalDoor) == 1 && Count(GroundItems::Sound::Corpse) == 1 && Chests() == 0 && speech.empty(),
		"a shut iron gate loops the metal door sound and a dead rogue the corpse sound, neither spoken");
	EntityModel::Entity rack{36, EntityModel::Kind::Object, {4, 3}, "Estante de armas", 0, true};
	rack.weaponRack = true;
	entities.push_back(rack);
	Sleep(static_cast<DWORD>(GroundItems::ExitRefreshMs)); Tick();
	Check(Count(GroundItems::Sound::WeaponRack) == 1 && Chests() == 0, "a weapon rack loops its own sound, not the chest one");
	Command("chests-off");
	Check(Count(GroundItems::Sound::WeaponRack) == 0, "and follows the container switch");
	Command("chests-on");
	entities.pop_back();
	// The stash is a fixed place: it loops its own sound with the exits, under a switch of its own.
	entities.push_back({37, EntityModel::Kind::Object, {4, 4}, "Alijo", 703, false, EntityModel::Category::Stash});
	Sleep(static_cast<DWORD>(GroundItems::ExitRefreshMs)); speech.clear(); Tick();
	Check(Count(GroundItems::Sound::Stash) == 1 && Chests() == 0 && speech.empty(), "the stash loops its own sound, unspoken");
	const size_t beforeStash = voices.size();
	openPanels = {"BankExpansionLayout"}; Tick();
	Check(Count(GroundItems::Sound::Stash) == 0 && voices.size() == beforeStash - 1, "an open stash silences only its own loop");
	openPanels = {"BankOriginalLayout"}; Tick();
	Check(Count(GroundItems::Sound::Stash) == 0, "the classic stash layout counts too");
	openPanels.clear(); Tick();
	Check(Count(GroundItems::Sound::Stash) == 1, "closing the stash brings its loop back");
	Command("exits-off");
	Check(Count(GroundItems::Sound::Stash) == 1 && Portals() == 0, "the exit switch leaves the stash alone");
	Command("stash-off");
	Check(Count(GroundItems::Sound::Stash) == 0, "the stash switch silences the stash");
	Command("exits-on");
	Check(Count(GroundItems::Sound::Stash) == 0 && Portals() == 1, "and only the stash");
	Command("stash-on");
	Check(Count(GroundItems::Sound::Stash) == 1, "the stash loop can be reenabled");
	entities.pop_back();
	Sleep(static_cast<DWORD>(GroundItems::ExitRefreshMs)); Tick();
	Command("doors-off");
	Check(Count(GroundItems::Sound::MetalDoor) == 0 && Count(GroundItems::Sound::Corpse) == 1, "the door switch leaves containers alone");
	Command("doors-on"); Sleep(static_cast<DWORD>(GroundItems::ExitRefreshMs)); Tick();
	Check(Count(GroundItems::Sound::MetalDoor) == 1, "door loops can be reenabled");
	auto& shut = entities[entities.size() - 2];
	shut.shutDoor = Generated::DoorSound::Gate; Sleep(static_cast<DWORD>(GroundItems::ExitRefreshMs)); Tick();
	Check(Count(GroundItems::Sound::WoodenDoor) == 1, "the game's great-door gate sound maps to the wooden loop");
	shut.shutDoor = Generated::DoorSound::Slime; Sleep(static_cast<DWORD>(GroundItems::ExitRefreshMs)); Tick();
	Check(Count(GroundItems::Sound::SlimeDoor) == 1, "a slime door has its own loop");
	entities[entities.size() - 2].shutDoor = Generated::DoorSound::None;
	Sleep(static_cast<DWORD>(GroundItems::ExitRefreshMs)); Tick();
	Check(Count(GroundItems::Sound::MetalDoor) == 0, "an opened door falls silent");
	entities.pop_back(); entities.pop_back();
	// An unread quest tome loops the scroll cue with the quest objects; reading it silences it.
	EntityModel::Entity tome{36, EntityModel::Kind::Object, {3, 3}, "El tomo mohoso"};
	tome.unreadTome = true;
	entities.push_back(tome);
	Sleep(static_cast<DWORD>(GroundItems::ExitRefreshMs)); speech.clear(); Tick();
	Check(Count(GroundItems::Sound::Scroll) == 1 && Quests() == 0 && speech.empty(), "an unread tome loops the scroll sound, unspoken");
	Command("quests-off"); Check(Count(GroundItems::Sound::Scroll) == 0, "the quest object switch covers tomes like other quest objects");
	Command("quests-on"); Check(Count(GroundItems::Sound::Scroll) == 1, "and brings them back");
	entities.back().unreadTome = false;
	Sleep(static_cast<DWORD>(GroundItems::ExitRefreshMs)); Tick();
	Check(Count(GroundItems::Sound::Scroll) == 0, "a read tome falls silent");
	entities.pop_back();
	entities.push_back({21, EntityModel::Kind::Exit, {4, 3}, "Waypoint", 0, false, EntityModel::Category::Waypoint});
	entities.push_back({22, EntityModel::Kind::Exit, {5, 4}, "Stairs", 701, false, EntityModel::Category::Exit});
	includeBoundaries = true;
	Sleep(static_cast<DWORD>(GroundItems::ExitRefreshMs)); Tick();
	Check(voices.size() == 5 && Portals() == 3 && Zones() == 1,
		"interactive dungeon stairs, portals and waypoints use portal audio; only the walkable crossing uses zone audio");
	entities.push_back({26, EntityModel::Kind::Exit, {4, 4}, "Blood Moor warp", 702,
		false, EntityModel::Category::Exit, 2});
	Sleep(static_cast<DWORD>(GroundItems::ExitRefreshMs)); Tick();
	Check(voices.size() == 5 && Portals() == 4 && Zones() == 0,
		"an interactive warp replaces the coincident synthetic boundary with one portal cue");
	entities.pop_back();
	Command("exits-off");
	Check(voices.size() == 1 && Portals() == 0 && Zones() == 0, "the exit switch silences zone and portal loops together");
	Command("exits-on");
	Check(voices.size() == 5 && Portals() == 3 && Zones() == 1, "the exit switch restores portal and walking-transition loops");
	snapshot.player = {79, 79}; Tick();
	Check(voices.size() == 1 && Zones() == 1, "a distant border is silent until the player comes within the loop radius");
	snapshot.player = {0, 0};
	includeBoundaries = false;
	entities.pop_back(); entities.pop_back();
	Sleep(static_cast<DWORD>(GroundItems::ExitRefreshMs)); Tick();
	Check(voices.size() == 2 && Zones() == 0 && Portals() == 1, "leaving the boundary removes its zone loop on refresh");
	speech.clear();
	Command("off"); snapshot.items[0].id = 12; speech.clear(); Tick();
	Check(voices.size() == 2 && speech.empty(), "loops work with proximity speech disabled");
	purse = 100; Tick(); Check(speech.empty(), "the gold a player has is no news");
	purse = 104; Tick(); Check(speech.size() == 1 && speech[0] == GroundItemService::GoldText(4), "gold walked over is told by its sum");
	speech.clear(); GroundItemService::GoldTold(3); purse = 107; Tick(); Check(speech.empty(), "what the act key told of is not told again, though the purse had not shown it yet");
	purse = 112; Tick(); Check(speech.size() == 1 && speech[0] == GroundItemService::GoldText(5), "the next is told by itself");
	speech.clear(); pursuing = true; purse = 116; Tick(); Check(speech.empty(), "gold is kept back while a pile is gone for");
	GroundItemService::GoldTold(4); pursuing = false; Tick(); Check(speech.empty(), "and the pile's own line has told it");
	speech.clear(); purse = -1;
	readable = false; Tick(); Check(voices.empty(), "failed native snapshot clears audio"); readable = true;
	Event(K::GameLeft); const int before = reads; Tick(); Check(voices.empty() && reads == before, "leaving a game stops all native reads and loops");
	Command("on"); snapshot.session++; Event(K::GameJoined); Event(K::LocalPlayerReady); speech.clear(); Tick();
	Check(voices.size() == 2 && speech.size() == 1, "new session does not inherit speech suppression or stale voices");
	snapshot.items.clear(); Tick(); Check(voices.size() == 1 && Portals() == 1, "pickup removes its live source on the next snapshot");
	entities.clear(); Sleep(static_cast<DWORD>(GroundItems::ExitRefreshMs)); Tick(); Check(voices.empty(), "a closed portal stops its loop on the next exit refresh");
	// Each kind of loop sounds with every other switch off.
	for (const char* off : {"off", "sound-off", "exits-off", "chests-off", "doors-off", "quests-off", "stash-off"}) Command(off);
	GroundItemService::SetDropSpeech(static_cast<int>(Drops::Level::Off)); GroundItemService::SetDoorwaySounds(false); GroundItemService::SetSecretDrafts(false);
	GroundItemService::SetShrineSounds(false);
	EntityModel::Entity pad{40, EntityModel::Kind::Object, {3, 3}, "Portal"};
	pad.padClass = 192;
	EntityModel::Entity blessing{41, EntityModel::Kind::Object, {3, 4}, "Santuario"};
	blessing.category = EntityModel::Category::Shrine;
	entities = {pad, blessing};
	Sleep(static_cast<DWORD>(GroundItems::ExitRefreshMs)); Tick();
	Check(voices.size() == 1 && Count(GroundItems::Sound::PadNew) == 1, "a teleport pad sounds with every other loop off");
	GroundItemService::SetPadSounds(false); GroundItemService::SetShrineSounds(true);
	Sleep(static_cast<DWORD>(GroundItems::ExitRefreshMs)); Tick();
	Check(voices.size() == 1 && Count(GroundItems::Sound::Shrine) == 1, "and so does a shrine");
	GroundItemService::SetShrineSounds(false); Tick();
	Check(voices.empty(), "with the last one off it is quiet");
	GroundItemService::Unregister(); Check(voices.empty(), "unload ends the audio");
	Passed();
}
