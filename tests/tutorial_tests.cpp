#include "key_bindings.h"
#include "service_keys.h"
#include "tutorial.h"
#include "tutorial_keys.h"
#include "tutorial_text.h"
#include "test_support.h"

#include <algorithm>
#include <string>
#include <vector>

using namespace D2RAccess::Tutorial;
namespace Text = D2RAccess::TutorialText;
namespace Keys = D2RAccess::TutorialKeys;
namespace Play = D2RAccess::Play;
namespace {
// As the service goes on, with a pad and the radar.
void Next(Guide& guide) { guide.Advance(); guide.Skip({.pad = true, .radar = true}); }

void Steps() {
	Guide guide;
	Check(guide.Finished() && !guide.Done(~Signals{0}), "a guide not started has nothing to finish");
	guide.Start(Step::Vitals);
	Check(!guide.Done(0), "the first step waits for its action");
	guide.Notice(Bit(Signal::Wall));
	Check(!guide.Done(0), "another step's action does not finish this one");
	guide.Notice(Bit(Signal::Vitals));
	Check(guide.Done(0), "the life and mana readout finishes the first step");
	Next(guide);
	Check(guide.Current() == Step::Radar && !guide.Done(0),
		"an action done before its step was current is asked for again: each step teaches its own");
	guide.Notice(Bit(Signal::Wall));
	Check(guide.Done(0), "a wall heard on the radar step finishes it");
	Next(guide);
	Check(guide.Current() == Step::Sounds && !guide.Done(Bit(Signal::Wall)),
		"the world's sounds come after the radar's, and another wall does not end their lesson");
	guide.Notice(Bit(Signal::HeardSounds));
	Check(guide.Done(0), "the lesson ends once its sounds have played");
	Next(guide);
	Check(guide.Current() == Step::Scanner, "then the scanner");
}

void States() {
	Guide guide;
	guide.Start(Step::LeaveTown);
	Check(!guide.Done(Bit(Signal::InTown)), "being in the camp does not leave it");
	Check(guide.Done(Bit(Signal::InBloodMoor)), "being in the Blood Moor finishes leaving the camp");
	Next(guide);
	guide.Notice(Bit(Signal::RoomWays));
	Check(!guide.Done(0), "outdoors the ways out of a room are not asked: they say nothing there (a tester)");
	guide.Notice(Bit(Signal::Terrain));
	Check(guide.Done(0), "the terrain overview finishes the surroundings step");
	Next(guide);
	guide.Notice(Bit(Signal::Kill));
	Check(guide.Current() == Step::Fight && guide.Done(0), "a monster killed finishes the fight, gold or not (a tester)");
	Next(guide);
	Check(guide.Done(Bit(Signal::InDen)), "being in the Den finds it");
	Next(guide);
	Check(guide.Current() == Step::DenRooms && !guide.Done(Bit(Signal::InDen)), "inside, the rooms' ways out are asked for");
	guide.Notice(Bit(Signal::RoomWays));
	Check(guide.Done(0), "asking for them finishes the step");
	Next(guide);
	Check(guide.Current() == Step::ClearDen && guide.Done(Bit(Signal::DenCleared)), "then the Den is cleared");
	guide.Start(Step::Talk);
	Check(guide.Done(Bit(Signal::TalkedToAkara)), "a quest Akara already gave passes the talking step");
	guide.Start(Step::Scanner);
	guide.Notice(Bit(Signal::ScannedAkara));
	Check(!guide.Done(0), "the scanner step asks for Warriv, the NPC nearest the start, not Akara");
	guide.Notice(Bit(Signal::ScannedWarriv));
	Check(guide.Done(0), "Warriv named finishes the scanner step");
	Next(guide);
	Check(guide.Current() == Step::MeetWarriv && !guide.Done(Bit(Signal::TalkedToAkara)),
		"talking to Warriv comes next, and another NPC's menu does not finish it");
	Check(guide.Done(Bit(Signal::TalkedToWarriv)), "Warriv's menu finishes it");
	Next(guide);
	Check(guide.Current() == Step::FindAkara, "then Akara, found with the scanner");
	guide.Start(Step::Reward);
	Check(!guide.Done(Bit(Signal::InTown) | Bit(Signal::DenCleared)), "back in the camp is not yet the reward");
	Check(guide.Done(Bit(Signal::DenDone)), "the quest done finishes the reward step");
	Check(!guide.Done(Bit(Signal::TalkedToAkara)), "Akara spoken to before the Den does not");
	guide.Notice(Bit(Signal::RewardTalk));
	Check(guide.Done(Bit(Signal::InTown)), "her menu back from the Den does, the reward given or not (the user)");
	Next(guide);
	Check(guide.Current() == Step::Shop && !guide.Done(Bit(Signal::InTown) | Bit(Signal::DenDone)),
		"then Akara's shop, which the reward alone does not finish");
	Check(guide.Done(Bit(Signal::Shopped)), "a shop visited since the reward finishes it");
	Next(guide);
	Check(guide.Current() == Step::SpendSkill && !guide.Done(Bit(Signal::Shopped) | Bit(Signal::DenDone)),
		"then the reward's skill point, still unspent");
	Check(guide.Done(Bit(Signal::SkillsSpent)), "no skill point left finishes it");
	Next(guide);
	Check(guide.Current() == Step::Waypoint && !guide.Done(~Bit(Signal::Waypoint)),
		"then a waypoint, which nothing done so far finishes");
	guide.Notice(Bit(Signal::Waypoint));
	Check(guide.Done(0), "the camp's waypoint menu opened finishes it");
	Next(guide);
	Check(guide.Finished() && !guide.Done(~Signals{0}), "past the last step nothing remains");
	Next(guide);
	Check(guide.Finished(), "advancing past the end stays at the end");
}

// The keyboard's own lessons: each is passed by the command it practises, on whatever key that is.
void KeyboardSteps() {
	using Play::Command;
	const auto passes = [](Step step, std::initializer_list<Command> commands) {
		Guide guide;
		guide.Start(step);
		for (const Command command : commands) {
			Check(!guide.Done(0), "not passed before the last of its commands");
			Carried(command);
			guide.Notice(TakePosted());
		}
		return guide.Done(0);
	};
	(void)TakePosted();
	Check(passes(Step::Objects, {Command::ObjectNext}) && passes(Step::Objects, {Command::ObjectNearest}), "any jump to an object is the objects' lesson");
	Check(passes(Step::Explore, {Command::UnexploredNext, Command::Act}), "exploring is choosing the ground, then going there");
	Check(!passes(Step::Explore, {Command::Act}) && !passes(Step::Explore, {Command::UnexploredNext}), "and neither alone");
	Check(passes(Step::Loot, {Command::LootNext}), "asking for loot is enough: there may be none");
	Check(!passes(Step::Objects, {Command::ExitNext}) && !passes(Step::Loot, {Command::Stop}), "another command passes nothing");
	Guide guide;
	guide.Start(Step::Choose);
	Check(!guide.Done(Bit(Signal::TalkedToAkara)) && guide.Done(Bit(Signal::ScannedWarriv)), "Warriv named passes the first choice");
	guide.Start(Step::AssignSkill);
	Check(guide.Passed(Bit(Signal::SkillAssigned)), "a skill put on a key at the level-up is not asked for again");
	guide.Start(Step::CastSkill);
	Check(guide.Passed(Bit(Signal::SkillCast)) && !guide.Passed(Bit(Signal::SkillAssigned)), "nor one cast");
	guide.Start(Step::Steer);
	guide.Notice(Bit(Signal::Steered));
	Check(guide.Done(0), "steering passes its own");
}

// "Next message" gets the player out of every lesson, whatever it waits for.
void Leaving() {
	Check(OnNext(false, false, false) == Forward::Browse && OnNext(false, true, false) == Forward::Browse, "among older messages it goes on by one");
	Check(OnNext(true, true, false) == Forward::Hurry && OnNext(true, true, true) == Forward::Hurry, "a message still to come comes at once");
	Check(OnNext(true, false, false) == Forward::Leave, "a lesson that waits is left");
	Check(OnNext(true, false, true) == Forward::Browse, "past the farewell there is nothing to leave");
	History history;
	Check(history.AtNewest(), "with nothing said yet, nothing is newer");
	history.Add("one");
	history.Add("two");
	Check(history.AtNewest(), "a new message is where the reader stands");
	history.Previous();
	Check(!history.AtNewest(), "gone back, it is not");
	history.Next();
	Check(history.AtNewest(), "and forth again, it is");
}

void AheadOfTheTutorial() {
	Guide guide;
	guide.Start(Step::Fight);
	Check(!guide.Passed(Bit(Signal::InDen)), "in the Den a fight is still to be had");
	Check(guide.Passed(Bit(Signal::DenCleared)) && guide.Done(Bit(Signal::DenCleared)),
		"the Den cleared passes the steps on the way to it, so the tutorial is never left behind");
	for (auto step : {Step::LeaveTown, Step::Surroundings, Step::Explore, Step::Loot, Step::AssignSkill, Step::CastSkill, Step::Steer,
			Step::FindDen, Step::DenRooms}) {
		guide.Start(step);
		Check(guide.Passed(Bit(Signal::DenDone)), "the quest done passes them too");
	}
	guide.Start(Step::ReturnToTown);
	Check(!guide.Passed(Bit(Signal::DenCleared)) && guide.Passed(Bit(Signal::DenDone)), "the reward taken was back in the camp");
	guide.Start(Step::Vitals);
	Check(!guide.Passed(~Signals{0}), "the camp's lessons are never passed over");
	guide.Start(Step::Waypoint);
	Check(!guide.Passed(~Signals{0} & ~Bit(Signal::Waypoint)), "nor the waypoint");
	guide.Start(Step::Shop);
	Check(guide.Passed(Bit(Signal::Shopped)) && !guide.Passed(Bit(Signal::DenDone)),
		"a shop already visited since the reward passes its step unsaid");
	guide.Start(Step::SpendSkill);
	Check(guide.Passed(Bit(Signal::SkillsSpent)) && !guide.Passed(Bit(Signal::Shopped)),
		"so does the point already spent");
}

void OlderRecords() {
	Check(FromVersion(1, 0) == Step::Vitals && FromVersion(1, 12) == Step::FindDen, "the steps before the Den keep their number");
	Check(FromVersion(1, 13) == Step::DenRooms, "in the Den, it begins again with its rooms");
	Check(FromVersion(1, 14) == Step::ReturnToTown && FromVersion(1, 15) == Step::Reward, "the way back and the reward move on one");
	Check(FromVersion(1, 16) == Step::Finished, "a tutorial finished stays finished: the waypoint is not asked of it");
	Check(FromVersion(1, -1) == Step::Finished && FromVersion(1, 40) == Step::Finished, "nonsense counts as finished");
	Check(FromVersion(2, 16) == Step::Reward && FromVersion(2, 15) == Step::ReturnToTown, "version 2 keeps the steps up to the reward");
	Check(FromVersion(2, 17) == Step::Waypoint, "its waypoint moves on two, past the shop and the skill point");
	Check(FromVersion(2, 18) == Step::Finished && FromVersion(2, -1) == Step::Finished, "finished stays finished");
	Check(FromVersion(3, 4) == Step::MeetWarriv && FromVersion(3, 11) == Step::Fight && FromVersion(3, 17) == Step::Shop
		&& FromVersion(3, 19) == Step::Waypoint, "version 3 had none of the keyboard's own steps");
	Check(FromVersion(3, 20) == Step::Finished && FromVersion(3, -1) == Step::Finished, "and finished stays finished");
	for (size_t step = 0; step <= StepCount; ++step)
		Check(FromVersion(4, static_cast<int>(step)) == static_cast<Step>(step), "the current version is kept as it is");
}

// The screen reader's word that a name is over plays its sound at once (the user, 2026-11-02: half
// a minute before the radar's sounds); it never shortens the gap after a sound.
void SaidEarly() {
	using Cue = Audition::Cue;
	Audition lesson;
	lesson.Start({30000, 30000}, 0, 1400, false);
	Check(lesson.Tick(0).cue == Cue::Name, "the first name");
	Check(lesson.Tick(400).cue == Cue::None, "still being said, its sound waits");
	const auto due = lesson.Tick(2500, true);
	Check(due.cue == Cue::Sound && due.index == 0, "said, its sound plays long before the guess");
	Check(lesson.Tick(2600, true).cue == Cue::None && lesson.Tick(3899, true).cue == Cue::None,
		"the gap after the sound is kept whatever the reader says");
	Check(lesson.Tick(3900).cue == Cue::None && lesson.Tick(3900).cue == Cue::Name, "then the next name");
}

void Sounds() {
	using Cue = Audition::Cue;
	Audition lesson;
	Check(lesson.Idle() && !lesson.Again(), "an audition not started has nothing to play again");
	lesson.Start({1000, 2000}, 0, 500, false);
	auto due = lesson.Tick(0);
	Check(due.cue == Cue::Name && due.index == 0, "the first name is due at once");
	Check(!lesson.Again(), "nothing to play again before the first sound");
	Check(lesson.Tick(999).cue == Cue::None, "its sound waits for the name to be read");
	due = lesson.Tick(1000);
	Check(due.cue == Cue::Sound && due.index == 0, "then the sound");
	Check(lesson.Tick(1499).cue == Cue::None && lesson.Tick(1500).cue == Cue::None, "a gap after it");
	due = lesson.Tick(1500);
	Check(due.cue == Cue::Name && due.index == 1, "then the next name");
	const auto again = lesson.Again();
	Check(again && *again == 0 && lesson.Holding(), "again plays the last sound heard and holds the lesson (a tester)");
	Check(lesson.Tick(60000).cue == Cue::None, "held, nothing comes however long it waits");
	lesson.Next(60000);
	due = lesson.Tick(60000);
	Check(due.cue == Cue::Name && due.index == 1, "on, the next name is said again, as the sound it named was cut");
	due = lesson.Tick(62000);
	Check(due.cue == Cue::Sound && due.index == 1, "and its sound follows");
	Check(lesson.Tick(62499).cue == Cue::None && !lesson.Done(), "after the last sound a gap still lets it be played again");
	lesson.Tick(62500);
	Check(lesson.Done(), "then the audition is done");

	lesson.Start({100}, 0, 500, true);
	lesson.Tick(0);
	lesson.Tick(100);
	Check(lesson.Holding() && !lesson.Done(), "waiting for the player, each sound holds");
	Check(lesson.Again() && lesson.Again() && lesson.Holding(), "again as often as wished");
	lesson.Next(200);
	lesson.Tick(200);
	Check(lesson.Done(), "next after the last sound ends it");
	lesson.Next(300);
	Check(lesson.Done() && !lesson.Again(), "a done audition takes no more commands");
	lesson.Reset();
	Check(lesson.Idle(), "reset, it is idle");
	lesson.Start({}, 0, 500, false);
	Check(lesson.Done(), "no sounds, nothing to wait for");
}

void EveryStepWaitsForSomething() {
	for (size_t step = 0; step < StepCount; ++step)
		Check(Needs(static_cast<Step>(step)) != 0, "every step but the farewell waits for an action or a state");
	Check(Needs(Step::Finished) == 0, "the farewell waits for nothing");
}

// A guide walked from `from` to the end as the service walks it, each step's own action done.
std::vector<Step> Walk(Step from, Audience audience) {
	Guide guide;
	guide.Start(from);
	guide.Skip(audience);
	std::vector<Step> given;
	while (!guide.Finished()) {
		given.push_back(guide.Current());
		guide.Notice(Needs(guide.Current()));
		Check(guide.Done(0), "each step given can be finished");
		guide.Advance();
		guide.Skip(audience);
	}
	return given;
}

constexpr Audience PadRadar{.pad = true, .radar = true}, PadAlone{.pad = true}, Keyboard{};

void Order() {
	const auto keyboard = Walk(Step::Vitals, Keyboard);
	const std::vector<Step> expected{Step::Vitals, Step::Choose, Step::MeetWarriv, Step::Objects, Step::Talk, Step::LeaveTown, Step::Explore,
		Step::Fight, Step::Loot, Step::AssignSkill, Step::CastSkill, Step::Steer, Step::FindDen, Step::ClearDen, Step::ReturnToTown,
		Step::Reward, Step::Shop, Step::SpendSkill, Step::Waypoint};
	Check(keyboard == expected, "the keyboard learns to choose, to act, then to fight");
	Check(Walk(Step::Vitals, {.pad = false, .radar = true}) == expected, "and is never asked for the radar, on or off");
	const std::vector<Step> pad{Step::Vitals, Step::Radar, Step::Sounds, Step::Scanner, Step::MeetWarriv, Step::FindAkara, Step::Route,
		Step::Beacon, Step::Talk, Step::LeaveTown, Step::Surroundings, Step::Fight, Step::FindDen, Step::DenRooms, Step::ClearDen,
		Step::ReturnToTown, Step::Reward, Step::Shop, Step::SpendSkill, Step::Waypoint};
	Check(Walk(Step::Vitals, PadRadar) == pad, "the pad's steps are as they were");
	Check(Walk(Step::FindAkara, Keyboard).front() == Step::Talk && Walk(Step::Steer, PadAlone).front() == Step::FindDen,
		"progress saved on the other device goes on at the next lesson this one has");
}

void RadarOff() {
	const auto with = Walk(Step::Vitals, PadRadar), without = Walk(Step::Vitals, PadAlone);
	Check(with[1] == Step::Radar, "with the radar on, its step is given");
	auto expected = with;
	expected.erase(expected.begin() + 1);
	Check(without == expected, "with it off, start to finish, only the radar's step is left out");
	const auto saved = FromVersion(3, static_cast<int>(Step::Radar));
	Check(Walk(saved, PadAlone) == std::vector<Step>(expected.begin() + 1, expected.end()),
		"progress saved on the radar step goes on at the world's sounds and finishes");
	Guide guide;
	guide.Start(saved);
	Check(!guide.Skip(PadRadar) && guide.Current() == Step::Radar && !guide.Done(0), "with the radar on it stays, waiting for a wall");
	Check(guide.Skip(PadAlone) && guide.Current() == Step::Sounds && !guide.Skip(PadAlone), "turned off on it, the next step comes, once");
	Check(!guide.Skip(PadRadar) && guide.Current() == Step::Sounds, "turned on again, the tutorial does not go back");
}

void Mailbox() {
	(void)TakePosted();
	Post(Signal::Vitals);
	Post(Signal::Kill);
	Post(Signal::Vitals);
	Check(TakePosted() == (Bit(Signal::Vitals) | Bit(Signal::Kill)), "posted signals arrive together, once each");
	Check(TakePosted() == 0, "taking empties the mailbox");
}

void Browsing() {
	History history;
	Check(!history.Previous() && !history.Next() && !history.First(), "an empty history has nothing to read");
	history.Add("one");
	history.Add("two");
	history.Add("three");
	auto reading = history.Next();
	Check(reading && reading->text == "three" && reading->edge == History::Edge::Last,
		"a new message leaves the cursor on it, and next says it is the last");
	reading = history.Previous();
	Check(reading && reading->text == "two" && reading->edge == History::Edge::None && reading->at == 1,
		"previous goes back one, and says where it is, for the sound a message carries");
	reading = history.First();
	Check(reading && reading->text == "one" && reading->edge == History::Edge::None, "first goes to the beginning");
	reading = history.Previous();
	Check(reading && reading->text == "one" && reading->edge == History::Edge::First, "before the first, it says so and stays");
	history.Add("four");
	reading = history.Previous();
	Check(reading && reading->text == "three", "a new message moves the cursor to the end");
	history.Clear();
	Check(history.Empty() && !history.First(), "cleared, it is empty");
}

void Question() {
	using P = Offer::Press;
	using R = Offer::Reply;
	constexpr uint64_t Window = Offer::WindowMs;
	Offer offer;
	offer.Start(Window);
	Check(offer.Feed(P::Yes, 1000) == R::OnceMore && offer.Pending() == P::Yes, "a first press says what the second will do");
	Check(offer.Feed(P::Yes, 1400) == R::Yes && !offer.Pending(), "two presses of yes within the window: yes");
	Check(offer.Feed(P::No, 2000) == R::OnceMore && offer.Feed(P::No, 2830) == R::No, "two of no, at the 830 ms once too far apart: not now");
	Check(offer.Feed(P::Never, 3000) == R::OnceMore && offer.Feed(P::Never, 3100) == R::Never, "two of never: never ask again");
	Check(offer.Feed(P::Yes, 4000) == R::OnceMore && offer.Tick(4000 + Window) == R::None && offer.Tick(4001 + Window) == R::Again,
		"one press alone asks again once the window has passed");
	Check(offer.Tick(5000 + Window) == R::None, "and only once");
	Check(offer.Feed(P::Yes, 10000) == R::OnceMore && offer.Feed(P::Yes, 10100 + Window) == R::Again, "a second press too late asks again");
	Check(offer.Feed(P::Yes, 20000) == R::OnceMore && offer.Feed(P::No, 20100) == R::Again, "two different answers ask again");
	Check(offer.Feed(P::Other, 21000) == R::Again, "anything else asks again");
	Check(offer.Feed(P::Yes, 22000) == R::OnceMore && offer.Feed(P::Other, 22100) == R::Again && offer.Feed(P::Yes, 22200) == R::OnceMore,
		"something else between two presses asks again and starts over");
	offer.Start(Window);
	Check(offer.Feed(P::No, 22300) == R::OnceMore, "started again, a first press waits");
}

// Every message beside the steps.
std::vector<const Text::Lines*> Lessons(const Text::Texts& t) {
	return {&t.radarTask, &t.worldTask, &t.leaveTask, &t.auditionAgain, &t.auditionWait, &t.portalButton, &t.gold, &t.shop,
		&t.levelUp, &t.levelUpSheet, &t.levelUpSwitch, &t.levelUpTree, &t.levelUpTreeLater, &t.levelUpToSheet, &t.levelUpSheetLater, &t.levelUpBind, &t.kit, &t.kitOpen,
		&t.kitWorn, &t.kitDone, &t.levelUpDone, &t.waypointMenu, &t.offer, &t.offerLater, &t.offerNever};
}

// Every string of a table in one order, to hold each translation against the English.
std::vector<const char*> All(const Text::Texts& t) {
	std::vector<const char*> all;
	const auto add = [&all](const Text::Lines& lines) { all.push_back(lines.pad); all.push_back(lines.keys); };
	add(t.welcome);
	for (const auto& lines : t.steps) add(lines);
	for (const auto* lines : Lessons(t)) add(*lines);
	all.insert(all.end(), std::begin(t.cues), std::end(t.cues));
	all.insert(all.end(), std::begin(t.worldCues), std::end(t.worldCues));
	all.insert(all.end(), std::begin(t.enemyCues), std::end(t.enemyCues));
	all.insert(all.end(), {t.routeStick, t.routeButton, t.firstMessage, t.lastMessage, t.den, t.moor, t.plains, t.portalTome,
		t.identifyTome, t.generalSkills, t.trade});
	return all;
}

// The {tokens} a text holds, sorted: the buttons and places the game fills in.
std::vector<std::string> TokensOf(const char* text) {
	std::vector<std::string> tokens;
	const std::string_view view(text ? text : "");
	for (size_t at = view.find('{'); at != std::string_view::npos; at = view.find('{', at + 1)) {
		const size_t end = view.find('}', at);
		if (end == std::string_view::npos) { tokens.emplace_back(view.substr(at)); break; }
		tokens.emplace_back(view.substr(at, end - at + 1));
	}
	std::sort(tokens.begin(), tokens.end());
	return tokens;
}

void RadarWords() {
	using D2RAccess::Strings::Language;
	const auto button = [](uint32_t) { return std::string("B"); };
	const Text::Names none;
	const auto render = [&](const char* text, const Text::Texts& texts, bool radar) {
		return Text::Render(text, texts, false, none, button, radar);
	};
	const std::string_view radarWords[]{"radar", "Radar", "радар", "Радар", "レーダー", "레이더", "雷达", "雷達"};
	for (size_t language = 0; language < D2RAccess::Strings::LanguageCount; ++language) {
		const auto& texts = Text::For(static_cast<Language>(language));
		std::vector<const Text::Lines*> said{&texts.welcome};
		for (size_t step = 0; step <= StepCount; ++step)
			if (step != static_cast<size_t>(Step::Radar)) said.push_back(&texts.steps[step]);
		for (const auto* lines : Lessons(texts))
			if (lines != &texts.radarTask) said.push_back(lines);
		for (const auto* lines : said)
			for (const char* text : {lines->pad, lines->keys})
				for (const bool radar : {true, false}) {
					const auto words = render(text, texts, radar);
					Check(words.find_first_of("[|]{}") == std::string::npos, "no marker or token is left in what is said");
					if (!radar)
						for (const auto word : radarWords)
							Check(words.find(word) == std::string::npos, "with the radar off no later message names it");
				}
	}
	const auto& english = Text::For(Language::enUS);
	const auto step = [&](Step at, bool radar) { return render(english.steps[static_cast<size_t>(at)].pad, english, radar); };
	Check(step(Step::Sounds, true).starts_with("Besides the radar, things nearby make sounds")
		&& step(Step::Sounds, true).find("Until now I kept them quiet so you could hear the radar alone. I will play") != std::string::npos,
		"with the radar on the world's lesson reads as before");
	Check(step(Step::Sounds, false).starts_with("Things nearby make sounds")
		&& step(Step::Sounds, false).find("settings list. I will play each one") != std::string::npos, "without it, no word of it");
	Check(step(Step::FindDen, true).find("Follow the radar's sounds") != std::string::npos
		&& step(Step::FindDen, true).find("Look there for Den of Evil: once") != std::string::npos, "the radar's way to the Den");
	Check(step(Step::FindDen, false).find("near or far. Look for Den of Evil among the scanner's exits: once") != std::string::npos,
		"without the radar, the scanner's exits");
	Check(step(Step::Finished, true).starts_with("Tutorial complete. You know how to find your way"), "the farewell as before");
	Check(step(Step::Finished, false).starts_with("Tutorial complete. In most menus"), "without the radar's sentence");
}

void Words() {
	using D2RAccess::Strings::Language;
	const auto& english = Text::For(Language::enUS);
	const auto& spanish = Text::For(Language::esES);
	Check(&Text::For(Language::esMX) == &spanish, "both Spanish locales read the Spanish");
	const auto reference = All(english);
	for (size_t language = 0; language < D2RAccess::Strings::LanguageCount; ++language) {
		const auto& texts = Text::For(static_cast<Language>(language));
		Check(language == static_cast<size_t>(Language::enUS) || &texts != &english, "every language has its own words");
		const auto strings = All(texts);
		for (size_t i = 0; i < strings.size(); ++i) {
			Check(strings[i] && !*strings[i] == !*reference[i], "every text is translated");
			Check(TokensOf(strings[i]) == TokensOf(reference[i]), "a translation keeps the English text's buttons and places");
		}
	}
	for (const auto* texts : {&english, &spanish}) {
		for (const auto& lines : texts->steps)
			Check(lines.pad && lines.keys, "every step has words");
		for (const auto* cue : texts->cues) Check(cue && *cue, "every radar sound has a name");
		for (const auto* cue : texts->worldCues) Check(cue && *cue, "every sound of the world's lesson has a name");
		for (const auto* cue : texts->enemyCues) Check(cue && *cue, "every monster's sound has a name");
		for (const auto* lines : Lessons(*texts))
			Check(lines->pad && *lines->pad && lines->keys, "every lesson has words");
	}
	for (size_t at = 0; at <= StepCount; ++at) {
		const auto step = static_cast<Step>(at);
		Check(!*english.steps[at].pad == !Offered(step, PadRadar) && !*english.steps[at].keys == !Offered(step, Keyboard),
			"a step has words for the devices it is given to, and for no other");
	}

	const auto names = [](uint32_t glyph) { return "<" + std::to_string(glyph - 0xE000) + ">"; };
	const Text::Names none;
	Check(Text::Render("{view} and {x}", english, false, none, names) == "<6> and <17>", "pad tokens become the glyphs' names");
	Check(Text::Render("press {route}", english, false, none, names) == "press <6> and <9> down",
		"the route's chord is BACK and right stick down");
	Check(Text::Render("press {route}", english, true, none, names) == "press <6> and <15>",
		"with the route on A, the chord follows the switch");
	Check(Text::Render("{a}{a} K", english, false, none, names) == "<15><15> K", "every occurrence is replaced, plain text kept");
	const Text::Names mexico{"Guarida del Mal", "Páramo Sangriento", "Llanuras Heladas", "Tomo de portal al poblado"};
	Check(Text::Render("{den}, {moor}", spanish, false, mexico, names) == "Guarida del Mal, Páramo Sangriento",
		"the places take the game's own names, which differ between Spain and Mexico");
	Check(Text::Render("{den}, {moor}", spanish, false, none, names) == "Cubil del Mal, Landa de Sangre",
		"unread, they take the text's own");
	Check(Text::Render("{plains}: {portaltome}, {idtome}", spanish, false, mexico, names)
			== "Llanuras Heladas: Tomo de portal al poblado, Tomo de identificación",
		"the tomes and the next area by the game's names, the text's own where unread");
	Check(Text::Render("{trade}", english, false, none, names) == "trade", "the shop's entry, unread, is the text's own");
	const Text::Names negociar{.trade = "Negociar"};
	Check(Text::Render("{trade}", spanish, false, negociar, names) == "Negociar", "read, the game's own, Mexico's here");
	const Text::Names bound{.portal = "LT X"};
	Check(Text::Render("{portal}", english, false, bound, names) == "LT X", "the town portal's button as the bar has it");
	Check(Text::Render("{menu}", english, false, none, names) == "<5>", "the Menu button is the level-up prompt's");
	for (const auto* texts : {&english, &spanish})
		for (const auto& lines : texts->steps) {
			const auto pad = Text::Render(lines.pad, *texts, false, mexico, names);
			const auto keys = Text::Render(lines.keys, *texts, false, mexico, names);
			Check(pad.find('{') == std::string::npos && keys.find('{') == std::string::npos, "no step leaves a token unreplaced");
			Check(keys.find('<') == std::string::npos, "the keyboard's words carry no pad buttons");
		}
	for (const auto* texts : {&english, &spanish})
		for (const auto* lines : Lessons(*texts))
			for (const auto* text : {lines->pad, lines->keys})
				Check(Text::Render(text, *texts, false, mexico, names).find('{') == std::string::npos,
					"no lesson leaves a token unreplaced");
}

// What the tutorial says a key does, held against the layout itself. The key is looked up, not the
// action's name, so a key given another meaning is caught as well as one that moved.
void KeysMeanWhatIsTaught() {
	using D2RAccess::KeyDefault;
	namespace Bindings = D2RAccess::KeyBindings;
	const auto rowOf = [](const Keys::Named& named) -> const Bindings::Row* {
		for (const auto& row : Bindings::Rows()) if (row.key.key == named.key && row.key.modifier == named.modifier) return &row;
		return nullptr;
	};
	const auto serviceOf = [](const Keys::Named& named) -> const KeyDefault* {
		for (const auto* key : D2RAccess::ServiceKeys::All) if (key->key == named.key && key->modifier == named.modifier) return key;
		return nullptr;
	};
	constexpr Bindings::Context inPlay{.playing = true}, inMenu{.menu = true}, inSkillList{.menu = true, .skillList = true};
	for (const auto& named : Keys::Built) {
		const std::string token(named.token);
		const auto* row = rowOf(named);
		const auto* service = serviceOf(named);
		const auto play = row ? Bindings::Resolve(*row, true, named.modifier, inPlay) : Bindings::Verdict{};
		const auto menu = row ? Bindings::Resolve(*row, true, named.modifier, inMenu) : Bindings::Verdict{};
		switch (named.use) {
		case Keys::Use::Play:
			Check(play.kept && play.command == named.command && named.command != Play::Command::None, token + " does in play what the tutorial says");
			break;
		case Keys::Use::Menu:
			Check(menu.kept && menu.menu == named.menu && (named.menu != Bindings::Menu::None || menu.command == named.command), token + " does in a menu what the tutorial says");
			break;
		case Keys::Use::SkillList: {
			const auto list = row ? Bindings::Resolve(*row, true, named.modifier, inSkillList) : Bindings::Verdict{};
			Check(list.kept && list.command == named.command && named.command != Play::Command::None, token + " does in the list of skills what the tutorial says");
			break;
		}
		case Keys::Use::Service:
			Check(service && service->id == named.id, token + " is the service key the tutorial says");
			break;
		case Keys::Use::Game:
			Check(!play.kept && !menu.kept && !service, token + " is left to the game");
			break;
		}
	}
}

bool AsciiLetter(char c) { return (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9'); }
// A letter by itself, as a key is written: no letter beside it, accented Latin and Cyrillic included,
// and not the first word of a sentence, which may be one letter long.
bool SpellsALetterKey(std::string_view text, bool english) {
	for (size_t i = 0; i < text.size(); ++i) {
		if (text[i] < 'A' || text[i] > 'Z' || (english && text[i] == 'I')) continue;
		size_t before = i;
		while (before > 0 && (static_cast<unsigned char>(text[before - 1]) & 0xC0) == 0x80) --before;
		const auto lead = static_cast<unsigned char>(before > 0 ? text[before - 1] : 0);
		const auto next = static_cast<unsigned char>(i + 1 < text.size() ? text[i + 1] : 0);
		const auto accented = [](unsigned char byte) { return byte >= 0xC3 && byte <= 0xD3; };
		if (AsciiLetter(static_cast<char>(lead)) || accented(lead) || AsciiLetter(static_cast<char>(next)) || accented(next)) continue;
		const size_t word = text.find_last_not_of(' ', i ? i - 1 : 0);
		if (i == 0 || word == std::string_view::npos || std::string_view(".:?!").find(text[word]) != std::string_view::npos) continue;
		return true;
	}
	return false;
}

// Every key in every language comes from the one table, so the check above covers what is said.
void KeysComeFromTheTable() {
	using D2RAccess::Strings::Language;
	const std::string_view places[]{"{den}", "{moor}", "{plains}", "{portaltome}", "{idtome}", "{general}", "{trade}"};
	Signals commands = 0;
	for (const auto command : {Play::Command::ObjectNext, Play::Command::LootNext, Play::Command::UnexploredNext, Play::Command::Act,
		Play::Command::Toward})
		commands |= Practised(command);
	std::vector<std::string> used;
	for (size_t language = 0; language < D2RAccess::Strings::LanguageCount; ++language) {
		const auto& texts = Text::For(static_cast<Language>(language));
		const auto& names = texts.keyNames;
		const auto raw = [&](std::string text) {
			for (const auto& token : TokensOf(text.c_str())) text.erase(text.find(token), token.size());
			// Home and End are left out: a language may use them as words.
			for (const std::string_view name : {names.tab, names.semicolon, names.apostrophe, names.pageUp, names.pageDown, names.escape,
					names.enter, names.backspace})
				if (text.find(name) != std::string::npos) return true;
			for (const std::string_view held : {names.shift, names.control, names.alt})
				if (text.find(held.substr(0, held.find("{}"))) != std::string::npos) return true;
			return SpellsALetterKey(text, language == static_cast<size_t>(Language::enUS));
		};
		std::vector<const Text::Lines*> all{&texts.welcome};
		for (const auto& lines : texts.steps) all.push_back(&lines);
		for (const auto* lines : Lessons(texts)) all.push_back(lines);
		for (const auto* lines : all) {
			for (const auto& token : TokensOf(lines->keys)) {
				const bool place = std::find(std::begin(places), std::end(places), token) != std::end(places);
				Check(place || token == Keys::SkillKeys || Keys::Find(token), "the keyboard's words name keys of the table only: " + token);
				if (token == Keys::SkillKeys) used.insert(used.end(), std::begin(Keys::SkillTokens), std::end(Keys::SkillTokens));
				used.push_back(token);
			}
			for (const auto& token : TokensOf(lines->pad)) Check(!Keys::Find(token) && token != Keys::SkillKeys, "the pad's words name no key: " + token);
			Check(!raw(lines->keys), "a key is written as a token, never spelled out: " + std::string(lines->keys));
		}
		// A lesson that waits for a command names the key of that command.
		for (size_t step = 0; step < StepCount; ++step) {
			const Signals waits = Needs(static_cast<Step>(step)) & commands;
			if (!Offered(static_cast<Step>(step), Keyboard) || !waits) continue;
			Signals taught = 0;
			for (const auto& token : TokensOf(texts.steps[step].keys))
				if (const auto* named = Keys::Find(token)) taught |= Practised(named->command);
			Check((waits & taught) == waits, "a lesson names the keys of what it waits for");
		}
		for (const auto& named : Keys::Built)
			Check(Text::Render(named.token, texts, false, {}, [](uint32_t) { return std::string(); }).find_first_of("{}") == std::string::npos,
				"every key has a name in every language");
	}
	for (const auto& named : Keys::Built)
		Check(std::find(used.begin(), used.end(), named.token) != used.end(), "the table holds no key the tutorial does not name: " + std::string(named.token));
	const auto say = [](const char* text, Language language) {
		return Text::Render(text, Text::For(language), false, {}, [](uint32_t) { return std::string(); });
	};
	Check(say("{enemyback}{townback}, {town}, {potion1}", Language::enUS) == "{enemyback}Shift plus apostrophe, apostrophe, 1", "a key is said by its name");
	Check(say("{skills}", Language::enUS) == "Q, E, R, A, D, G, C, V", "the skill keys in one row");
}
}

int main() {
	Steps();
	States();
	KeyboardSteps();
	Leaving();
	Order();
	KeysMeanWhatIsTaught();
	KeysComeFromTheTable();
	AheadOfTheTutorial();
	OlderRecords();
	Sounds();
	SaidEarly();
	EveryStepWaitsForSomething();
	Mailbox();
	RadarOff();
	RadarWords();
	Browsing();
	Question();
	Words();
	Passed();
}
