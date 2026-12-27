#include "game_word.h"
#include "test_support.h"

using D2RAccess::GameWord;

int main() {
	GameWord word;
	Check(!word.Tells("Health Shrine", 0), "nothing said tells nothing");
	word.Said("You feel healthy.", 1542);
	Check(word.Tells("Health Shrine", 1358), "the shrine's own line tells what came of using it");
	Check(!word.Tells("Health Shrine", 1600), "a line from before the order is another's");
	word.Said("Health Shrine", 2000);
	Check(!word.Tells("Health Shrine", 1358), "its label is no outcome");
	word.Reset();
	Check(!word.Tells("Health Shrine", 0), "a reset forgets it");
	Passed();
}
