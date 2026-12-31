#include "speech_pace.h"
#include "speech_queue.h"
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
Phrase Danger(std::string text) { return {.text = std::move(text), .kind = "life", .interrupt = true, .danger = true}; }
// A window's title, which what the same moment brings lines up behind.
Phrase Title(std::string text) { return {.text = std::move(text), .kind = "answer", .interrupt = true, .holds = true}; }
using Lines = std::vector<std::string>;

// A queue whose reader tells when it stops, and the clock beside it.
struct Reader {
	SpeechQueue queue;
	uint64_t now = 100000;
	Lines said; // "+" for one that cut in
	std::vector<SpeechQueue::Event> events;

	explicit Reader(bool tells = true) { queue.Tells(tells); }
	bool Push(Phrase phrase) {
		const bool cut = queue.Push(std::move(phrase), now);
		Collect();
		return cut;
	}
	void Collect() { for (auto& event : queue.TakeEvents()) events.push_back(std::move(event)); }
	bool Hand() {
		const auto phrase = queue.Take(now);
		if (!phrase) return false;
		said.push_back(phrase->stop ? "stop" : (phrase->interrupt ? "+" : "") + phrase->text);
		now += CallMs;
		return true;
	}
	void Finish() {
		Collect();
		while (Hand()) {}
		now += 2000;
		queue.Silent();
	}
	long long Count(Reason reason, std::string_view text) const {
		return std::ranges::count_if(events, [&](const auto& event) { return event.reason == reason && event.text == text; });
	}
};

// The player's key goes before everything, whatever is being said.
void TheKey() {
	Reader reader;
	for (const Phrase& said : {Title("Inventory"), Danger("Life 9"), Follow("Walk to the way out of the camp")}) {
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
	reader.Hand();
	Check(reader.Push(Danger("Life 9")), "only danger cuts in");
	reader.Finish();
	Check(reader.said == Lines{"+Inventory", "+Life 9"} && reader.Count(Reason::Interrupted, "Ring") == 1, "and drops what was still to come");

	Reader silent;
	silent.Push(Title("Inventory"));
	silent.Hand();
	silent.queue.Silent();
	Check(silent.Push(Key("Ring")), "a hold ends with the reader's silence");
	silent.Push(Title("Stash"));
	silent.Hand();
	silent.now += SpeechPace::SpokenMs("Stash");
	Check(!silent.Push(Key("Ring")), "not before, for a reader that tells");
	silent.Finish();
	silent.Push(Follow("Helm"));
	silent.Hand();
	Check(silent.Push(Key("Ring")), "and a later line does not bring it back");

	Reader stuck; // says it tells, and never does
	stuck.Push(Title("Stash"));
	stuck.Hand();
	stuck.now += SpeechPace::SpokenMs("Stash") + SpeechQueue::OverrunMs;
	Check(stuck.Push(Key("Ring")), "a reader that never falls silent holds nothing up for good");
	Reader guessed(false);
	guessed.Push(Title("Personal stash"));
	guessed.Hand();
	Check(!guessed.Push(Key("Ring")), "one that does not tell is given the time the title should take");
	guessed.now += SpeechPace::SpokenMs("Personal stash");
	guessed.Hand();
	guessed.now += SpeechPace::SpokenMs("Ring");
	Check(guessed.Push(Key("Amulet")), "and no more");

	// The stash's notices keep their place before what the focus reads next.
	Reader leads;
	leads.Push(Key("Ring"));
	leads.Hand();
	leads.Push({.text = "Ring moved to the stash", .holds = true});
	Check(!leads.Push(Key("Empty cell")), "the cell's reading waits behind it");
	leads.Finish();
	Check(leads.said == Lines{"+Ring", "Ring moved to the stash", "Empty cell"}, "and nothing waits for a silence");

	Reader life;
	life.Push(Danger("Life 10"));
	life.queue.Pressed();
	life.Push(Key("Gloves"));
	life.Finish();
	Check(life.said == Lines{"+Gloves", "Life 10"}, "danger the reader has not been given yet follows the key");
}

void Interrupted() {
	Reader reader;
	reader.Push(Key("Inventory"));
	reader.Hand();
	reader.Push(Follow("Helm"));
	reader.Push(Follow("Defence 12"));
	for (const char* key : {"one", "two", "three"}) { reader.now += 40; Check(reader.Push(Key(key)), "each key cuts in"); }
	Check(reader.Hand() && reader.said.back() == "+three" && !reader.Hand(), "the last key is the next call");
	for (const char* text : {"Helm", "Defence 12", "one", "two"}) Check(reader.Count(Reason::Interrupted, text) == 1, "what it dropped is logged once");

	Reader stopped;
	stopped.Push(Key("Inventory"));
	stopped.Push(Follow("Helm"));
	Check(stopped.queue.Stop(stopped.now), "stop is taken");
	stopped.Finish();
	Check(stopped.said == Lines{"stop"} && stopped.Count(Reason::Stopped, "Helm") == 1, "and drops what is left");
}

// Whether news may be said.
void Silence() {
	Reader reader;
	Check(reader.queue.Quiet(reader.now), "nothing said yet");
	reader.Push(Key("Inventory"));
	Check(!reader.queue.Quiet(reader.now), "not with a line on its way");
	reader.Hand();
	Check(!reader.queue.Quiet(reader.now), "nor while it is said");
	reader.queue.Silent();
	Check(reader.queue.Quiet(reader.now), "but once the reader is silent");

	Reader guessed(false);
	guessed.Push(Key("Inventory"));
	guessed.Hand();
	Check(!guessed.queue.Quiet(guessed.now), "a reader that does not tell is given the time the line should take");
	guessed.now += SpeechPace::SpokenMs("Inventory");
	Check(guessed.queue.Quiet(guessed.now), "and no more");

	Reader busy; // reading something of its own
	busy.Push(Key("Inventory"));
	busy.Hand();
	busy.now += SpeechPace::SpokenMs("Inventory");
	Check(!busy.queue.Quiet(busy.now), "one that tells is believed to be talking");
	busy.now += SpeechQueue::OverrunMs;
	Check(busy.queue.Quiet(busy.now), "for a while");
}
}

int main() {
	TheKey(); Holds(); Interrupted(); Silence();
	Passed();
	return 0;
}
