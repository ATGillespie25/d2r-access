#include "describe_words.h"

#include "phrase.h"

#include <cstdio>

namespace D2RAccess::DescribeWords {
namespace {
std::string Numbered(const char* format, const std::string& name, int number) {
	char text[256]{};
	std::snprintf(text, sizeof text, format, name.c_str(), number);
	return text;
}

std::string Numbered(const char* format, int number) {
	char text[128]{};
	std::snprintf(text, sizeof text, format, number);
	return text;
}

const char* Band(int percent, const Strings::Table& strings) {
	if (percent >= 100) return strings.lifeUnhurt;
	if (percent > 50) return strings.lifeOverHalf;
	return percent >= NearlyDeadBelow ? strings.lifeUnderHalf : strings.lifeNearlyDead;
}
}

std::string Say(const Thing& thing, const Strings::Table& strings) {
	using EntityModel::Kind;
	const bool enemy = thing.kind == Kind::Enemy, alive = thing.life && *thing.life > 0;
	// A boss's percentage and "unexplored" are worded round the name, and take its place.
	std::string head = thing.name;
	if (enemy && thing.boss && alive) head = Numbered(strings.bossLife, thing.name, *thing.life);
	else if (thing.unexplored) head = Phrase::Formatted(strings.wayUnexplored, thing.name);
	std::string text = head;
	const auto add = [&](const std::string& part) {
		if (!part.empty() && thing.name.find(part) == std::string::npos) Phrase::Append(text, part);
	};
	if (enemy && !thing.boss && alive) add(Band(*thing.life, strings));
	add(thing.nature);
	add(thing.traits);
	if (thing.kind == Kind::Player && alive) add(Numbered(strings.vitalsLife, *thing.life));
	// "in Lut Gholein" is no sentence of its own.
	if (!thing.area.empty()) text += strings.listSeparator + Phrase::Formatted(strings.inArea, thing.area);
	add(thing.leads);
	add(thing.detail);
	add(thing.seals);
	if (thing.quest) add(strings.npcQuestMark);
	if (text == thing.name) Phrase::Append(text, strings.detailNone);
	return text;
}

std::string Skill(const std::string& name, const std::optional<std::string>& words, const Strings::Table& strings) {
	std::string text = name;
	Phrase::Append(text, words && !words->empty() ? *words : std::string(strings.detailNone));
	return text;
}
}
