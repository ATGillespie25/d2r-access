#include "entity_cue_service.h"
#include "entity_cue_audio.h"
#include "entity_model.h"
#include "game_session.h"
#include "native_attack.h"
#include "native_entities.h"
#include "native_hover.h"
#include "native_world.h"
#include "mod_config.h"
#include "play_screen.h"
#include "screen_reader.h"
#include "test_support.h"

#include <windows.h>
#include <cstring>
#include <string>
#include <vector>

using namespace D2RAccess;
namespace {
std::vector<D2RL::Lifecycle::GameplayEventListener> listeners;
D2RL::ConsoleCommandCallback console = nullptr;
std::vector<std::string> speech;
std::vector<EntityModel::Entity> entities{{.id = 7, .kind = EntityModel::Kind::Npc, .position = {1, -1}, .name = "Kashya"}};
bool playing = true, worldReadable = true, entitiesReadable = true, nativeReady = true;
bool audioStartSucceeds = true, audioReady = true;
int worldReads = 0, entityReads = 0, starts = 0, stops = 0, silences = 0;
int expectedLevel = 0;
uint64_t session = 1;
struct Played { EntityCueAudio::Sound sound; EntityCueAudio::Placement place; };
std::vector<Played> plays;

auto RegisterListener(const D2RL::PluginContext*, const D2RL::Lifecycle::GameplayEventListener* listener,
	D2RL::Lifecycle::ListenerHandle* handle) noexcept -> D2RL::Lifecycle::Result {
	listeners.push_back(*listener); *handle = listeners.size(); return D2RL::Lifecycle::Result::Success;
}
auto UnregisterListener(const D2RL::PluginContext*, D2RL::Lifecycle::ListenerHandle) noexcept -> D2RL::Lifecycle::Result {
	return D2RL::Lifecycle::Result::Success;
}
const D2RL::LifecycleService lifecycle{.serviceSize = D2RL::LifecycleServiceSize,
	.serviceVersion = D2RL::LifecycleService::AbiVersion, .registerGameplayEventListener = RegisterListener,
	.unregisterGameplayEventListener = UnregisterListener};
auto Query(const D2RL::PluginContext*, D2RL::ServiceId id, uint32_t, const void** service) noexcept -> D2RL::ServiceQueryResult {
	if (id != D2RL::ServiceId::Lifecycle) return D2RL::ServiceQueryResult::Unavailable;
	*service = &lifecycle; return D2RL::ServiceQueryResult::Success;
}
bool RegisterCommand(const D2RL::PluginContext*, const D2RL::ConsoleCommandRegistration* registration) noexcept {
	console = registration->callback; return true;
}
const D2RL::PluginApi api{.apiSize = D2RL::PluginApiSize, .registerConsoleCommand = RegisterCommand, .queryService = Query};
const D2RL::PluginContext context{.contextSize = sizeof(D2RL::PluginContext), .api = &api};

void Event(D2RL::Lifecycle::GameplayEventKind kind, int level = 0) {
	const D2RL::Lifecycle::GameplayEvent event{.structSize = D2RL::Lifecycle::GameplayEventSize, .kind = kind,
		.playerId = 42, .sessionGeneration = session, .currentValue = level};
	for (const auto& listener : listeners) if (listener.kind == kind) listener.callback(&context, &event, nullptr);
}
// "status" and the attack modes are the console's; "npc-on" and the like flip a switch as the settings list does.
void Command(const char* word) {
	using Cue = EntityCueService::Cue;
	const std::string_view text(word);
	if (text == "status" || text.starts_with("attack-")) {
		D2RL::ConsoleCommandContext command{}; command.plugin = &context; command.args = word;
		command.argsLength = static_cast<uint32_t>(std::strlen(word));
		Check(console(nullptr, &command, nullptr) == D2RL::ConsoleCommandResult::Handled, "entity cue command accepted");
	} else {
		const auto dash = text.rfind('-');
		const auto name = dash == std::string_view::npos ? std::string_view{} : text.substr(0, dash);
		EntityCueService::SetEnabled(name == "npc" ? Cue::Npcs : name == "enemy" ? Cue::Enemies : name == "ranged" ? Cue::Ranged
			: name == "ordinary" ? Cue::Ordinary : name == "reach" ? Cue::Reach : name == "crosshair" ? Cue::Crosshair : Cue::All,
			text.ends_with("on"));
	}
	EntityCueService::Tick(&context);
}
void Poll() {
	const uint64_t deadline = GetTickCount64() + 100;
	while (GetTickCount64() < deadline) Sleep(1);
	EntityCueService::Tick(&context);
}
}

namespace D2RAccess::NativeWorld {
bool Initialize(const D2RL::PluginContext*) { return nativeReady; }
bool Read(uint32_t player, uint64_t generation, int level, CollisionWorld::World& world, Diagnostics*) {
	++worldReads;
	Check(player == 42 && generation == session && level == expectedLevel, "world read uses current lifecycle identity and level");
	world.player = {0, 0}; world.level = level; world.session = generation;
	return worldReadable;
}
}
namespace D2RAccess::NativeEntities {
bool Initialize(const D2RL::PluginContext*) { return nativeReady; }
UsableCorpses LastUsableCorpses() { return {}; }
std::optional<uint32_t> LastPlayerClass() { return std::nullopt; }
bool Read(uint32_t player, uint64_t generation, std::vector<EntityModel::Entity>& output, const Reach& reach) {
	++entityReads;
	Check(player == 42 && generation == session && !reach.distantExits && !reach.levelBearings,
		"entity cues read live nearby units for the current player");
	output = entities; return entitiesReadable;
}
}
namespace D2RAccess::EntityModel {
bool LineOfSight(const CollisionWorld::World&, CollisionWorld::Position, CollisionWorld::Position) { return true; }
std::string DistancePhrase(double distance, const Settings&, const Strings::Table&) { return std::to_string(static_cast<int>(distance)) + " steps"; }
}
int loadoutReads = 0;
namespace D2RAccess::NativeAttack {
std::optional<AttackReach::Loadout> ReadLoadout(const D2RL::PluginContext*) { ++loadoutReads; return AttackReach::Loadout{}; }
}
namespace D2RAccess::ModConfig { EntityCueSettings ReadEntityCues(const D2RL::PluginContext*) { return {}; } }
namespace D2RAccess::PlayScreen { bool InPlay() { return playing; } }
std::optional<NativeHover::Target> hovered;
namespace D2RAccess::NativeHover { std::optional<Target> Read() noexcept { return hovered; } }
namespace D2RAccess::EntityCueAudio {
bool Start(const D2RL::PluginContext*, double, double, double) { ++starts; return audioStartSucceeds; }
void Play(Sound sound, Placement place) { plays.push_back({sound, place}); }
void Silence() { ++silences; }
void Stop() { ++stops; }
bool Available() { return audioReady; }
}
namespace D2RAccess::ScreenReader { void Speak(std::string_view text, bool) { speech.emplace_back(text); } }

// What a player with no settings of their own hears of enemies and corpses, without pressing a key (the owner, 2026-12-29:
// the sounds for enemies and loot stay). Townsfolk are the only ones off.
void Defaults() {
	using EntityCueService::Cue;
	for (const auto cue : {Cue::All, Cue::Enemies, Cue::Ranged, Cue::Ordinary, Cue::Reach, Cue::Crosshair})
		Check(EntityCueService::Enabled(cue), "every enemy cue is on by default");
	Check(!EntityCueService::Enabled(Cue::Npcs), "townsfolk and other players make no sound by default");
	Check(EntityCueService::CorpseCue() && EntityCueService::OwnCorpseCue() && EntityCueService::NpcAlerts(), "corpses and the quest bell sound by default");
	Check(EntityCueService::CorpseRepeatLevel() == 3, "corpses repeat as they did");
	const EntityCues::Settings pace;
	Check(pace.onScreen && pace.maxVoices == 6 && pace.nearIntervalMs == 150 && pace.farIntervalMs == 600 && pace.gapMs == 100, "with as many voices, as fast");
}

int main() {
	Defaults();
	using Kind = D2RL::Lifecycle::GameplayEventKind;
	Check(!EntityCueService::Register(&context), "without the game's events there is nothing to cue");
	EntityCueService::Unregister(); starts = stops = silences = 0;
	Check(GameSession::Register(&context) && EntityCueService::Register(&context) && starts == 1,
		"service subscribes to the game and starts its audio worker once");
	EntityCueService::Tick(&context);
	Check(worldReads == 0 && plays.empty(), "front end never reads native game state");
	Event(Kind::LocalPlayerReady);
	Command("npc-on"); // off at first
	EntityCueService::Tick(&context);
	Check(plays.size() == 1 && plays.back().sound == EntityCueAudio::Sound::Npc,
		"nearby NPC produces a cue after local player ready");
	Check(plays.back().place.right > 0 && plays.back().place.front == 0,
		"NPC cue uses the fixed screen direction");
	const int sampled = worldReads;
	EntityCueService::Tick(&context);
	EntityCueService::Tick(&context);
	Check(worldReads == sampled, "repeated UI ticks do not rescan the world before the cadence");

	playing = false;
	const int beforePause = silences;
	EntityCueService::Tick(&context);
	Check(silences == beforePause + 1 && worldReads == sampled, "pause silences the active cue before another native read");
	EntityCueService::Tick(&context);
	Check(silences == beforePause + 1, "paused UI ticks do not flood the audio worker");
	playing = true;
	Poll();
	Check(plays.size() == 2, "resuming gameplay rearms the NPC cue");

	worldReadable = false;
	const int beforeFailure = silences;
	Poll();
	Check(silences == beforeFailure + 1 && entityReads < worldReads,
		"failed world read silences immediately and skips unit read");
	worldReadable = true;
	entitiesReadable = false;
	Poll();
	Check(plays.size() == 2, "failed unit read cannot play a stale NPC cue");
	entitiesReadable = true;
	Poll();
	Check(plays.size() == 3, "recovered native reads rearm the cue");

	const int beforeOff = silences;
	Command("off");
	Check(silences == beforeOff + 1, "off cancels active cue immediately");
	const int beforeDisabled = worldReads;
	Poll();
	Check(worldReads == beforeDisabled && plays.size() == 3, "disabled feature does not read or play");
	Command("on");
	Poll();
	Check(plays.size() == 4, "on resumes an available NPC cue");
	Command("npc-off");
	Poll();
	Check(plays.size() == 4, "NPC category switch suppresses only NPC cues");
	Check(!speech.empty() && speech.back().find("NPC cues off") != std::string::npos,
		"NPC category state remains readable through the shared speech sink");
	Check(speech.back() == "NPC cues off", "a change says only the switch it changed, not every cue");
	Command("npc-on");
	Poll();
	Check(plays.size() == 5, "NPC cues can be restored without changing the independent announcer");

	expectedLevel = 12;
	const int beforeLevel = silences;
	Event(Kind::LevelChanged, expectedLevel);
	Check(silences == beforeLevel + 1, "level transition cancels any queued cue at the event boundary");
	EntityCueService::Tick(&context);
	Check(plays.size() == 6, "new level resets cadence and reads the new level identity");
	Event(Kind::GameLeft);
	const int beforeLeft = worldReads;
	Poll();
	Check(worldReads == beforeLeft, "leaving the game blocks world reads");
	++session; expectedLevel = 0;
	Event(Kind::GameJoined); Event(Kind::LocalPlayerReady);
	EntityCueService::Tick(&context);
	Check(plays.size() == 7, "new game session starts a fresh cue cadence");

	Check(loadoutReads > 0 && EntityCueService::CurrentReach() == AttackReach::Settings{}.meleeReach,
		"the attack reach is published from the loadout");
	const int loadouts = loadoutReads;
	EntityCueService::Tick(&context);
	Check(loadoutReads == loadouts, "the loadout is not reread on every tick");
	entities = {{.id = 9, .kind = EntityModel::Kind::Enemy, .position = {1, 1}, .name = "Zombi"}};
	Poll();
	Check(plays.back().sound == EntityCueAudio::Sound::Reach && plays.back().place.right == 0,
		"an enemy coming within reach pings once, toward it");
	Poll();
	Check(plays.back().sound == EntityCueAudio::Sound::Ordinary, "then the ordinary enemy growls where it stands");
	Poll();
	Check(plays.back().sound != EntityCueAudio::Sound::Reach, "the ping is not repeated while the enemy stays in reach");
	Command("reach-off");
	Check(speech.back() == "Attack reach cue off", "switching the ping off says only that");
	Command("status");
	Check(speech.back().find("Attack reach cue off") != std::string::npos
		&& speech.back().find("Melee reach, 3 steps, automatic") != std::string::npos,
		"status names the reach cue, the reach and how it was chosen");
	Poll();
	Check(plays.back().sound == EntityCueAudio::Sound::Ordinary, "with the ping off the growl continues");
	Command("ordinary-off");
	const auto quiet = plays.size();
	Poll(); Poll();
	Check(plays.size() == quiet, "ordinary enemy cues can be switched off on their own");
	Command("attack-ranged");
	Check(EntityCueService::CurrentReach() == AttackReach::Settings{}.rangedReach
		&& speech.back().find("Ranged reach, 15 steps, set by hand") != std::string::npos,
		"a fixed ranged mode overrides the melee loadout at once");
	Check(!EntityCueService::NamingReach(), "a ranged attack names whatever the auto-target picks, at any distance");
	Command("attack-melee");
	Check(EntityCueService::NamingReach() == EntityCueService::CurrentReach(), "a melee attack names only what it reaches");
	hovered = NativeHover::Target{1, 9};
	Poll();
	Check(plays.back().sound == EntityCueAudio::Sound::Sight && plays.back().place.right == 0,
		"the game's target landing on an enemy beeps, toward it");
	const auto locked = plays.size();
	Poll();
	Check(plays.size() == locked, "the same target held beeps once");
	Command("crosshair-off");
	Check(speech.back() == "Crosshair beep off", "switching the beep off says only that");
	hovered.reset(); Poll(); hovered = NativeHover::Target{1, 9}; Poll();
	Check(plays.size() == locked, "with the beep off a new lock is silent");
	Command("crosshair-on"); hovered.reset();
	Command("attack-auto"); Command("reach-on"); Command("ordinary-on");
	entities = {{.id = 7, .kind = EntityModel::Kind::Npc, .position = {1, -1}, .name = "Kashya"}};
	Poll();
	Check(plays.back().sound == EntityCueAudio::Sound::Npc, "restored settings return to the town NPC cue");

	audioReady = false;
	const int beforeNoAudio = worldReads;
	Poll(); Command("status");
	Check(worldReads == beforeNoAudio && speech.back().find("audio unavailable") != std::string::npos,
		"unavailable audio blocks reads and is reported in status");
	EntityCueService::Unregister();
	Check(stops == 1, "unregister stops the audio worker");

	audioReady = true; audioStartSucceeds = false;
	Check(EntityCueService::Register(&context), "service remains controllable when audio startup fails");
	Event(Kind::LocalPlayerReady);
	const int beforeFailedStart = worldReads;
	Command("status");
	Check(worldReads == beforeFailedStart && speech.back().find("audio unavailable") != std::string::npos,
		"failed audio startup is reported and avoids native scans");
	EntityCueService::Unregister();

	audioStartSucceeds = true; nativeReady = false;
	Check(EntityCueService::Register(&context), "service exposes status when native reader cannot initialize");
	Command("status");
	Check(speech.back().find("reader unavailable") != std::string::npos,
		"native reader startup failure is reported to the player");
	EntityCueService::Unregister();
	Passed();
}
