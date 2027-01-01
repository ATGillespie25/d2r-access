// Stretches of the owner's play of 2026-12-30 told again by the rules of news_board.h: the same keys and events at the
// times the log gives, and exactly these lines sent, in this order. The deaths go through KillNotice and the names
// through TargetService, as in the game; the enemies about, the clock and the screen reader are stand-ins.
#include "async_log.h"
#include "body_state.h"
#include "combat_target.h"
#include "game_session.h"
#include "kill_notice.h"
#include "act_watch.h"
#include "map_survey_service.h"
#include "movement_service.h"
#include "native_actions.h"
#include "native_entities.h"
#include "native_ground_items.h"
#include "news.h"
#include "pack_service.h"
#include "phrase.h"
#include "play_scene.h"
#include "play_screen.h"
#include "screen_reader.h"
#include "speech_strings.h"
#include "target_service.h"
#include "test_support.h"
#include "tutorial.h"

#include <windows.h>

#include <algorithm>
#include <string>
#include <vector>

using namespace D2RAccess;
using EntityModel::Entity;
using Lines = std::vector<std::string>;

namespace {
constexpr uint64_t LineMs = 450; // SEEN in the same log: 400 to 700 from sending a line to silence
uint64_t now = 0, origin = 1'000'000, spokenAt = 0;
Lines sent;
std::vector<Entity> foes;
std::vector<uint32_t> corpses; // the game holds them dead
GameSession::Handler session = nullptr;
bool inPlay = true, readable = true;
BodyState::Reading body{.read = true, .body = BodyState::Body::Standing};
}

extern "C" {
ULONGLONG WINAPI FixtureTicks() { return now; }
extern decltype(&FixtureTicks) const __imp_GetTickCount64 = &FixtureTicks;
}
namespace D2RAccess::ScreenReader {
void Speak(std::string_view text, bool) { sent.emplace_back(text); spokenAt = now; }
bool Quiet() { return now - spokenAt >= LineMs; }
bool JustSaid(std::string_view name) { return !sent.empty() && Phrase::Leads(name, sent.back()); }
void Withhold(std::string_view, std::string_view, std::string_view) {}
}
namespace D2RAccess::GameSession {
Play::Lifecycle Now() { return {true, 42, 1, 0, 2, 0, 0}; }
bool Subscribe(const char*, Kinds, Handler handler) { session = handler; return true; }
void Unsubscribe(Handler) {}
}
namespace D2RAccess::PlayScreen { bool InPlay() { return inPlay; } }
namespace D2RAccess::BodyState { const Reading& Now() { return body; } }
namespace D2RAccess::Tutorial { bool Busy() { return false; } }
namespace D2RAccess::MovementService { Mode CurrentMode() { return Mode::Idle; } bool Underway() { return false; } }
namespace D2RAccess::ActWatch { bool Owes() { return false; } }
namespace D2RAccess::MapSurveyService { std::string Worded(const MapSurvey::Landmark& landmark, bool) { return landmark.entity.name; } }
namespace D2RAccess::NativeEntities {
bool Read(uint32_t, uint64_t, std::vector<Entity>& entities, const Reach&) { entities = foes; return true; }
std::vector<uint32_t> LastDeadMonsters() { return corpses; }
}
namespace D2RAccess::NativeGroundItems {
bool Read(uint32_t, uint64_t, GroundItems::Snapshot&) { return false; }
bool ReadLevel(uint32_t, uint64_t, GroundItems::Snapshot&) { return false; }
}
namespace D2RAccess::GroundItems::LootFilter { bool Loops(const Item&) { return true; } }
namespace D2RAccess::Play {
bool Look(const Lifecycle&, Scene& scene, bool, bool, const std::optional<Errand>&) { scene.entities = foes; scene.dead = corpses; return scene.read = readable; }
std::vector<CombatTarget::Candidate> Monsters(const Scene& scene) {
	std::vector<CombatTarget::Candidate> found;
	for (const auto& foe : scene.entities) found.push_back({.entity = foe, .steps = 1, .sight = true});
	return found;
}
std::string NameOf(const Entity& entity) { return entity.name; }
std::string RankedName(const Entity& entity) { return entity.name; }
}

namespace {
// The seconds and hundredths of the log's clock, which run on past the minute.
void To(double seconds) {
	for (const auto until = origin + static_cast<uint64_t>(seconds * 1000 + 0.5); now < until;) {
		now = std::min<uint64_t>(now + 25, until);
		PackService::Tick(GameSession::Now(), now);
		KillNotice::Tick(GameSession::Now(), now);
		News::Tick();
	}
}
void Begin(double seconds) {
	News::Unregister();
	(void)News::Register(nullptr);
	TargetService::Reset();
	KillNotice::Clear();
	PackService::Reset();
	sent.clear();
	foes.clear();
	corpses.clear();
	origin += 1'000'000;
	now = origin + static_cast<uint64_t>(seconds * 1000);
	spokenAt = now - 10'000;
}
Entity& Foe(uint32_t id, const char* name) {
	Entity foe{.id = id, .kind = EntityModel::Kind::Enemy, .name = name};
	foe.unit = static_cast<uint8_t>(NativeActions::Unit::Monster);
	return foes.emplace_back(foe);
}
// Tab, or F: the enemy's name and way cut in on whatever is said.
void Key(double at, uint32_t id, const char* way) {
	To(at);
	const auto foe = *std::ranges::find(foes, id, &Entity::id);
	ScreenReader::Speak(foe.name + ", " + way, true);
	TargetService::Choose(foe, CurrentTarget::Source::Step);
	TargetService::Named(foe);
}
// The answer to another key.
void Answer(double at, const char* text) { To(at); ScreenReader::Speak(text, true); }
void Fights(double at) { To(at); News::Fought(); }
void Dies(double at, uint32_t id) {
	Fights(at);
	const auto foe = std::ranges::find(foes, id, &Entity::id);
	const Entity dead = *foe;
	foes.erase(foe);
	KillNotice::Died(dead, false);
	News::Tick();
}
// A thing on the ground or to be opened, taken with F or J: named, and what came of it.
Entity Thing(uint32_t id, const char* name) { return {.id = id, .kind = EntityModel::Kind::Item, .name = name}; }
void Name(double at, const Entity& thing) { To(at); TargetService::SayStart(thing); }
void Outcome(double at, const Entity& thing, const char* Strings::Table::* format, News::Kind kind = News::Kind::Outcome) {
	To(at);
	TargetService::NoteOutcome(thing, Strings::Current().*format, kind);
}
void Expect(double until, const Lines& lines, const char* what) {
	To(until);
	if (sent != lines) for (const auto& line : sent) std::cerr << "  " << line << '\n';
	Check(sent == lines, what);
}

// 12:28:51 to 12:29:01
void ALevelInAFight() {
	Begin(50);
	Foe(1, "Quill Rat"); Foe(2, "Quill Rat"); Foe(3, "Zombie"); Foe(4, "Zombie"); Foe(5, "Zombie"); Foe(6, "Quill Rat");
	Key(50.3, 1, "left, 2");
	Dies(51.55, 1);
	Key(51.59, 2, "left, 3");
	Key(52.52, 3, "left, 9");
	std::erase_if(foes, [](const Entity& foe) { return foe.id == 2; }); // it is not heard of again
	Dies(54.10, 3);
	Key(54.22, 4, "left, 1");
	Key(55.27, 5, "left, 1");
	std::erase_if(foes, [](const Entity& foe) { return foe.id == 4; });
	Dies(55.92, 5);
	To(56.20);
	News::Note(News::Kind::Level, "Level 3. Stat points: 10, skill points: 1");
	Key(56.29, 6, "right, 4");
	Dies(57.42, 6);
	const auto chest = Thing(7, "Chest");
	Name(58.07, chest);
	Answer(59.28, "No loot");
	Outcome(59.74, chest, &Strings::Table::outcomeUsed);
	Expect(61.5, {"Quill Rat, left, 2", "Dead", "Quill Rat, left, 3", "Zombie, left, 9", "Dead", "Zombie, left, 1", "Zombie, left, 1", "Dead",
		"Quill Rat, right, 4", "No enemies", "Level 3. Stat points: 10, skill points: 1", "Chest", "No loot", "Used, Chest"},
		"a level gained in a fight is heard once, after it, and the last death says that nobody is left");
}

// 12:30:25 to 12:30:41
void ACrowd() {
	Begin(24);
	for (uint32_t id = 1; id <= 4; ++id) Foe(id, "Fallen");
	Foe(5, "Zombie");
	Key(24.4, 1, "down right, 2");
	Dies(25.59, 1);
	Key(25.69, 2, "down right");
	Name(25.88, foes[0]); // F again: just named
	Key(26.06, 2, "down right, 3");
	Dies(26.62, 2);
	Key(26.99, 3, "down right, 4");
	Dies(28.36, 3);
	Key(28.76, 4, "down right, 12");
	Dies(31.22, 4);
	Key(31.72, 5, "down right, 10");
	Dies(40.77, 5);
	Expect(45, {"Fallen, down right, 2", "Dead", "Fallen, down right", "Fallen, down right, 3", "Dead", "Fallen, down right, 4", "Dead",
		"Fallen, down right, 12", "Dead", "Zombie, down right, 10", "No enemies"},
		"a death is one word while the name is the last thing said, however long the fight took");
}

// 12:31:43 to 12:31:55, with F as it has worked since, which takes the enemies before the loot
void AFightAndLoot() {
	Begin(40);
	Foe(1, "Fallen"); Foe(2, "Fallen"); Foe(3, "Fallen"); Foe(4, "Zombie"); Foe(5, "Fallen"); Foe(6, "Zombie"); Foe(7, "Zombie"); Foe(8, "Fallen");
	Dies(43.39, 1);
	Key(43.46, 2, "left, 3");
	Key(44.44, 3, "up, 2");
	Dies(45.06, 3);
	Key(45.24, 4, "up");
	Key(46.79, 5, "down left, 2");
	Dies(47.43, 5);
	Key(47.63, 6, "up left");
	Key(47.84, 6, "up left, 4");
	Key(49.18, 7, "left, 2");
	Dies(49.99, 7);
	Key(50.19, 4, "left");
	Dies(50.94, 4);
	std::erase_if(foes, [](const Entity& foe) { return foe.id == 2 || foe.id == 6; });
	Key(50.96, 8, "up left");
	To(51.4);
	News::Note(News::Kind::Gold, "3 gold");
	Dies(52.81, 8);
	const auto armour = Thing(9, "Quilted Armor, socketed");
	Name(53.29, armour);
	Outcome(53.8, armour, &Strings::Table::outcomePickedUp, News::Kind::PickedUp);
	Expect(57, {"Killed Fallen", "Fallen, left, 3", "Fallen, up, 2", "Dead", "Zombie, up", "Fallen, down left, 2", "Dead", "Zombie, up left", "Zombie, up left, 4",
		"Zombie, left, 2", "Dead", "Zombie, left", "Dead", "Fallen, up left", "No enemies", "3 gold", "Quilted Armor, socketed", "Picked up"},
		"nothing of ours cuts off an answer, and gold waits for the fight to be over");

	// The potion chosen with J, and Tab pressed on the way to it.
	Begin(40);
	Foe(1, "Zombie");
	const auto potion = Thing(2, "Light Mana Potion");
	Name(47.5, potion);
	Key(47.84, 1, "up left, 4");
	Outcome(47.9, potion, &Strings::Table::outcomePickedUp, News::Kind::PickedUp);
	Expect(50, {"Light Mana Potion", "Zombie, up left, 4", "Picked up, Light Mana Potion"}, "with another name heard since, the outcome carries its own");
}

// 12:26:57 and 12:27:54
void Arriving() {
	const auto enter = [] {
		GameSession::Event event{.kind = GameSession::Kind::Level};
		event.before.level = 1;
		event.now.level = 2;
		session(nullptr, event);
	};
	Begin(57);
	Answer(57, "Warriv's caravan");
	News::Note(News::Kind::Drop, "Ring, left");
	enter();
	News::Note(News::Kind::Townsfolk, "Warriv, down left, 7");
	News::Note(News::Kind::Area, "Rogue Encampment"); // of the same moment (game_text_reader)
	Expect(61, {"Warriv's caravan", "Rogue Encampment", "Warriv, down left, 7"}, "the area leads what is in it, and nothing of the old one follows");
}

// What is only new, and each way the wait for it ends.
void WhatIsNew() {
	const char* const level = "Level 3";
	Begin(0);
	Foe(1, "Fallen");
	News::Note(News::Kind::Level, level);
	Expect(300, {}, "with an enemy on screen it waits, however long that stands there");
	foes.clear(); // out of sight, and alive
	Expect(301, {level}, "until it has left, dead or not");

	Begin(0);
	inPlay = false;
	News::Note(News::Kind::Level, level);
	News::Note(News::Kind::Effect, "Poisoned");
	Expect(300, {"Poisoned"}, "with a window open it waits, and what is urgent does not");
	inPlay = true;
	Expect(301, {"Poisoned", level}, "until that is shut");

	Begin(0);
	Foe(1, "Fallen");
	readable = false;
	News::Note(News::Kind::Level, level);
	Expect(1, {level}, "a world that can't be read keeps nothing back");
	Dies(2, 1);
	Expect(4, {level, "Killed Fallen"}, "and nobody is said to be left on the strength of it");
	readable = true;
}

// 14:08:28 of 2026-12-31: the look that found nobody alive came before the one that notices the death, and "Found, Den of
// Evil" went out in between.
void TheOutcomeBeforeWhatIsNew() {
	Begin(27);
	const Entity beast = Foe(19, "Gargantuan Beast");
	News::Note(News::Kind::PlaceFound, "Found, Den of Evil");
	To(27.74);
	KillNotice::Struck(GameSession::Now(), beast, now);
	To(27.76); // the watch has just begun to wait for its next look
	foes.clear();
	corpses = {19};
	Expect(30, {"No enemies", "Found, Den of Evil"}, "the fight's outcome comes before what is only new, whoever sees the corpse first");

	Begin(0);
	const Entity away = Foe(20, "Fallen");
	KillNotice::Struck(GameSession::Now(), away, now);
	News::Note(News::Kind::PlaceFound, "Found, Den of Evil");
	foes.clear();
	Expect(1, {"Found, Den of Evil"}, "one struck at that has only gone out of sight keeps nothing back");
}

// What the stretches have none of.
void WhoDied() {
	Begin(0);
	for (uint32_t id = 1; id <= 5; ++id) Foe(id, "Fallen");
	foes[3].name = "Rakanishu";
	foes[3].enemy.important = true;
	Key(1, 5, "left, 3");
	for (const uint32_t id : {1u, 2u, 3u, 4u}) Dies(1.1, id);
	Expect(3, {"Fallen, left, 3", "Killed 3", "Killed Rakanishu"}, "deaths of others than the one just named, a unique's with its name");
	Dies(8, 5);
	Expect(12, {"Fallen, left, 3", "Killed 3", "Killed Rakanishu", "No enemies"}, "the last one's is told by that");

	Begin(0);
	Foe(1, "Fallen"); Foe(2, "Fallen");
	Dies(1, 1);
	Dies(1.2, 2);
	Expect(4, {"Killed Fallen", "No enemies"}, "said while one was left, and none a moment later");
}
}

// 19:28:44 of the second run that day: the first Fallen dead, Tab to another, which stood a step past the edge of the screen
// by the time the news could be told.
void OneLeftOutOfSight() {
	Begin(43);
	Foe(28, "Fallen"); Foe(182, "Fallen");
	Key(43.2, 28, "up left, 10");
	Dies(43.87, 28);
	Key(43.95, 182, "up, 14");
	const auto away = foes;
	foes.clear();
	Dies(44, (foes = away, foes.push_back({.id = 29, .kind = EntityModel::Kind::Enemy, .name = "Zombie"}), 29));
	foes.clear();
	Expect(46, {"Fallen, up left, 10", "Dead", "Fallen, up, 14", "Killed Zombie"}, "nobody on screen is not nobody left while the enemy chosen lives");
	foes = away;
	Dies(47, 182);
	TargetService::Finish(away[0], "dead, and said so");
	Expect(49, {"Fallen, up left, 10", "Dead", "Fallen, up, 14", "Killed Zombie", "No enemies"}, "its own death leaves none");
}

// A refusal carries its name even right after it was said: what still lies there has to be known.
// 23:03:23: the skill key was held as the player died, and "Fallen, left" came 6 s later, behind the death screen's words.
void ThePlayerDies() {
	Begin(23.4);
	Foe(8, "Fallen");
	To(23.4);
	ScreenReader::Speak("Fallen, right", true);
	News::Note({.kind = News::Kind::NextEnemy, .words = [] { return std::string("Fallen, left"); }, .about = 8});
	body.body = BodyState::Body::Down;
	ScreenReader::Speak("claudetest was slain by Fallen. You have died. Press ESC to continue.", true);
	Expect(40, {"Fallen, right", "claudetest was slain by Fallen. You have died. Press ESC to continue."}, "to the dead nobody is next");
	body.body = BodyState::Body::Standing;
}

void Refused() {
	Begin(0);
	const auto bow = Thing(1, "Short Bow");
	Name(1, bow);
	Outcome(2, bow, &Strings::Table::outcomeRefused);
	Expect(4, {"Short Bow", "Refused, Short Bow"}, "a bag that is full refuses by name");
}

// A pack, whose members die with nobody but its own look to notice.
void B(double at) { To(at); (void)PackService::Run(GameSession::Now(), Play::Command::PackNext); }
void Falls(double at, uint32_t id) {
	Fights(at);
	std::erase_if(foes, [id](const Entity& foe) { return foe.id == id; });
	corpses.push_back(id);
}
void Crowd(bool others) {
	for (uint32_t id = 1; id <= 3; ++id) Foe(id, "Fallen");
	if (others) Foe(9, "Zombie").position = {20, 0};
}

void Packs() {
	Begin(0);
	Crowd(true);
	B(1);
	Falls(2, 1); Falls(3, 2);
	Expect(5, {"Fallen: 3"}, "a member's death is not told, and no turn to the next");
	Falls(6, 3);
	Expect(9, {"Fallen: 3", "Pack dead"}, "the end is one line while others are left");

	Begin(0);
	Crowd(false);
	B(1);
	Falls(2, 1); Falls(2, 2); Falls(2, 3);
	Expect(6, {"Fallen: 3", "No enemies"}, "with nobody left, that is the line, once");

	Begin(0);
	Crowd(true);
	foes[1].name = "Bishibosh";
	foes[1].enemy.important = true;
	B(1);
	Falls(2, 1);
	Answer(2.5, "Life 40");
	Falls(3, 2);
	Expect(5, {"Bishibosh, Fallen: 2", "Life 40", "Killed Bishibosh"}, "the boss's death is told");
	Falls(6, 3);
	Expect(9, {"Bishibosh, Fallen: 2", "Life 40", "Killed Bishibosh", "Pack dead"}, "and then the end");

	Begin(0);
	Foe(1, "Fallen");
	Foe(9, "Zombie").position = {20, 0};
	B(1);
	Answer(1.5, "Life 40");
	Falls(2, 1);
	Expect(5, {"Fallen", "Life 40", "Killed Fallen"}, "a pack of one is told as any monster");

	Begin(0);
	Crowd(true);
	B(1);
	To(2);
	std::erase_if(foes, [](const Entity& foe) { return foe.id != 9; });
	Expect(5, {"Fallen: 3", "Gone"}, "lost without being seen dead, they are gone, by the word alone right after their name");
}

int main() {
	Packs(); OneLeftOutOfSight(); Refused(); ThePlayerDies();
	ALevelInAFight(); ACrowd(); AFightAndLoot(); Arriving(); WhatIsNew(); TheOutcomeBeforeWhatIsNew(); WhoDied();
	Passed();
	return 0;
}
