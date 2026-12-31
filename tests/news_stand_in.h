#pragma once

#include "news.h"

// News for the tests of those who note it: each fact is worded and told the moment it is noted. The test defines Heard.
namespace D2RAccess::News {
void Heard(Kind kind, const std::string& text);
void Note(Fact fact) {
	if (const auto text = fact.words(); !text.empty()) Heard(fact.kind, text);
}
bool Told(Kind, std::optional<uint32_t>) { return false; }
bool waits = false; // something noted is still to be said
bool Waits(Kind) { return waits; }
void Fought() {}
uint64_t LastFought() { return 0; }
bool Calm() { return true; }
bool On(Topic) { return true; }
void SetOn(Topic, bool) {}
}
