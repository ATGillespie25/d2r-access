#include "speech_queue.h"
#include "speech_priority.h"
#include "test_support.h"

#include <algorithm>
#include <string>
#include <vector>

using namespace D2RAccess;
using Phrase = SpeechQueue::Phrase;
using Reason = SpeechQueue::Reason;

namespace {
constexpr uint64_t CallMs = 300; // a PRISM call's length (docs/speech-priority.md)

Phrase Key(std::string text) { return {.text = std::move(text), .kind = "answer", .interrupt = true}; }
Phrase Follow(std::string text) { return {.text = std::move(text)}; }
Phrase News(std::string text, std::string_view kind = "game message") { return {.text = std::move(text), .kind = kind, .news = true}; }
Phrase Life(std::string text, bool danger = false) {
	return {.text = std::move(text), .kind = "life", .interrupt = danger, .news = true, .danger = danger, .about = {SpeechPriority::OwnLife}};
}
Phrase Held(std::string text, uint64_t holdMs = SpeechPriority::HoldMs) {
	return {.text = std::move(text), .kind = "status begins", .interrupt = true, .news = true, .holdMs = holdMs};
}

// A queue whose reader tells when it stops, and the clock beside it.
struct Reader {
	SpeechQueue queue;
	uint64_t now = 100000;
	std::vector<std::string> said; // "+" for one that cut in
	std::vector<SpeechQueue::Event> events;

	explicit Reader(bool tells = true) { queue.Tells(tells); }
	bool Push(Phrase phrase) { const bool cut = queue.Push(std::move(phrase), now); Collect(); return cut; }
	void Collect() { for (auto& event : queue.TakeEvents()) events.push_back(std::move(event)); }
	// Hands over the next phrase, if one is due.
	bool Hand() {
		const auto phrase = queue.Take(now);
		Collect();
		if (!phrase) return false;
		said.push_back(phrase->stop ? "stop" : (phrase->interrupt ? "+" : "") + phrase->text);
		now += CallMs;
		queue.Delivered(now);
		return true;
	}
	void HandAll() { while (Hand()) {} }
	// Says everything to the end, silence after silence.
	void Finish() {
		do { HandAll(); now += 2000; (void)queue.Silent(); } while (queue.Speaking());
	}
	long long Count(Reason reason, std::string_view kind, std::string_view text) const {
		return std::count_if(events.begin(), events.end(), [&](const auto& event) {
			return event.reason == reason && event.kind == kind && event.text == text; });
	}
	long long Count(std::string_view text) const { return std::count(said.begin(), said.end(), text); }
};

void Danger() {
	Reader reader;
	Check(reader.Push(Held("Poisoned")) && reader.Hand(), "a held phrase cuts in");
	reader.now += SpeechQueue::BegunMs;
	Check(!reader.Push(Key("Boots")), "a key waits behind it");
	Check(reader.Push(Life("Life 9 percent", true)), "urgent life does not");
	reader.Finish();
	Check(reader.said == std::vector<std::string>{"+Poisoned", "+Life 9 percent", "Poisoned"}, "it comes next, and what it cut off is said again");
	Check(reader.Count(Reason::Interrupted, "answer", "Boots") == 1, "the overtaken answer is logged");

	Reader tutorial;
	auto words = News("Walk with the left stick until you find the way out of the camp", "tutorial");
	words.interrupt = words.first = true;
	words.holdMs = SpeechPriority::SpokenMs(words.text);
	const auto lesson = words.text;
	Check(tutorial.Push(words) && tutorial.Hand(), "the tutorial cuts in");
	tutorial.now += 1000;
	Check(tutorial.Push(Life("Life 10 percent", true)) && tutorial.Hand(), "urgent life cuts through the tutorial");
	Check(tutorial.said.back() == "+Life 10 percent", "at once");
	Check(tutorial.Count(Reason::CutOff, "tutorial", lesson) == 1, "that the tutorial was cut off is logged once");
	Check(!tutorial.Push(words), "the tutorial does not cut in on danger, first or not");
	tutorial.Finish();
	Check(tutorial.said == std::vector<std::string>{"+" + lesson, "+Life 10 percent", lesson, lesson}, "its words are said again, whole, afterwards");

	// Two held phrases: the second waits for the first, and keeps its own hold when it comes.
	Reader two;
	two.Push(Held("Poisoned"));
	two.Hand();
	Check(!two.Push(Held("Frozen")), "a held phrase waits behind another");
	two.now += 1000;
	(void)two.queue.Silent();
	Check(two.Hand() && two.said.back() == "Frozen" && !two.Push(Key("Boots")), "and holds once it is said");

	// Danger pending or just begun goes before a key's answer; heard, it can be cut.
	Reader life;
	life.Push(Key("Boots"));
	life.Push(Life("Life 10 percent", true));
	Check(!life.Push(Key("Gloves")), "a key does not overtake danger the reader has not had");
	life.HandAll();
	Check(life.said == std::vector<std::string>{"+Life 10 percent", "Gloves"}, "the answer follows it");
	life.now += SpeechQueue::BegunMs;
	Check(life.Push(Key("Belt")), "once begun, an answer may cut it");
	Check(life.Push(Life("Life 5 percent", true)), "and worse life always does");
	life.Finish();
	Check(life.Count("Life 10 percent") == 0, "without the old figure coming back");
}

void Interrupted() {
	Reader reader;
	reader.Push(Key("Inventory"));
	reader.Hand();
	reader.Push(News("Friend was slain by Andariel"));
	reader.Push(Follow("Helm"));
	reader.Push(Follow("Defence 12"));
	for (const char* key : {"one", "two", "three"}) { reader.now += 40; Check(reader.Push(Key(key)), "each key cuts in"); }
	Check(reader.Hand() && reader.said.back() == "+three", "the last key is the next call");
	Check(!reader.Hand(), "the death waits for the reader to finish");
	reader.Finish();
	Check(reader.said == std::vector<std::string>{"+Inventory", "+three", "Friend was slain by Andariel"}, "and is then said, once");
	for (const char* text : {"Helm", "Defence 12"}) Check(reader.Count(Reason::Interrupted, "readout", text) == 1, "a dropped follow-on is logged once");
	for (const char* text : {"one", "two"}) Check(reader.Count(Reason::Interrupted, "answer", text) == 1, "so is an overtaken answer");
	Check(reader.events.size() == 4, "and nothing else is");

	// The keys come one at a time, each after the reader has been given the last.
	Reader slow;
	slow.Push(News("Friend was slain"));
	slow.Push(News("Other was slain"));
	for (const char* key : {"one", "two", "three"}) { slow.Push(Key(key)); slow.Hand(); }
	slow.Finish();
	Check(slow.said == std::vector<std::string>{"+one", "+two", "+three", "Friend was slain", "Other was slain"}, "two deaths are both said, in order");

	// News the reader was given a moment ago has not been heard; begun, it is not repeated.
	Reader given;
	given.Push(News("Friend was slain"));
	given.Hand();
	given.now += SpeechQueue::BegunMs - 1;
	given.Push(Key("one"));
	given.Hand();
	Check(given.Count(Reason::CutOff, "game message", "Friend was slain") == 1, "news cut off before it began goes back");
	(void)given.queue.Silent();
	Check(given.Hand() && given.said.back() == "Friend was slain", "and is said again");
	given.now += SpeechQueue::BegunMs;
	given.Push(Key("two"));
	given.Finish();
	Check(given.Count("Friend was slain") == 2, "cut off once begun, it is over");

	// News that cuts in, overtaken before the reader has it.
	Reader ended;
	auto effect = News("Poison ended", "status ends");
	effect.interrupt = true;
	ended.Push(effect);
	ended.Push(Key("one"));
	ended.Finish();
	Check(ended.said == std::vector<std::string>{"+one", "Poison ended"}, "waits its turn instead");

	Reader stopped;
	stopped.Push(Key("Inventory"));
	stopped.Push(Follow("Helm"));
	stopped.Push(News("Friend was slain"));
	Check(stopped.queue.Stop(stopped.now), "stop is taken");
	stopped.Finish();
	Check(stopped.said == std::vector<std::string>{"stop", "Friend was slain"} && stopped.Count(Reason::Stopped, "readout", "Helm") == 1,
		"stop drops the readout, not the news");
	stopped.Push(Held("Poisoned"));
	Check(!stopped.queue.Stop(stopped.now), "nothing stops a held phrase");
}

void Replaced() {
	Reader reader;
	reader.Push(Key("Inventory"));
	reader.Hand();
	reader.Push(Life("Life 40 percent"));
	reader.Push(Life("Life 30 percent"));
	Check(reader.Count(Reason::Replaced, "life", "Life 40 percent") == 1, "newer life replaces waiting life, logged once");
	auto mana = News("Mana 20 percent", "life");
	mana.about = {SpeechPriority::OwnMana};
	reader.Push(mana);
	reader.Finish();
	Check(reader.said == std::vector<std::string>{"+Inventory", "Life 30 percent", "Mana 20 percent"} && reader.events.size() == 1,
		"mana replaces no life, though they are one kind");

	// The figure being said is cut off before it began, by a worse one.
	Reader worse;
	worse.Push(Life("Life 40 percent"));
	worse.Hand();
	worse.Push(Life("Life 10 percent", true));
	worse.Finish();
	Check(worse.said == std::vector<std::string>{"Life 40 percent", "+Life 10 percent"} && worse.Count(Reason::Replaced, "life", "Life 40 percent") == 1,
		"it does not come back");
}

void Stale() {
	Reader reader;
	reader.Push(News("Friend was slain"));
	const auto end = reader.now + SpeechQueue::NewsExpiryMs;
	const auto press = [&] { reader.Push(Key("key")); reader.Hand(); };
	while (reader.now + CallMs < end - 1) { press(); reader.now += std::min<uint64_t>(1000, end - 1 - reader.now); }
	Check(!reader.Hand() && reader.events.empty(), "news waits its full time");
	reader.now = end;
	reader.Finish();
	Check(reader.Count("Friend was slain") == 0 && reader.Count(Reason::Stale, "game message", "Friend was slain") == 1,
		"kept waiting too long, it is dropped and logged once");

	Reader left;
	left.Push(Key("Menu"));
	left.Hand();
	left.Push(Life("Life 30 percent"));
	left.queue.ForgetNews();
	left.Finish();
	Check(left.said.size() == 1 && left.Count(Reason::GameLeft, "life", "Life 30 percent") == 1, "leaving the game drops its news");
}

// A reader that does not tell when it stops: the end of each phrase is guessed.
void Guessed() {
	Reader reader(false);
	reader.Push(Key("Inventory"));
	reader.Hand();
	reader.Push(News("Friend was slain"));
	Check(!reader.Hand(), "news waits as long as the phrase should take");
	reader.now += SpeechPriority::SpokenMs("Inventory");
	Check(reader.Hand() && reader.said.back() == "Friend was slain", "then it is said");

	// A reader that tells but never stops, reading something of its own, does not keep news for ever.
	Reader busy;
	busy.Push(Key("Inventory"));
	busy.Hand();
	busy.Push(News("Friend was slain"));
	busy.now += SpeechPriority::SpokenMs("Inventory");
	Check(!busy.Hand(), "still talking, it is believed");
	busy.now += SpeechQueue::OverrunMs;
	Check(busy.Hand(), "for a while");
}

// News that leads keeps its place: what the focus reads next follows it (the stash's notices).
void Leads() {
	Reader reader;
	reader.Push(Key("Ring"));
	reader.Hand();
	auto notice = News("Ring moved to the stash", "notice");
	notice.lead = true;
	notice.holdMs = 2500;
	reader.Push(notice);
	Check(!reader.Push(Key("Empty cell")), "the cell's reading waits behind it");
	reader.HandAll();
	Check(reader.said == std::vector<std::string>{"+Ring", "Ring moved to the stash", "Empty cell"}, "and nothing waits for a silence");
	reader.now += 2500;
	Check(reader.Push(Key("Amulet")), "its time over, keys cut in again");
}

// A key pressed right after a kill: the answer is never made to wait, and the death is not said behind it, where it
// would seem to be about what the key named.
Phrase Death(std::string name = "Dead, Fallen") {
	auto news = News(std::move(name), "fight");
	news.about = {0};
	news.tail = "Last one dead";
	news.lifeMs = 3000;
	return news;
}
Phrase Enemy(std::string text) {
	auto phrase = Key(std::move(text));
	phrase.over = "fight";
	return phrase;
}
const std::string Both = "+Zombie. Last one dead";

void TheDeathBefore() {
	Reader busy;
	busy.Push(Key("Quest log"));
	busy.Hand();
	busy.Push(Death());
	busy.Push(Follow("a hint"));
	Check(busy.Push(Enemy("Zombie")), "a death that still waits: the answer cuts in at once");
	busy.Finish();
	Check(busy.said == std::vector<std::string>{"+Quest log", Both}, "and says it after itself, in one phrase, once");
	Check(busy.Count(Reason::Merged, "fight", "Dead, Fallen") == 1, "which the log tells");

	Reader none;
	none.Push(Key("Quest log"));
	none.Hand();
	none.Push(Death());
	none.Push(Enemy("No enemies"));
	none.Finish();
	Check(none.said.back() == "+No enemies. Last one dead", "so does that there is none");

	Reader two;
	two.Push(Key("Quest log"));
	two.Hand();
	two.Push(Death());
	auto second = Death("Dead, Zombie");
	second.about = {1};
	two.Push(second);
	two.Push(Enemy("Zombie"));
	two.Finish();
	Check(two.said == std::vector<std::string>{"+Quest log", Both}, "of two deaths waiting one is told, and no older one after");

	Reader loot;
	loot.Push(Key("Quest log"));
	loot.Hand();
	loot.Push(Death());
	loot.Push(Key("Ring"));
	loot.Finish();
	Check(loot.said == std::vector<std::string>{"+Quest log", "+Ring", "Dead, Fallen"}, "another answer cuts in and the death waits its turn");
}

void TheDeathDuring() {
	for (const uint64_t later : {uint64_t{0}, SpeechQueue::BegunMs - CallMs / 2}) {
		Reader reader;
		auto death = Death();
		death.interrupt = true; // the end of an order says it at once
		reader.Push(death);
		if (later) { reader.Hand(); reader.now -= CallMs - later; }
		reader.Push(Enemy("Zombie"));
		reader.Finish();
		Check(reader.said.back() == Both && reader.Count("Dead, Fallen") == 0, "a death the reader has had too briefly to begin goes with the answer");
	}
	Reader heard;
	heard.Push(Death());
	heard.Hand();
	heard.now += SpeechQueue::BegunMs;
	Check(heard.Push(Enemy("Zombie")), "a death being said is cut off too: no key waits");
	heard.Finish();
	Check(heard.said == std::vector<std::string>{"Dead, Fallen", "+Zombie"}, "and, heard, is not repeated");

	// The answer that carries the death is itself overtaken before the reader had it.
	Reader mashed;
	mashed.Push(Key("Quest log"));
	mashed.Hand();
	mashed.Push(Death());
	mashed.Push(Enemy("Fallen"));
	mashed.Push(Enemy("Zombie"));
	mashed.HandAll();
	Check(mashed.said.back() == Both, "the next answer says it instead");
	mashed.now += SpeechQueue::BegunMs - CallMs - 1;
	mashed.Push(Enemy("Quill Rat"));
	mashed.HandAll();
	Check(mashed.said.back() == "+Quill Rat. Last one dead", "handed over and cut off at once, it was not heard");
	mashed.now += SpeechQueue::BegunMs;
	mashed.Push(Enemy("Gargantuan Beast"));
	mashed.Finish();
	Check(mashed.said.back() == "+Gargantuan Beast" && mashed.Count("Dead, Fallen") == 0, "once heard it is said no more");

	Reader other;
	other.Push(Death());
	other.Push(Enemy("Zombie"));
	other.Push(Key("Ring"));
	other.Finish();
	Check(other.said == std::vector<std::string>{"+Ring", "Dead, Fallen"}, "an answer with the death that is dropped leaves the death waiting");
}

void TheDeathAfter() {
	Reader reader;
	reader.Push(Enemy("Zombie"));
	reader.Hand();
	reader.Push(Death());
	reader.Finish();
	Check(reader.said == std::vector<std::string>{"+Zombie", "Dead, Fallen"}, "a death noticed after the answer waits its turn, once");
}

void DeathsGoStale() {
	Reader reader;
	reader.Push(Key("Quest log"));
	reader.Hand();
	reader.Push(Death());
	reader.Push(News("Quest goal done", "quest"));
	reader.now += 3100;
	reader.Finish();
	Check(reader.said == std::vector<std::string>{"+Quest log", "Quest goal done"} && reader.Count(Reason::Stale, "fight", "Dead, Fallen") == 1,
		"a death is dropped after three seconds, other news is not");

	Reader late;
	late.Push(Death());
	late.now += 3000;
	late.Push(Enemy("Zombie"));
	late.Finish();
	Check(late.said == std::vector<std::string>{"+Zombie"}, "nor does an answer take up a stale one");

	Reader twice;
	twice.Push(Death());
	for (int cut = 0; cut < 2; ++cut) {
		twice.now += 1000;
		Check(twice.Hand() || cut == 0, "it is handed over");
		twice.Push(Key("Ring"));
		twice.Hand();
		(void)twice.queue.Silent();
	}
	twice.now += 1000;
	twice.Finish();
	Check(twice.Count(Reason::Stale, "fight", "Dead, Fallen") == 1, "cut off twice it keeps its age");
}
}

int main() {
	Danger();
	TheDeathBefore();
	TheDeathDuring();
	TheDeathAfter();
	DeathsGoStale();
	Interrupted();
	Replaced();
	Stale();
	Guessed();
	Leads();
	Passed();
	return 0;
}
