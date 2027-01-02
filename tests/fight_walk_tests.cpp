#include "act_service.h"
#include "auto_walk.h"
#include "act_watch.h"
#include "body_state.h"
#include "border_crossing.h"
#include "cast_service.h"
#include "combat_service.h"
#include "current_target.h"
#include "native_attack.h"
#include "hand_notice.h"
#include "inventory_cursor.h"
#include "keyboard_service.h"
#include "kill_notice.h"
#include "jump_service.h"
#include "known_ground_service.h"
#include "map_survey_service.h"
#include "native_status.h"
#include "level_fixture.h"
#include "game_session.h"
#include "level_memory.h"
#include "movement_service.h"
#include "news.h"
#include "play_screen.h"
#include "native_actions.h"
#include "native_drlg.h"
#include "native_entities.h"
#include "native_ground_items.h"
#include "native_hover.h"
#include "native_level_areas.h"
#include "native_level_exits.h"
#include "native_object_use.h"
#include "native_rooms.h"
#include "native_world.h"
#include "pack_service.h"
#include "pad_watch.h"
#include "own_drops_service.h"
#include "phrase.h"
#include "play_reach.h"
#include "player_items.h"
#include "play_requests.h"
#include "screen_reader.h"
#include "speech_strings.h"
#include "steer_service.h"
#include "target_service.h"
#include "test_support.h"
#include "tutorial.h"
#include "walk_orders.h"
#include "way_in.h"
#include "way_out.h"
#include "zone_transitions.h"

#include <windows.h>
#include <algorithm>
#include <cmath>
#include <functional>
#include <optional>
#include <string>
#include <vector>

// Whole fights and walks, press by press, through the real services: a character that runs where it is ordered over a
// level in memory, stopped by walls and by whoever stands there, and enemies that stand, walk off and die.
using namespace D2RAccess;
using namespace LevelFixture;
using EntityModel::Entity;
using MovementService::Mode;
using NativeActions::Hand;
using Play::Command;
using CollisionWorld::Position;

namespace {
constexpr uint32_t Me = 42;
constexpr uint64_t BlowMs = 400;
uint64_t updateMs = 25;
double pace = 0.225; // subtiles an update: nine a second, as a character runs
void SetPace(uint64_t ms) { updateMs = ms; pace = 0.009 * static_cast<double>(ms); }
constexpr uint16_t Wall = 0x0001, Stamp = 0x1100; // a monster's presence marker, which the terrain layer leaves out
constexpr uint16_t Refusing = 0x1080; // a player's stamp left behind: open to the terrain layer, and the game walks through none

struct Foe {
	uint32_t id = 0;
	std::string name;
	Position at;
	int life = 1;
	Position drift{}; // how it walks, an update
	bool friendly = false;
	bool unique = false;
};
std::vector<Position> spots; // where skills that land on ground were cast
struct Strike { uint32_t id = 0; bool inPlace = false; Position from; double distance = 0; uint64_t at = 0; uint64_t waited = 0; }; // `waited`: beside it

uint64_t now = 1'000'000;
Play::Lifecycle play{true, Me, 1, 0, 2, 0, 0};
std::optional<AttackReach::Loadout> inHand;
Level level;
Position standing;
std::optional<Position> heading; // where the character was last ordered
bool moving = false;
uint64_t actingUntil = 0, besideSince = 0;
int loadedRooms = Down; // round the character's own
bool letGo = false; // the skill key is up: said again at every update, as SkillPress does
std::function<Position(Position)> gamesPath; // where the game's own path for an order ends, if not where it was asked for
uint64_t lagMs = 0; // from an order to the character setting out: a guest's line
std::optional<std::pair<uint64_t, Position>> onItsWay;
std::vector<uint64_t> orderedAt;
std::vector<bool> stoodBefore; // of each order: the character stood when it was given
int stoodOnTheWay = 0; // updates in which it neither walked nor struck, since it first moved
int halts = 0, dropped = 0, orders = 0, skill = 0, cancelled = 0;
std::vector<Foe> foes;
std::vector<Entity> things; // objects
struct Use { uint32_t id = 0; Position from; bool moving = false; };
std::vector<Use> used; // as the game was asked to
std::function<NativeObjectUse::Answer(Position)> gamesAnswer; // to whether it takes a use from there
int denied = 0; // uses it would not have taken, and was not asked for
std::vector<uint32_t> dead;
std::vector<Strike> strikes;
std::vector<std::string> said, answers; // answers: those that cut in
constexpr uint64_t LineMs = 500; // SEEN 2026-12-30: 400 to 700 from a line sent to the owner's reader falling silent
uint64_t spokenAt = 0;
std::string lastLine;
std::vector<Entity> watched;
std::vector<int> watchedGold;
std::optional<GroundItems::Item> pile; // the one item on the ground
int purse = 0;
std::vector<uint32_t> carried; // in a bag that is open
Play::Requests requests;

Position CellOf(Position at) { return {std::floor(at.x), std::floor(at.y)}; }
double Apart(Position a, Position b) { return std::hypot(a.x - b.x, a.y - b.y); }

CollisionWorld::World Loaded() {
	Level shown = level;
	for (const auto& foe : foes) shown.At(static_cast<int>(foe.at.x), static_cast<int>(foe.at.y)) |= Stamp;
	auto world = shown.Loaded(CellOf(standing), loadedRooms);
	world.session = play.session;
	world.level = play.level;
	return world;
}
Entity EntityOf(const Foe& foe) {
	Entity entity;
	entity.id = foe.id;
	entity.kind = foe.friendly ? EntityModel::Kind::Npc : EntityModel::Kind::Enemy;
	entity.name = foe.name;
	entity.position = CellOf(foe.at);
	entity.unit = static_cast<uint8_t>(NativeActions::Unit::Monster);
	entity.enemy.important = foe.unique;
	if (foe.unique) entity.enemy.rank = "Unique";
	return entity;
}
}

// The services stamp what they remember by the same clock as the updates.
extern "C" {
ULONGLONG WINAPI FixtureTicks() { return now; }
extern decltype(&FixtureTicks) const __imp_GetTickCount64 = &FixtureTicks;
}

namespace D2RAccess::NativeActions {
bool Available() { return true; }
bool MoveTo(Position cell, bool, bool) {
	if (gamesPath) cell = gamesPath(cell);
	++orders;
	orderedAt.push_back(now);
	stoodBefore.push_back(!moving);
	if (now < actingUntil) ++dropped;
	else if (lagMs) { if (!onItsWay) onItsWay = {now + lagMs, cell}; }
	else heading = cell;
	return true;
}
bool SkillOn(Hand, Unit, uint32_t id, bool inPlace) {
	if (now < actingUntil) { ++dropped; return true; }
	const auto foe = std::ranges::find(foes, id, &Foe::id);
	Check(foe != foes.end(), "only an enemy that is there is struck");
	strikes.push_back({id, inPlace, standing, Apart(CellOf(standing), CellOf(foe->at)), now, besideSince ? now - besideSince : 0});
	actingUntil = now + BlowMs;
	heading.reset();
	--foe->life;
	return true;
}
bool SkillAt(Hand, Position at) {
	if (now < actingUntil) { ++dropped; return true; }
	spots.push_back(at);
	actingUntil = now + BlowMs;
	heading.reset();
	return true;
}
bool Interact(Unit, uint32_t id) {
	used.push_back({id, CellOf(standing), moving});
	heading.reset();
	return true;
}
bool Halt() { ++halts; heading.reset(); return true; }
int SelectedSkill(Hand) { return skill; }
SkillOrders Skills() { return {}; }
MoveState ReadMoveState() {
	const uint32_t mode = now < actingUntil ? GroundItemLayout::Attack1 : moving ? GroundItemLayout::Run : GroundItemLayout::Neutral;
	return {true, mode, 0, static_cast<uint32_t>(standing.x * 65536), static_cast<uint32_t>(standing.y * 65536)};
}
}
namespace D2RAccess::NativeObjectUse {
Answer Ask(uint32_t) noexcept { return gamesAnswer ? gamesAnswer(CellOf(standing)) : Answer::Unknown; }
void Note(const char*, uint32_t) noexcept { ++denied; }
}
namespace D2RAccess::NativeWorld {
uintptr_t PlayerRoom() noexcept { return 1; }
bool Read(uint32_t, uint64_t, int, CollisionWorld::World& world, Diagnostics*) { world = Loaded(); return true; }
bool ClearCell(int, int, uint16_t) noexcept { return false; }
}
namespace D2RAccess::NativeRooms {
Bounds Subtiles(const Room& room) { return {room.tileX * 5, room.tileY * 5, (room.tileX + room.tileWidth) * 5, (room.tileY + room.tileHeight) * 5}; }
bool Contains(const Bounds& bounds, int x, int y) { return x >= bounds.minX && x < bounds.maxX && y >= bounds.minY && y < bounds.maxY; }
uint64_t Identity(int tileX, int tileY) { return (static_cast<uint64_t>(tileX) << 16 | static_cast<uint64_t>(tileY)) + 1; }
bool Read(uintptr_t, std::vector<Room>& rooms, int) { rooms = level.Rooms(); return true; }
size_t Containing(const std::vector<Room>& rooms, Position subtile) {
	for (size_t i = 0; i < rooms.size(); ++i)
		if (Contains(Subtiles(rooms[i]), static_cast<int>(subtile.x), static_cast<int>(subtile.y))) return i;
	return None;
}
}
namespace D2RAccess::NativeEntities {
bool Read(uint32_t, uint64_t, std::vector<Entity>& output, const Reach& reach) {
	output.clear();
	for (const auto& foe : foes)
		if (reach.wholeLevel || Apart(foe.at, standing) <= RoomCells) output.push_back(EntityOf(foe));
	output.insert(output.end(), things.begin(), things.end());
	return true;
}
Glance GlanceRound(uint32_t, uint8_t, uint32_t thing) {
	Glance glance{.read = true};
	for (const auto& foe : foes) {
		if (Apart(foe.at, standing) > RoomCells) continue;
		glance.living += foe.id * 1000003ull;
		if (foe.id == thing) glance.thing = foe.at;
	}
	return glance;
}
std::vector<uint32_t> LastDeadMonsters() { return dead; }
std::optional<uint32_t> LastPlayerClass() { return std::nullopt; }
bool ReadRosterCorpses(uint32_t, std::vector<CorpseMemory::Owner>&) { return false; }
bool ReadLayout(uint32_t, bool, NativeLevelExits::Layout&) { return false; }
std::string LevelName(uint32_t) { return "somewhere"; }
}
namespace D2RAccess::NativeDrlg { bool Available() { return false; } }
namespace D2RAccess::NativeLevelAreas { bool Read(uintptr_t, std::vector<Area>&) { return false; } }
namespace D2RAccess::NativeGroundItems {
bool Read(uint32_t, uint64_t, GroundItems::Snapshot& snapshot) {
	if (pile) snapshot.items.push_back(*pile);
	return true;
}
bool ReadLevel(uint32_t player, uint64_t session, GroundItems::Snapshot& snapshot) { return Read(player, session, snapshot); }
int PlayerGold() noexcept { return purse; }
}
namespace D2RAccess::NativeHover { bool Hold(uint32_t, uint32_t) noexcept { return false; } }
namespace D2RAccess::NativeAttack { std::optional<AttackReach::Loadout> ReadLoadout(const D2RL::PluginContext*) { return inHand; } }
namespace D2RAccess::BorderCrossing {
std::optional<LevelRoute::Area> Place(uint32_t, uint64_t, int, const CollisionWorld::World&, Entity&) { return std::nullopt; }
}
namespace D2RAccess::ZoneTransitions {
bool Crosses(const Entity&) { return false; }
bool MoveToCrossing(Entity&, const std::vector<CollisionWorld::LevelExit>&) { return false; }
std::vector<CollisionWorld::LevelExit> Find(const CollisionWorld::World&, const NativeLevelExits::Layout&, double, const std::vector<CollisionWorld::LevelExit>&) { return {}; }
}
namespace D2RAccess::JumpService {
void Offer(const Play::Lifecycle&, uint32_t, Position) {}
void Withdraw() {}
void OfferInstead(uint32_t) {}
}
namespace D2RAccess::NativeStatus { std::optional<int> MonsterLife(uint32_t) noexcept { return std::nullopt; } }
namespace D2RAccess::KnownGroundService {
void Limit(const Play::Lifecycle&, CollisionWorld::World&, const Play::Errand&) {}
std::function<bool(Position)> SeenBefore(const Play::Lifecycle&, Position) { return {}; }
void SayNoWay(const Play::Lifecycle&, const CollisionWorld::World&, const Entity& target, const std::optional<LevelRoute::Area>&, bool) {
	said.push_back(Play::Format(Strings::Current().walkNoRoute, target.name.c_str()));
}
}
namespace D2RAccess::GameSession {
Play::Lifecycle Now() { return play; }
bool Subscribe(const char*, Kinds, Handler) { return true; }
void Unsubscribe(Handler) {}
}
namespace D2RAccess::PlayScreen { bool InPlay() { return carried.empty(); } }
namespace D2RAccess::InventoryCursor { std::optional<uint32_t> HeldItemId(const D2RL::PluginContext*) { return 0; } }
namespace D2RAccess::PlayerItems {
std::optional<std::vector<Item>> Read(const D2RL::PluginContext*, uint32_t) {
	std::vector<Item> items;
	for (const uint32_t id : carried) items.push_back({.id = id});
	return items;
}
}
namespace D2RAccess::KeyboardService {
bool Playing() { return true; }
}
namespace D2RAccess::ActWatch {
void Start(const Play::Lifecycle&, const Entity& entity, uint64_t, bool, int gold) { watched.push_back(entity); watchedGold.push_back(gold); }
void Cancel(const char*) noexcept { ++cancelled; }
bool Owes() { return false; }
void CancelForWalk(const char*) noexcept {}
bool Owes(const Entity&) { return false; }
}
namespace D2RAccess::CastService {
void Register(const D2RL::PluginContext*) {}
bool Cast(const Lifecycle&, Hand, int, const SkillAim::Aim&, bool, uint64_t) { return true; }
bool OnCorpse(const Lifecycle&, Hand, int) { return false; }
}
namespace D2RAccess::HandNotice {
bool Holding(const D2RL::PluginContext*) { return false; }
void Say(const D2RL::PluginContext*, const char*) {}
}
namespace D2RAccess::WayOut {
void Used(uint64_t) {}
bool Busy(const Play::Lifecycle&, const Entity&, uint64_t) { return false; }
void Keep(const Play::Lifecycle&, const Entity&, uint64_t) {}
}
namespace D2RAccess::WayIn {
void Register(const D2RL::PluginContext*) {}
void Reset() {}
void Note(const Play::Lifecycle&, const CollisionWorld::World&, uint64_t) {}
std::optional<Back> Find(const Play::Lifecycle&) { return std::nullopt; }
}
namespace D2RAccess::PadWatch {
void Register(const D2RL::PluginContext*) {}
void Start(const Play::Lifecycle&, const Entity&, Position, uint64_t) {}
void Cancel() noexcept {}
}
namespace D2RAccess::Tutorial { void Carried(Command) {} bool Busy() { return false; } }
namespace D2RAccess::MapSurveyService {
std::string Worded(const MapSurvey::Landmark& landmark, bool asked) { return Play::Describe(landmark.entity, landmark.offset, landmark.straightLine, {}, asked); }
}
namespace D2RAccess::ScreenReader {
void Speak(std::string_view text, bool interrupt) {
	said.emplace_back(text);
	lastLine = text;
	spokenAt = now;
	if (interrupt) answers.emplace_back(text);
}
bool Quiet() { return now - spokenAt >= LineMs; }
bool JustSaid(std::string_view name) { return Phrase::Leads(name, lastLine); }
unsigned long long LastSpoken() { return spokenAt; }
void Withhold(std::string_view, std::string_view, std::string_view) {}
}

namespace {
const Position Start{Left + 60.5, Top + 60.5};

void NewGame() {
	MovementService::End("a new test", false);
	SteerService::Reset();
	CombatService::Clear();
	TargetService::Reset();
	PackService::Reset();
	spots.clear();
	WalkOrders::EnterLevel();
	KillNotice::Clear();
	requests.Clear();
	now += 100'000;
	++play.session;
	level = {};
	standing = Start;
	heading.reset();
	moving = letGo = false;
	actingUntil = besideSince = 0;
	loadedRooms = Down;
	halts = dropped = orders = skill = cancelled = stoodOnTheWay = 0;
	gamesPath = nullptr;
	lagMs = 0;
	onItsWay.reset();
	orderedAt.clear();
	stoodBefore.clear();
	foes.clear();
	things.clear();
	used.clear();
	gamesAnswer = nullptr;
	denied = 0;
	dead.clear();
	strikes.clear();
	said.clear();
	answers.clear();
	lastLine.clear();
	News::Unregister(); // with what it had to tell
	watched.clear();
	watchedGold.clear();
	pile.reset();
	purse = 0;
	carried.clear();
	OwnDropsService::Reset();
	TargetService::Held().Enter(play.session, play.level);
}
Foe& AddFoe(uint32_t id, const char* name, Position off, int life = 1) {
	foes.push_back({id, name, {Start.x + off.x, Start.y + off.y}, life});
	return foes.back();
}
// As a scanner key does, which names it and is not among what was `said`.
void Choose(uint32_t id) {
	const auto entity = EntityOf(*std::ranges::find(foes, id, &Foe::id));
	TargetService::Choose(entity, CurrentTarget::Source::Scanner);
	TargetService::Named(entity);
	lastLine = entity.name;
	spokenAt = now;
}

// The character and the enemies go on for one update.
void Live() {
	const auto world = Loaded();
	const bool walked = std::exchange(moving, false) || stoodOnTheWay;
	if (onItsWay && now >= onItsWay->first) heading = std::exchange(onItsWay, std::nullopt)->second;
	if (heading && now >= actingUntil) {
		const double left = Apart(standing, *heading);
		const Position middle{heading->x + 0.5, heading->y + 0.5};
		const double way = Apart(standing, middle);
		if (left > 0.01 && way > pace) {
			const Position by{(middle.x - standing.x) * pace / way, (middle.y - standing.y) * pace / way};
			// Past a corner it slides, as the game's own walk does.
			for (const Position step : {by, Position{by.x, 0}, Position{0, by.y}}) {
				const Position next{standing.x + step.x, standing.y + step.y};
				const auto cell = CellOf(next), from = CellOf(standing);
				const bool same = cell.x == from.x && cell.y == from.y;
				if (Apart(next, standing) < pace / 4 || (!same && world.Body(static_cast<int>(cell.x), static_cast<int>(cell.y)) != CollisionWorld::State::Open)) continue;
				standing = next;
				moving = true;
				break;
			}
		} else {
			standing = middle;
			heading.reset();
		}
	}
	if (walked && !moving && now >= actingUntil) ++stoodOnTheWay;
	if (std::ranges::none_of(foes, [](const Foe& foe) { return Apart(CellOf(standing), CellOf(foe.at)) <= 3; })) besideSince = 0;
	else if (!besideSince) besideSince = now;
	for (auto& foe : foes) { foe.at.x += foe.drift.x; foe.at.y += foe.drift.y; }
	if (now >= actingUntil)
		std::erase_if(foes, [](const Foe& foe) {
			if (foe.life <= 0) dead.push_back(foe.id);
			return foe.life <= 0;
		});
}
// As KeyboardService::Tick has it, from the walking keys on.
void Turn() {
	now += updateMs;
	Live();
	PackService::Tick(play, now);
	KillNotice::Tick(play, now);
	BodyState::Sample();
	(void)SteerService::ArrowsTurn({}, requests, true, now);
	if (letGo) CombatService::Release(now);
	const bool casting = now < actingUntil;
	SteerService::Take(play, casting, now);
	if (!MovementService::Due(now, !casting && CombatService::Waits())) return;
	switch (MovementService::CurrentMode()) {
	case Mode::Idle: break;
	case Mode::Fight: CombatService::Fight(nullptr, play, !casting, now); break;
	case Mode::Steer: SteerService::Look(play, now); break;
	default: (void)MovementService::Walk(play, now); break;
	}
}
void Update() { Turn(); News::Tick(); }
void Run(uint64_t ms) { for (const uint64_t until = now + ms; now < until;) Update(); }
// Until nothing has the character; false when that takes longer.
bool RunOut(uint64_t ms) {
	for (const uint64_t until = now + ms; now < until;) {
		Update();
		if (MovementService::CurrentMode() == Mode::Idle) return true;
	}
	return false;
}
void Press(bool inPlace = false) {
	letGo = false;
	CombatService::BeginFight(play, Hand::Left, {.inPlace = inPlace}, now);
}
void Release() { letGo = true; }
void Tap() { Press(); Release(); }
void Act(bool inPlace = false) { ActService::Begin(play, inPlace, now); }
size_t Times(std::string_view text) { return static_cast<size_t>(std::ranges::count(said, text)); }
// With the name of its thing or without.
size_t TimesBegun(std::string_view text) {
	return static_cast<size_t>(std::ranges::count_if(said, [&](const std::string& line) { return line.starts_with(text); }));
}
void Fence(int x0, int y0, int x1, int y1, uint16_t flags = Wall) {
	const int x = static_cast<int>(Start.x), y = static_cast<int>(Start.y);
	level.Fill(x + x0, y + y0, x + x1, y + y1, flags);
}
void Box(Position off, int half) {
	const int x = static_cast<int>(off.x), y = static_cast<int>(off.y);
	Fence(x - half, y - half, x + half, y - half);
	Fence(x - half, y + half, x + half, y + half);
	Fence(x - half, y - half, x - half, y + half);
	Fence(x + half, y - half, x + half, y + half);
}

bool Begins(std::string_view text, std::string_view start) { return text.starts_with(start); }

void ATap() {
	NewGame();
	AddFoe(1, "Fallen", {12, 3}, 5);
	Tap();
	Check(RunOut(4000), "a tap is over once its blow is struck");
	Check(strikes.size() == 1 && strikes[0].id == 1 && strikes[0].distance <= 3 && !strikes[0].inPlace, "one blow, from beside the enemy");
	Check(strikes[0].waited <= 75, "and it goes out as soon as the character is there");
	Check(said.size() == 1 && Begins(said[0], "Fallen, "), "its name and direction are said, once");
	Check(watched.size() == 1 && watched[0].id == 1 && dropped == 0, "what comes of it is watched for");
	const auto struck = orders;
	Run(1000);
	Check(orders == struck && strikes.size() == 1, "and nothing follows");
}

void TheActKey() {
	NewGame();
	AddFoe(1, "Fallen", {12, 3}, 5);
	AddFoe(2, "Zombie", {-4, -2}, 5);
	Choose(1);
	Act();
	Check(RunOut(4000) && strikes.size() == 1 && strikes[0].id == 1 && strikes[0].distance <= 3, "the act key strikes the enemy chosen, once, past a nearer one");
	Check(said.empty(), "named a moment ago by the key that chose it, it is not named again");

	// Another key has been answered since: the player may not have heard it.
	NewGame();
	AddFoe(1, "Fallen", {12, 3}, 5);
	Choose(1);
	ScreenReader::Speak("Life 40", true);
	Run(100);
	Act();
	Check(RunOut(4000) && said == std::vector<std::string>{"Life 40", "Fallen"} && answers.size() == 2, "after another key it is named again");
	// That key comes while the character is still to set out for it.
	NewGame();
	AddFoe(1, "Fallen", {12, 3}, 5);
	Choose(1);
	ScreenReader::Speak("Life 40", true);
	Act();
	ScreenReader::Speak("Mana 16", true);
	Check(RunOut(4000) && said == std::vector<std::string>{"Life 40", "Mana 16", "Fallen"} && answers.size() == 2, "in its turn after the answer to a later one");
	NewGame();
	AddFoe(1, "Fallen", {12, 3}, 5);
	AddFoe(2, "Zombie", {-4, -2}, 5);
	ScreenReader::Speak("Life 40", true);
	Choose(1);
	Act();
	ScreenReader::Speak("Zombie, left, 9", true);
	TargetService::Choose(EntityOf(foes[1]), CurrentTarget::Source::Step);
	Check(RunOut(4000) && said == std::vector<std::string>{"Life 40", "Zombie, left, 9"}, "and not once the player has turned to another");
	strikes.clear();
	Run(BlowMs);
	Act(true);
	Check(RunOut(1000) && strikes.size() == 1 && strikes[0].inPlace, "with Shift it is struck at from here");
}

void AHold() {
	NewGame();
	AddFoe(1, "Fallen", {10, 0}, 3);
	AddFoe(2, "Zombie", {10, 12}, 9);
	Press();
	Run(5000);
	Check(strikes.size() > 4 && dropped == 0, "a held key strikes on and on, and no order is lost to a blow");
	Check(std::ranges::count(strikes, 1u, &Strike::id) == 3 && strikes[2].id == 1 && strikes[3].id == 2, "the first enemy till it is dead, then the next");
	for (size_t i = 1; i < 3; ++i) Check(strikes[i].at - strikes[i - 1].at >= BlowMs && strikes[i].at - strikes[i - 1].at <= BlowMs + 75, "blow after blow, as soon as each may be");
	Check(said.size() == 2 && Begins(said[0], "Fallen, ") && Begins(said[1], "Zombie, ") && answers.size() == 1, "the next enemy's name tells of the death, each with its direction");
	Release();
	const auto struck = strikes.size();
	Check(RunOut(100), "let go, it is over");
	Run(1000);
	Check(strikes.size() == struck, "and no blow follows");
}

// On a slow screen and on a fast one, alone and as a guest whose orders take a while: the blow goes out as soon as the
// character is there, it doesn't stand on the way, and the game isn't flooded with orders.
void AtAnyPace() {
	for (const uint64_t step : {7, 16, 33, 140}) for (const uint64_t lag : {0, 300}) for (const Position off : {Position{4, 1}, Position{18, 0}, Position{14, 9}}) {
		NewGame();
		SetPace(step);
		lagMs = lag;
		if (off.y > 5) Fence(7, -20, 7, 3); // round its end
		AddFoe(1, "Fallen", off, 5);
		Choose(1);
		Act();
		const std::string where = " (update " + std::to_string(step) + " ms, line " + std::to_string(lag) + " ms, enemy " + std::to_string(static_cast<int>(off.x)) + " off)";
		Check(RunOut(8000) && strikes.size() == 1 && dropped == 0, "one blow, and no order is lost" + where);
		Check(strikes[0].waited <= 2 * step, "within two updates of being there" + where);
		for (size_t i = 1; i < orderedAt.size(); ++i)
			Check(orderedAt[i] - orderedAt[i - 1] >= AutoWalk::Settings{}.orderIntervalMs || stoodBefore[i],
				"orders keep their distance, except where the character stood in between" + where);
		Check(orders <= 8, "and are few" + where);
		if (!lag && step < 100) Check(stoodOnTheWay <= 1, "without standing on the way" + where);
	}
	SetPace(25);
}

// Killed by a mercenary, say, before the character is there.
void AKillOnTheWay() {
	for (const bool held : {true, false}) {
		NewGame();
		AddFoe(1, "Fallen", {20, 0});
		AddFoe(2, "Zombie", {20, 8}, 9);
		Press();
		if (!held) Release();
		Run(1000);
		Check(strikes.empty() && standing.x > Start.x + 5, "fixture: on the way");
		foes[0].life = 0;
		if (held) {
			Run(3000);
			Check(!strikes.empty() && strikes[0].id == 2 && Times("Dead") == 0 && Begins(said.back(), "Zombie, "), "a held key goes on to the next enemy");
			Release();
		} else {
			Check(RunOut(1000) && strikes.empty() && Times("Dead") == 1, "the one blow of a tap is owed to nobody else");
		}
	}
}

// What a second skill key goes by (SkillPress).
void NothingToDo() {
	NewGame();
	Press();
	Check(!CombatService::Stuck(), "a fight that has not looked yet is given the chance");
	Update();
	Check(CombatService::Stuck(), "a hold with no enemy about has nothing to do");
	AddFoe(1, "Shaman", {15, 0}, 50);
	Run(500);
	Check(!CombatService::Stuck() && CombatService::WalksUp(), "until one comes, which it walks up to");
	Run(3000);
	Check(strikes.size() > 1 && !CombatService::Stuck(), "and strikes");
	NewGame();
	AddFoe(1, "Shaman", {15, 0}, 5);
	Box({15, 0}, 6);
	Choose(1);
	Press();
	for (int update = 0; update < 100; ++update) {
		Update();
		Check(CombatService::Stuck() && !CombatService::WalksUp(), "nor has one with its enemy out of reach");
	}
	NewGame();
	AddFoe(1, "Fallen", {2, 0}, 9);
	actingUntil = now + 3000;
	Press();
	Run(2000);
	Check(!CombatService::Stuck() && strikes.empty(), "one whose character isn't free to strike has");
	Run(1500);
	Check(!strikes.empty(), "and strikes once it is");
}

void OutOfReach() {
	NewGame();
	AddFoe(1, "Shaman", {15, 0}, 5);
	AddFoe(2, "Zombie", {0, 14}, 5);
	Box({15, 0}, 6);
	Choose(1);
	Tap();
	Check(RunOut(1000) && strikes.empty() && orders == 0, "an enemy walled in is not walked at");
	Run(LineMs);
	Check(said == std::vector<std::string>{"Out of reach"} && answers.empty(), "and that is said, in its turn after its name");
	said.clear();
	Act();
	Check(RunOut(1000) && strikes.empty(), "nor by the act key");
	Run(LineMs);
	Check(said == std::vector<std::string>{"Out of reach, Shaman"}, "which says it with the name, that being no longer the last thing said");
	said.clear();
	Press();
	Run(3000);
	Check(strikes.empty() && orders == 0 && said == std::vector<std::string>{"Out of reach, Shaman"}, "held, it is said once, and another enemy is not taken instead");
	Release();
	Check(RunOut(200) && strikes.empty(), "nor when the key comes up");
}

void AWallBetween() {
	for (const int hand : {0, 36}) { // Attack; Fire Bolt, which needs to see the enemy
		NewGame();
		skill = hand;
		AddFoe(1, "Fallen", {12, 0}, 5);
		Fence(6, -10, 6, 10);
		Tap();
		Check(RunOut(6000) && strikes.size() == 1 && strikes[0].id == 1, "round the end of a wall");
		if (hand) Check(standing.y > Start.y + 8 || standing.y < Start.y - 8, "a shot is loosed from where the enemy can be seen");
		else Check(strikes[0].distance <= 3, "up to the enemy");
		Check(said.size() == 1 && Begins(said[0], "Fallen, "), "without a word about it");
	}
	NewGame();
	skill = 36;
	AddFoe(1, "Fallen", {12, 0}, 5);
	Tap();
	Check(RunOut(500) && strikes.size() == 1 && orders == 0, "with nothing between it is loosed from here");
}

void NoStepWithShift() {
	NewGame();
	AddFoe(1, "Fallen", {15, 0}, 9);
	Press(true);
	Run(2000);
	Check(strikes.size() >= 3 && strikes[0].inPlace && orders == 0, "with Shift nobody takes a step");
	Release();
}

void ItWalksOff() {
	NewGame();
	AddFoe(1, "Fallen", {12, 0}, 5).drift = {0.1, 0.05};
	Tap();
	Check(RunOut(7000) && strikes.size() == 1 && strikes[0].distance <= 3 && standing.x > Start.x + 14, "an enemy that walks off is followed");
	NewGame();
	AddFoe(1, "Fallen", {12, 0}, 5).drift = {0.3, 0.3};
	Tap();
	Check(RunOut(8500) && strikes.empty(), "one that gets off the screen is not struck");
	Run(LineMs);
	Check(TimesBegun("Out of reach") == 1 && Begins(said.back(), "Out of reach"), "but out of reach");
}

// Too far to be seen, and to be walked to all the same: by the act key, never by a skill's.
void OffTheScreen() {
	NewGame();
	AddFoe(1, "Fallen", {80, 0}, 5);
	Choose(1);
	Act();
	Run(200);
	Check(orders > 0 && strikes.empty() && TimesBegun("Out of reach") == 0, "the act key sets out for it");
	Check(RunOut(15000) && strikes.size() == 1 && strikes[0].distance <= 3 && watched.size() == 1, "and strikes it once it is there, though that takes longer than a blow may");
	Check(TimesBegun("Out of reach") == 0, "a long way off is not out of reach");

	NewGame();
	AddFoe(1, "Fallen", {80, 0}, 5);
	Box({80, 0}, 6);
	Choose(1);
	Act();
	Check(RunOut(200) && orders == 0 && said == std::vector<std::string>{"No known way, Fallen"}, "with no way there it says so");

	NewGame();
	AddFoe(1, "Fallen", {80, 0});
	Choose(1);
	Act();
	Run(1000);
	foes[0].life = 0;
	Check(RunOut(1000) && strikes.empty() && halts > 0, "dead before it was in sight, the walk stops");
	Run(LineMs);
	Check(said == std::vector<std::string>{"No enemies"}, "and that is told");

	NewGame();
	AddFoe(1, "Fallen", {80, 0}, 5);
	Choose(1);
	Tap();
	Check(RunOut(1000) && strikes.empty() && orders == 0 && Times("Out of reach, Fallen") == 1, "a skill key does not walk off the screen");

	NewGame();
	AddFoe(1, "Fallen", {80, 0}, 5);
	Choose(1);
	Act();
	Run(500);
	MovementService::End("stop key", true);
	const auto given = orders;
	Run(1000);
	Check(orders == given && strikes.empty() && !moving, "the stop key ends it");
}

// Somebody the terrain layer leaves out stands in the only way.
void SomebodyInTheWay() {
	NewGame();
	AddFoe(1, "Shaman", {14, 0}, 5);
	auto& other = AddFoe(2, "Guard", {7, 0}, 5);
	other.friendly = true;
	Fence(0, -2, 20, -2);
	Fence(0, 2, 20, 2);
	Choose(1);
	Press();
	Run(4000);
	Check(strikes.empty() && Times("Out of reach") == 1, "somebody in the only way leaves the enemy out of reach");
	Check(LevelMemory::Refusals() == 0, "and the ground is not blamed for them");
	foes[1].at.y += 30;
	Run(3000);
	Check(!strikes.empty() && strikes[0].id == 1, "gone from there, the held key gets to it after all");
	Release();
}

// The game's own path for an order ends short of it, and our route leads back from there: round and round, always
// covering ground.
void ALoopOfTwoPlaces() {
	NewGame();
	AddFoe(1, "Fallen", {14, 0}, 5);
	const Position back{Start.x + 1, Start.y}, short_{Start.x + 6, Start.y};
	gamesPath = [=](Position) { return standing.x < Start.x + 3.5 ? short_ : back; };
	Choose(1);
	const uint64_t pressed = now;
	Press();
	while (now - pressed < 2 * AutoWalk::Settings{}.wanderMs && !TimesBegun("Out of reach")) Update();
	Check(TimesBegun("Out of reach") == 1, "a loop is out of reach long before two wanders are over");
	Run(3000);
	Check(TimesBegun("Out of reach") == 1 && strikes.empty(), "said once");
	Release();
	gamesPath = nullptr;
}

// The game walks through none of it, and our map does not show it: known only once an order got nowhere.
void GroundTheGameRefuses() {
	const char* const round = Strings::Current().walkGoingRound;
	for (const bool held : {true, false}) {
		NewGame();
		AddFoe(1, "Fallen", {14, 0}, 50);
		Fence(6, 0, 6, 0, Refusing);
		Press();
		if (!held) Release();
		Run(6000);
		Check(!strikes.empty() && strikes[0].distance <= 3 && Times(round) == 1 && TimesBegun("Out of reach") == 0, "a fight goes round what the game refused");
		Check(held ? strikes.size() > 1 : strikes.size() == 1, "and strikes as ever");
		Release();
		Run(500);
		strikes.clear();
		standing = Start;
		Tap();
		Check(RunOut(6000) && strikes.size() == 1 && Times(round) == 1, "the next fight knows of it from the start");
	}
	// The first step of the new way is ordered in the next update, whatever the pace, and not when a look comes round anyway.
	for (const uint64_t each : {7, 16, 33}) {
		NewGame();
		SetPace(each);
		AddFoe(1, "Fallen", {14, 0}, 50);
		Fence(6, 0, 6, 0, Refusing);
		Press();
		for (const uint64_t until = now + 6000; now < until && !Times(round);) Update();
		Check(Times(round) == 1, "fixture: the way is refused");
		const int before = orders;
		Update();
		Check(orders == before + 1, "the character does not stand about before the first step of the new way");
	}
	SetPace(25);
	// The enemy stands on refused ground itself: that is no reason not to go at it.
	NewGame();
	AddFoe(1, "Fallen", {14, 0}, 50);
	(void)LevelMemory::NoteRefusal(Loaded(), {Start.x + 14, Start.y}, now);
	Check(LevelMemory::Refusals() > 0, "fixture: some of the way was refused before");
	Tap();
	Check(RunOut(6000) && strikes.size() == 1, "ground refused before does not put an enemy out of reach");
	// On the long way to an enemy not in sight, one who stands there is gone round as on any walk.
	NewGame();
	AddFoe(1, "Fallen", {80, 0}, 5);
	AddFoe(2, "Guard", {20, 0}, 5).friendly = true;
	Choose(1);
	Act();
	Check(RunOut(20000) && strikes.size() == 1 && strikes[0].id == 1 && Times(round) == 1, "somebody on a long way is gone round");
}

// The enemy is struck from as far as the weapon in hand carries, by the game's own rule.
void TheWeaponsReach() {
	const auto from = [](std::optional<AttackReach::Loadout> weapon) {
		NewGame();
		inHand = std::move(weapon);
		now += 5000; // the weapon is looked at once a second
		AddFoe(1, "Fallen", {14, 0}, 50);
		Tap();
		Check(RunOut(6000) && strikes.size() == 1, "one blow with any weapon");
		inHand.reset();
		return strikes[0].distance;
	};
	const double sword = from(AttackReach::Loadout{.handsRead = true}), spear = from(AttackReach::Loadout{.rangeAdder = 3, .handsRead = true});
	Check(sword <= 3 && spear > 3 && spear < 6, "a long weapon strikes from farther off");
	Check(from(AttackReach::Loadout{.rangeAdder = 0}) == spear, "hands that can't be read leave the reach as it was");
	Check(from(AttackReach::Loadout{.handsRead = true}) <= 3, "and the next weapon has its own");
}

// A way there is, known from before, and it leads off the screen.
void NoLongWayRoundToAnEnemyInSight() {
	NewGame();
	loadedRooms = 1;
	Fence(6, -60, 6, 90);
	standing = {Start.x, Start.y + 80};
	now += 1000;
	MovementService::Sweep(play, now);
	standing = {Start.x + 12, Start.y + 80};
	now += 1000;
	MovementService::Sweep(play, now);
	standing = Start;
	AddFoe(1, "Fallen", {12, 0}, 5);
	Choose(1);
	Press();
	Run(2000);
	Check(orders == 0 && said == std::vector<std::string>{"Out of reach"}, "a fight is not led round by the map");
	Release();
	Run(200);
	Act();
	Check(RunOut(500) && orders == 0, "nor is the act key's blow");
	Run(LineMs);
	Check(TimesBegun("Out of reach") == 2, "which says so again");
	(void)requests.Down(Command::Toward, 0);
	requests.Begin(Command::Toward);
	Run(500);
	Check(orders > 0 && moving, "W is, as any walk");
}

void W() {
	NewGame();
	AddFoe(1, "Fallen", {12, 0}, 50);
	Choose(1);
	(void)requests.Down(Command::Toward, 0);
	requests.Begin(Command::Toward);
	Run(3000);
	Check(Apart(CellOf(standing), CellOf(foes[0].at)) <= 3 && Times("Arrived") == 1 && !moving, "W goes up to the enemy just named, says one word and stays there");
	Tap();
	Run(1500);
	Check(strikes.size() == 1 && Times("Arrived") == 1, "a blow in between, and W has the character again without a word");
	foes[0].at.x += 15;
	Run(4000);
	Check(Apart(CellOf(standing), CellOf(foes[0].at)) <= 3, "it follows an enemy that went off");
	requests.Up(Command::Toward);
	Run(200);
	const auto given = orders;
	Run(1000);
	Check(orders == given && MovementService::CurrentMode() == Mode::Idle, "let go, it is over");

	// Let go on the way, the character stands; and a fight begun on the way of W has it from there.
	NewGame();
	AddFoe(1, "Fallen", {30, 0}, 50);
	Choose(1);
	(void)requests.Down(Command::Toward, 0);
	requests.Begin(Command::Toward);
	Run(500);
	Check(moving, "fixture: on the way");
	requests.Up(Command::Toward);
	Run(100);
	Check(!moving && halts > 0, "W let go on the way stops the character");
	(void)requests.Down(Command::Toward, 0);
	requests.Begin(Command::Toward);
	Run(200);
	AddFoe(2, "Zombie", {15, 5}, 50);
	Choose(2);
	Tap();
	Run(4500);
	Check(strikes.size() == 1 && strikes[0].id == 2, "a blow on the way of W has the character till it is struck");
	Choose(1);
	Run(4000);
	Check(Apart(CellOf(standing), CellOf(foes[0].at)) <= 3, "then W goes on, to what is chosen now");
}
}

// The death is told once, whether the watch or a key notices it first.
void AKeyAsItDies() {
	for (const bool told : {false, true}) {
		NewGame();
		AddFoe(1, "Fallen", {2, 0}, 1);
		Choose(1);
		Act();
		while (!foes.empty()) Update();
		if (told) Run(500);
		Act();
		Run(2000);
		Check(Times("Killed Fallen") <= 1 && Times("Dead, Fallen") == 0 && Times("No enemies") == 1 && said.back() == (told ? "Nothing near" : "No enemies"),
			"one line at most for one death, and a key hears that nobody is left, unless that was told already");
	}
}

// Kills the Fallen beside the character with the act key, and waits for its death to be told.
void Kill(bool inPlace = false) {
	AddFoe(1, "Fallen", {2, 0}, 1);
	Choose(1);
	Act(inPlace);
	for (const uint64_t until = now + 5000; said.empty() && now < until;) Update();
	Check(said == std::vector<std::string>{std::ranges::any_of(foes, [](const Foe& foe) { return !foe.friendly; }) ? "Dead" : "No enemies"},
		"the death is one word right after the name, and none for the last enemy but that nobody is left");
	strikes.clear();
	said.clear();
	orders = 0;
}

GroundItems::Item Loot(uint32_t id, Position off) { return {.id = id, .position = {Start.x + off.x, Start.y + off.y}, .name = "Buckler"}; }

void TheNearest() {
	// An enemy on screen comes before what is nearer to use, right after a kill and long after.
	for (const uint64_t later : {0, 20'000}) {
		NewGame();
		AddFoe(2, "Zombie", {10, 0}, 9);
		AddFoe(3, "Akara", {3, 3}, 1).friendly = true;
		Kill();
		Run(later);
		Act();
		Check(RunOut(4000) && strikes.size() == 1 && strikes[0].id == 2, "the key goes on to the nearest enemy and strikes it once");
		Check(said.size() == 1 && Begins(said[0], "Zombie, "), "named once, with its direction");
		Check(said[0].find_first_of("0123456789") == std::string::npos, "and no distance");
	}

	// Only loot near: a press meant for the enemy walks nowhere until it was told that nobody is left.
	NewGame();
	pile = Loot(9, {10, 8});
	AddFoe(1, "Fallen", {2, 0}, 1);
	Choose(1);
	Act();
	while (!foes.empty()) { ScreenReader::Speak("a long line", false); Update(); }
	said.clear();
	orders = 0;
	Act();
	Check(said == std::vector<std::string>{"No enemies"} && orders == 0, "a press before that says there is none, and does not walk");
	Act();
	Check(said.back() == "Buckler" && RunOut(5000) && orders > 0, "the next one takes the loot, and names it");
	NewGame();
	pile = Loot(9, {10, 8});
	Kill(); // which tells it
	Act();
	Check(said == std::vector<std::string>{"Buckler"} && RunOut(5000) && orders > 0, "told unasked, the first press does");

	// Nothing at all.
	NewGame();
	Act();
	Check(said == std::vector<std::string>{"Nothing near"} && strikes.empty() && orders == 0, "with nothing to act on that is said");

	// Nor with nothing but what the player has to choose: a townsperson, and what they dropped themselves.
	NewGame();
	AddFoe(3, "Akara", {3, 3}, 1).friendly = true;
	pile = Loot(9, {4, 0});
	OwnDropsService::Seen({});
	carried = {9};
	OwnDropsService::Tick(nullptr, now);
	Act();
	Check(said == std::vector<std::string>{"Nothing near"} && orders == 0, "F by itself takes neither a townsperson nor what the player dropped");
	TargetService::Choose(TargetService::Items(play.player, play.session, true)->front(), CurrentTarget::Source::Scanner);
	Act();
	Check(RunOut(4000) && watched.size() == 1 && watched[0].id == 9, "chosen, their own drop is picked up like any other");

	// The target found dead by the press itself.
	for (const bool another : {true, false}) {
		NewGame();
		AddFoe(1, "Fallen", {8, 0}, 1);
		AddFoe(3, "Akara", {10, 8}, 1).friendly = true;
		if (another) AddFoe(2, "Zombie", {10, 8}, 9);
		Choose(1);
		foes[0].life = 0;
		Update();
		said.clear();
		Act();
		if (another) {
			Check(RunOut(4000) && strikes.size() == 1 && strikes[0].id == 2, "the next one is struck");
			Check(said.size() == 2 && Begins(said[0], "Zombie, ") && said[1] == "Killed Fallen" && answers.size() == 1, "and is the answer, with the death told after it");
		} else Check(said == std::vector<std::string>{"No enemies"} && orders == 0, "with no other, only that there is none");
	}

	// Something chosen is what the key is for.
	NewGame();
	AddFoe(2, "Zombie", {10, 0}, 9);
	AddFoe(3, "Akara", {10, 8}, 1).friendly = true;
	Kill();
	Choose(3);
	Act();
	Check(RunOut(5000) && strikes.empty() && orders > 0, "a thing chosen comes before an enemy");

	// A held attack through two of the same name.
	NewGame();
	AddFoe(1, "Fallen", {8, 0}, 2);
	AddFoe(2, "Fallen", {8, 8}, 9);
	Press();
	Run(5000);
	Check(said.size() == 2 && Begins(said[0], "Fallen, ") && Begins(said[1], "Next, "), "the second of the same name is the next one");
	Release();

	// Held till nobody is left.
	NewGame();
	AddFoe(1, "Fallen", {8, 0}, 2);
	Press();
	Run(4000);
	Check(said.size() == 2 && said[1] == "No enemies" && answers.size() == 1, "that there is none left tells of the last death");
	Release();
}

// The game picks gold up by itself on the way there: the watch, not the walk, says whose it was.
void GoldTakenOnTheWay() {
	NewGame();
	pile = GroundItems::Item{.id = 9, .position = {Start.x + 12, Start.y}, .name = "42 gold", .gold = 42};
	purse = 100;
	const auto items = TargetService::Items(play.player, play.session, true);
	TargetService::Choose(items->front(), CurrentTarget::Source::Scanner);
	Act();
	Run(300);
	pile.reset();
	purse = 142;
	Run(1000);
	Check(MovementService::CurrentMode() == Mode::Idle && watched.size() == 1 && watched[0].id == 9 && watchedGold[0] == 100,
		"a pile gone during the walk is handed to the watch, with the gold of the press");
	Check(std::ranges::none_of(said, [](const std::string& line) { return line.starts_with("Gone"); }), "and is not said to be gone");
}

// ---- packs ----

void Pack(Command command) { (void)PackService::Run(play, command); }
const Entity* Aimed() {
	const auto* held = TargetService::Held().Get();
	return held ? &held->entity : nullptr;
}

void APackByOnePress() {
	NewGame();
	AddFoe(1, "Fallen", {10, 0}, 2);
	AddFoe(2, "Fallen", {13, 0}, 2);
	AddFoe(3, "Fallen", {16, 0}, 2);
	AddFoe(4, "Zombie", {-8, -8}, 9);
	Pack(Command::PackNext);
	Check(said.size() == 1 && said[0].starts_with("Fallen: 3, ") && answers.size() == 1 && Aimed() && Aimed()->id == 2,
		"B says how many and aims at the middle one");
	said.clear();
	Press();
	Run(9000);
	Check(strikes.size() == 6 && std::ranges::count(strikes, 4u, &Strike::id) == 0 && strikes[0].id == 2,
		"one press strikes through the pack, the middle one first, and stops: a fourth enemy is left alone");
	Check(MovementService::CurrentMode() == Mode::Idle && said == std::vector<std::string>{"Pack dead"}, "nothing is said but that the pack is dead");
	Check(!Aimed(), "and nothing is the target");
	Run(2000);
	Check(strikes.size() == 6, "the key held on does nothing");
	Release();
	Press();
	Run(6000);
	Check(!strikes.empty() && strikes.back().id == 4, "pressed anew it takes the nearest, as before");
	Release();

	NewGame();
	AddFoe(1, "Fallen", {8, 0}, 1);
	AddFoe(2, "Fallen", {11, 0}, 1);
	Pack(Command::PackNext);
	said.clear();
	Press();
	Run(6000);
	Check(said == std::vector<std::string>{"No enemies"}, "with nobody left on screen that is said, once");
	Release();
}

void ABossAndItsCrowd() {
	NewGame();
	AddFoe(1, "Fallen", {9, 0}, 1);
	AddFoe(2, "Bishibosh", {12, 0}, 2).unique = true;
	AddFoe(3, "Fallen", {15, 0}, 1);
	AddFoe(4, "Zombie", {-8, -8}, 9);
	Pack(Command::PackNext);
	Check(said.back().starts_with("Bishibosh, Fallen: 2, "), "the boss in front, and the count leaves it out");
	said.clear();
	lastLine = "Life 40"; // else its death is "Dead", as of any enemy named last
	Press();
	Run(9000);
	Check(strikes.front().id == 2 && std::ranges::count(strikes, 4u, &Strike::id) == 0, "the boss first, and nobody outside");
	Check(Times("Killed Bishibosh") == 1 && Times("Pack dead") == 1 && Times("Killed Fallen") == 0 && said.size() == 2,
		"its death is told, the others' are not, and then the pack's end");
	Release();

	NewGame();
	AddFoe(1, "Fallen", {5, 0}, 99);
	AddFoe(2, "Bishibosh", {12, 0}, 99).unique = true;
	Pack(Command::PackNearest);
	Check(said.back().starts_with("Fallen: 1, ") && said.back().ends_with(". Bishibosh"), "Ctrl+B says the boss behind the nearest one's place");
}

void AnotherChoiceEndsThePack() {
	NewGame();
	AddFoe(1, "Fallen", {8, 0}, 2);
	AddFoe(2, "Fallen", {11, 0}, 9);
	AddFoe(3, "Zombie", {-8, 0}, 9);
	Pack(Command::PackNext);
	TargetService::Choose(EntityOf(foes[0]), CurrentTarget::Source::Step);
	Check(!PackService::Active(), "Tab ends the pack");
	said.clear();
	Press();
	Run(4000);
	Check(Times("Pack dead") == 0 && std::ranges::any_of(strikes, [](const Strike& strike) { return strike.id != 1; }) && said.size() == 1,
		"after a kill the attack goes on as it does without a pack");
	Release();
}

void OnTheWay() {
	NewGame();
	AddFoe(1, "Fallen", {18, 2}, 9);
	AddFoe(2, "Fallen", {18, -5}, 9);
	Pack(Command::PackNearest);
	const uint32_t first = Aimed()->id;
	Press();
	uint32_t changes = 0, last = first;
	for (const uint64_t until = now + 3000; now < until && strikes.empty();) {
		Update();
		if (Aimed() && Aimed()->id != last) { ++changes; last = Aimed()->id; }
	}
	Check(!strikes.empty() && changes == 0 && strikes[0].id == first, "Ctrl+B does not turn round on the way");
	Release();

	// F on the next of a pack says no name, as the held key says none.
	NewGame();
	AddFoe(1, "Fallen", {8, 0}, 1);
	AddFoe(2, "Fallen", {11, 0}, 1);
	Pack(Command::PackNext);
	said.clear();
	Act();
	Run(6000);
	Act();
	Run(6000);
	Check(strikes.size() == 2 && said == std::vector<std::string>{"No enemies"}, "F twice through a pack of two: no name, only the end");

	// F on a pack walks up and strikes once; its aim dead on the way, the blow goes on to the next.
	NewGame();
	AddFoe(1, "Fallen", {14, 0}, 9);
	AddFoe(2, "Fallen", {20, 0}, 9);
	AddFoe(4, "Zombie", {-8, -8}, 9);
	Pack(Command::PackNearest);
	Act();
	Run(300);
	foes[0].life = 0;
	Run(5000);
	Check(strikes.size() == 1 && strikes[0].id == 2 && Times("Pack dead") == 0, "the blow goes on to the next of the pack");

	// A tapped F at a pack of which nobody is left ends with that as its outcome.
	NewGame();
	AddFoe(1, "Fallen", {14, 0}, 9);
	AddFoe(2, "Fallen", {17, 0}, 9);
	AddFoe(4, "Zombie", {-8, -8}, 9);
	Pack(Command::PackNearest);
	Act();
	Run(300);
	foes[0].life = foes[1].life = 0;
	said.clear();
	Run(3000);
	Check(strikes.empty() && said == std::vector<std::string>{"Pack dead"}, "and with the pack dead on the way, that is the outcome");
}

// Shift+Home to a pack's aim that dies on the way goes on to the next one.
void AWalkToAPack() {
	NewGame();
	AddFoe(1, "Fallen", {18, 0}, 9);
	AddFoe(2, "Fallen", {22, 4}, 9);
	Pack(Command::PackNearest);
	MovementService::BeginWalk(play);
	Run(300);
	foes[0].life = 0;
	Run(5000);
	Check(Apart(CellOf(standing), CellOf(foes[0].at)) <= 4 && Aimed() && Aimed()->id == 2, "the walk arrives at the next of the pack");
}

void GroundSkill() {
	NewGame();
	skill = 59; // Blizzard
	AddFoe(1, "Fallen", {10, 0}, 99);
	AddFoe(2, "Fallen", {15, 0}, 99);
	AddFoe(3, "Fallen", {20, 0}, 99);
	AddFoe(4, "Fallen", {20, 4}, 99);
	AddFoe(5, "Fallen", {20, -4}, 99);
	Pack(Command::PackNext);
	const Position aimed = Aimed()->position;
	Press();
	Run(1000);
	Release();
	Check(!spots.empty() && Apart(spots[0], aimed) <= 6 && (spots[0].x != aimed.x || spots[0].y != aimed.y), "a skill over an area lands among them");
	// A skill for one monster's ground stays at the monster.
	NewGame();
	skill = 62; // Hydra
	AddFoe(1, "Fallen", {10, 0}, 99);
	AddFoe(2, "Fallen", {15, 0}, 99);
	Pack(Command::PackNext);
	const Position at = Aimed()->position;
	Press();
	Run(1000);
	Release();
	Check(!spots.empty() && spots[0].x == at.x && spots[0].y == at.y, "Hydra goes at the aimed one");
}

void HomeAndW() {
	NewGame();
	AddFoe(1, "Fallen", {9, 0}, 99);
	AddFoe(2, "Fallen", {13, 0}, 99);
	Pack(Command::PackNearest);
	said.clear();
	Check(PackService::Say(play) && said.size() == 1 && said[0].starts_with("Fallen: 2, "), "Home says what is left of the pack");
	foes[0].life = 0;
	Run(1000);
	said.clear();
	Check(PackService::Say(play) && said.size() == 1 && said[0].starts_with("Fallen, ") && said[0].find(':') == std::string::npos,
		"one alone is said as any monster");

	NewGame();
	AddFoe(1, "Fallen", {20, 0}, 1);
	AddFoe(2, "Fallen", {24, 0}, 99);
	Pack(Command::PackNearest);
	said.clear();
	lastLine.clear();
	(void)requests.Down(Command::Toward, 0);
	requests.Begin(Command::Toward);
	Run(5000);
	foes[0].life = 0;
	Run(5000);
	requests.Up(Command::Toward);
	Check(Times("Fallen") == 0 && Times("Arrived, Fallen") + Times("Arrived") == 1, "W names no member and arrives once a hold, as the aim moves on");
}

// ---- objects ----

constexpr uint16_t ObjectBit = 0x0400, DoorBit = 0x0800;
// Where the objects of a test stand, with their cells in the level; `door`: shut, in a wall along its length.
Entity& AddThing(Position off, ObjectReach::Size size, bool door = false) {
	Entity thing;
	thing.id = 900 + static_cast<uint32_t>(things.size());
	thing.kind = EntityModel::Kind::Object;
	thing.category = door ? EntityModel::Category::Interactable : EntityModel::Category::Treasure;
	thing.name = door ? "Door" : "Chest";
	thing.unit = static_cast<uint8_t>(NativeActions::Unit::Object);
	thing.position = {std::floor(Start.x + off.x), std::floor(Start.y + off.y)};
	thing.size = size;
	if (door) thing.doorSpan = static_cast<uint16_t>(std::max(size.width, size.height));
	else thing.footprint = {static_cast<uint16_t>(size.width), static_cast<uint16_t>(size.height)};
	const int x = static_cast<int>(off.x) - size.width / 2, y = static_cast<int>(off.y) - size.height / 2;
	Fence(x, y, x + size.width - 1, y + size.height - 1, door ? DoorBit : ObjectBit);
	things.push_back(thing);
	return things.back();
}
// The act key on the last of them: once, and only from where the game takes it, at a stand or with a cell to spare.
void UsesIt(const std::string& where) {
	const Entity thing = things.back();
	TargetService::Choose(thing, CurrentTarget::Source::Scanner);
	Act();
	Check(RunOut(9000) && used.size() == 1 && used[0].id == thing.id, "it is used, once" + where);
	const auto spot = Play::SpotOf(*Play::UsedFrom(thing), used[0].from);
	Check(spot == ObjectReach::Spot::Inside || (spot == ObjectReach::Spot::Edge && !used[0].moving), "from where the host takes it too" + where);
	Check(Times(Strings::Current().walkGoingRound) == 0 && orders <= 12, "with no stop on the way" + where);
}
std::string Of(Position off, ObjectReach::Size size) {
	return " (" + std::to_string(size.width) + "x" + std::to_string(size.height) + " at " + std::to_string(static_cast<int>(off.x)) + "," + std::to_string(static_cast<int>(off.y)) + ")";
}

// The owner's beds and chests, refused again and again: the walk counted as there from too far off.
void ObjectsFromEverySide() {
	for (const uint64_t lag : {0, 300})
		for (const ObjectReach::Size size : {ObjectReach::Size{1, 1}, ObjectReach::Size{1, 2}, ObjectReach::Size{2, 1}, ObjectReach::Size{3, 2}, ObjectReach::Size{4, 2}})
			for (const int away : {5, 18})
				for (int x = -1; x <= 1; ++x)
					for (int y = -1; y <= 1; ++y) {
						if (!x && !y) continue;
						const Position off{static_cast<double>(x * away), static_cast<double>(y * away + 1)};
						NewGame();
						lagMs = lag;
						AddThing(off, size);
						UsesIt(Of(off, size));
					}
}

// The bed in the hut, with its head and one side to the walls.
void ACornerOfAHut() {
	for (const Position off : {Position{-15, -12}, Position{6, 7}, Position{-4, 9}}) {
		NewGame();
		const int x = static_cast<int>(off.x), y = static_cast<int>(off.y);
		Fence(x - 6, y - 2, x + 6, y - 2);
		Fence(x - 3, y - 2, x - 3, y + 6);
		AddThing(off, {4, 2});
		UsesIt(Of(off, {4, 2}) + " in a corner");
	}
}

void DoorsFromBothSides() {
	for (const double way : {-14.0, -4.0, 4.0, 14.0})
		for (const bool across : {true, false}) {
			NewGame();
			const Position off = across ? Position{5, way} : Position{way, 5};
			const ObjectReach::Size size = across ? ObjectReach::Size{4, 1} : ObjectReach::Size{1, 4};
			if (across) Fence(-60, static_cast<int>(way), 60, static_cast<int>(way));
			else Fence(static_cast<int>(way), -60, static_cast<int>(way), 60);
			AddThing(off, size, true);
			UsesIt(Of(off, size) + ", a door in a wall");
			Check((used[0].from.x - things.back().position.x) * (across ? 0 : way) <= 0 && (used[0].from.y - things.back().position.y) * (across ? way : 0) <= 0,
				"from the player's own side of it");
		}
}

// An open door is shut from outside its doorway, also by one who stands in it.
void OpenDoorsFromOutside() {
	for (const double way : {-14.0, -4.0, 0.0, 1.0, 4.0, 14.0})
		for (const bool across : {true, false}) {
			NewGame();
			const Position off = across ? Position{0, way} : Position{way, 0};
			const ObjectReach::Size size = across ? ObjectReach::Size{4, 1} : ObjectReach::Size{1, 4};
			const int line = static_cast<int>(way);
			if (across) { Fence(-60, line, -3, line); Fence(3, line, 60, line); }
			else { Fence(line, -60, line, -3); Fence(line, 3, line, 60); }
			Entity door = AddThing({40, 40}, size);
			door.position = {std::floor(Start.x + off.x), std::floor(Start.y + off.y)};
			door.footprint = {};
			door.openDoor = true;
			things.back() = door;
			UsesIt(Of(off, size) + ", an open door");
			Check(std::abs(across ? used[0].from.y - door.position.y : used[0].from.x - door.position.x) >= 2, "with the body out of its doorway" + Of(off, size));
		}
}

// W to an object ends where F can use it at once.
void WToAnObject() {
	for (const ObjectReach::Size size : {ObjectReach::Size{1, 1}, ObjectReach::Size{4, 2}})
		for (const Position off : {Position{14, 0}, Position{-14, 3}, Position{2, 14}, Position{-5, -14}}) {
			NewGame();
			AddThing(off, size);
			TargetService::Choose(things.back(), CurrentTarget::Source::Scanner);
			(void)requests.Down(Command::Toward, 0);
			requests.Begin(Command::Toward);
			Run(4000);
			Check(Play::AtThing(things.back(), CellOf(standing)) && TimesBegun("Arrived") == 1 && !moving, "W goes up to where it is used from, and says so once" + Of(off, size));
			requests.Up(Command::Toward);
			Run(200);
			const auto given = orders;
			Act();
			Check(RunOut(1000) && used.size() == 1 && orders == given, "and F then uses it without a step" + Of(off, size));
		}
}

// The game's own word is the last: where it bars the use, another cell is tried, and in the end that is told.
void WhereTheGameBarsIt() {
	using NativeObjectUse::Answer;
	NewGame();
	AddThing({12, 0}, {1, 1});
	const double middle = things.back().position.x;
	gamesAnswer = [&](Position at) { return at.x < middle ? Answer::Barred : Answer::Takes; };
	TargetService::Choose(things.back(), CurrentTarget::Source::Scanner);
	Act();
	Check(RunOut(20000) && used.size() == 1 && used[0].from.x >= middle && denied > 0, "barred on the near side, it is used from the far one");
	for (const Answer answer : {Answer::Barred, Answer::TooFar}) {
		NewGame();
		AddThing({12, 0}, {1, 1});
		gamesAnswer = [&](Position) { return answer; };
		TargetService::Choose(things.back(), CurrentTarget::Source::Scanner);
		Act();
		Check(RunOut(60000) && used.empty(), "barred from everywhere, it comes to an end and nothing is sent");
		Check(denied <= 36 && TimesBegun(Phrase::Bare(Strings::Current().targetOutOfReach)) == 1, "once every cell has been tried, and that is told");
	}
	// Past a fence all round there is no cell to walk to.
	NewGame();
	AddThing({12, 0}, {1, 1});
	Box({12, 0}, 6);
	TargetService::Choose(things.back(), CurrentTarget::Source::Scanner);
	Act();
	Check(RunOut(9000) && used.empty() && TimesBegun("Refused") == 0 && !said.empty(), "behind a fence it is told as no way, not as refused");
}

int main() {
	ObjectsFromEverySide();
	ACornerOfAHut();
	DoorsFromBothSides();
	OpenDoorsFromOutside();
	WToAnObject();
	WhereTheGameBarsIt();
	APackByOnePress();
	ABossAndItsCrowd();
	AnotherChoiceEndsThePack();
	OnTheWay();
	AWalkToAPack();
	GroundSkill();
	HomeAndW();
	GoldTakenOnTheWay();
	ATap();
	TheActKey();
	AKeyAsItDies();
	TheNearest();
	AHold();
	AtAnyPace();
	AKillOnTheWay();
	NothingToDo();
	OutOfReach();
	AWallBetween();
	NoStepWithShift();
	ItWalksOff();
	OffTheScreen();
	SomebodyInTheWay();
	GroundTheGameRefuses();
	ALoopOfTwoPlaces();
	NoLongWayRoundToAnEnemyInSight();
	TheWeaponsReach();
	W();
	Passed();
	return 0;
}
