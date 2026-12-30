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
constexpr uint64_t PromptMs = 3000; // ScreenReader::PromptMs
constexpr uint64_t HoldMs = 700;
constexpr uint64_t CallMs = 300; // a PRISM call's length (docs/speech-priority.md)

Phrase Key(std::string text) { return {.text = std::move(text), .kind = "answer", .interrupt = true}; }
Phrase Follow(std::string text) { return {.text = std::move(text)}; }
Phrase News(std::string text, std::string_view kind = "game message") { return {.text = std::move(text), .kind = kind, .news = true}; }
Phrase Life(std::string text, bool danger = false) {
	return {.text = std::move(text), .kind = "life", .interrupt = danger, .news = true, .danger = danger, .holdMs = danger ? HoldMs : 0, .about = {SpeechPriority::OwnLife}};
}
// A window's title, which what the same moment brings lines up behind.
Phrase Title(std::string text) { return {.text = std::move(text), .kind = "answer", .interrupt = true, .holdMs = HoldMs}; }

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
		return true;
	}
	void HandAll() { while (Hand()) {} }
	// Says everything to the end, silence after silence.
	void Finish() {
		do { HandAll(); now += 2000; queue.Silent(); } while (queue.Speaking());
	}
	long long Count(Reason reason, std::string_view kind, std::string_view text) const {
		return std::count_if(events.begin(), events.end(), [&](const auto& event) {
			return event.reason == reason && event.kind == kind && event.text == text; });
	}
	long long Count(std::string_view text) const { return std::count(said.begin(), said.end(), text); }
};

// The player's key goes before everything, whatever is being said.
void TheKey() {
	Reader reader;
	auto status = News("Poisoned", "status begins");
	status.interrupt = true;
	for (const Phrase& said : {Title("Inventory"), Life("Life 9 percent", true), News("Walk to the way out of the camp", "tutorial"), status}) {
		reader.Push(said);
		reader.Hand();
		reader.queue.Pressed();
		Check(reader.Push(Key("Boots")) && reader.Hand() && reader.said.back() == "+Boots", "a key cuts in");
		reader.Finish();
		Check(reader.said.back() == "+Boots", "and what it cut off is not said again");
	}
	Check(reader.events.empty(), "nor counted as lost: it was said");
}

// What holds orders our own lines of one moment.
void Holds() {
	Reader reader;
	Check(reader.Push(Title("Inventory")) && !reader.Push(Key("Ring")), "the first cell lines up behind the title");
	Check(!reader.queue.Stop(reader.now), "which nothing of ours stops");
	auto status = News("Poisoned", "status begins");
	status.interrupt = true;
	Check(!reader.Push(status), "news set to cut in waits as well");
	reader.HandAll();
	Check(reader.said == std::vector<std::string>{"+Inventory", "Ring"}, "in order, the news once the reader is silent");
	Check(reader.Push(Life("Life 9 percent", true)), "only danger cuts in");
	Check(!reader.Push(Key("Boots")), "and what was asked before it comes after it");
	reader.Finish();
	Check(reader.said == std::vector<std::string>{"+Inventory", "Ring", "+Life 9 percent", "Boots", "Poisoned"}, "each once");

	Reader silent;
	silent.Push(Title("Inventory"));
	silent.Hand();
	silent.queue.Silent();
	Check(silent.Push(Key("Ring")), "a hold ends with the reader's silence");
	silent.Push(Title("Stash"));
	silent.now += HoldMs;
	Check(silent.Push(Key("Ring")), "or its time");

	// Danger the reader has not been given yet is not lost to a key.
	Reader life;
	life.Push(Life("Life 10 percent", true));
	life.queue.Pressed();
	life.Push(Key("Gloves"));
	life.Finish();
	Check(life.said == std::vector<std::string>{"+Gloves", "Life 10 percent"}, "it follows");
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

	// Given to the reader, it is done with, however soon it is cut off.
	Reader given;
	given.Push(News("Friend was slain"));
	given.Hand();
	given.Push(Key("one"));
	given.Finish();
	Check(given.said == std::vector<std::string>{"Friend was slain", "+one"} && given.events.empty(), "news cut off is not said again");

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
	notice.holdMs = 2500;
	reader.Push(notice);
	Check(!reader.Push(Key("Empty cell")), "the cell's reading waits behind it");
	reader.HandAll();
	Check(reader.said == std::vector<std::string>{"+Ring", "Ring moved to the stash", "Empty cell"}, "and nothing waits for a silence");
	reader.now += 2500;
	Check(reader.Push(Key("Amulet")), "its time over, keys cut in again");
}

// What is worth nothing late, a death or an outcome: it waits behind every answer, for a short life of its own.
Phrase Prompt(std::string text) {
	auto news = News(std::move(text), "outcome");
	news.lifeMs = PromptMs;
	return news;
}

void Prompts() {
	// SEEN: "Picked up, Light Mana Potion" cut off the answer to a later key after 65 ms.
	Reader reader;
	reader.Push(Key("Zombie, up left, 4"));
	reader.Hand();
	Check(!reader.Push(Prompt("Picked up, Light Mana Potion")) && !reader.Hand(), "an outcome does not cut in on an answer");
	reader.Finish();
	Check(reader.said == std::vector<std::string>{"+Zombie, up left, 4", "Picked up, Light Mana Potion"}, "and is said once the reader is silent");
	reader.Push(Prompt("Arrived, Akara"));
	Check(reader.Hand() && reader.said.back() == "Arrived, Akara", "with nothing being said it is said at once");

	Reader late;
	late.Push(Key("Quest log"));
	late.Hand();
	late.Push(Prompt("Killed Fallen"));
	late.Push(News("Quest goal done", "quest"));
	late.now += PromptMs + 100;
	late.Finish();
	Check(late.said == std::vector<std::string>{"+Quest log", "Quest goal done"} && late.Count(Reason::Stale, "outcome", "Killed Fallen") == 1,
		"kept waiting it is dropped, other news is not");

}
}

int main() {
	TheKey();
	Holds();
	Prompts();
	Interrupted();
	Replaced();
	Stale();
	Guessed();
	Leads();
	Passed();
	return 0;
}
