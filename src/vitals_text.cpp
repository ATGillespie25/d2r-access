#include "vitals_text.h"

#include "target_readout.h"

#include <cmath>
#include <cstdio>

namespace D2RAccess::VitalsText {
namespace {
std::string Named(const char* format, const std::string& name) {
	char text[300]{};
	std::snprintf(text, sizeof text, format, name.c_str());
	return text;
}
}

void Append(std::string& text, std::string_view part) {
	if (part.empty()) return;
	if (!text.empty()) text += ". ";
	text += part;
}

std::string Percent(const char* format, int percent) {
	char text[100]{};
	std::snprintf(text, sizeof text, format, percent);
	return text;
}

std::string Asked(const char* format, const Vitals::Orb& orb, const Strings::Table& strings) {
	char amount[100]{};
	std::snprintf(amount, sizeof amount, strings.currentOfMaximum, std::to_string(orb.current).c_str(), std::to_string(orb.maximum).c_str());
	return Percent(format, Vitals::Percent(orb.current, orb.maximum)) + strings.listSeparator + amount;
}

std::string Fallen(const Vitals::Alert& alert, const Vitals::MercenaryMeter::Alert& mercenary, const std::string& mercenaryName,
	std::string_view level, const Strings::Table& strings) {
	std::string text;
	if (alert.life >= 0) Append(text, Percent(strings.vitalsLife, alert.life));
	if (alert.mana >= 0) Append(text, Percent(strings.vitalsMana, alert.mana));
	if (mercenary.life == 0 && !mercenaryName.empty()) Append(text, Named(strings.targetDead, mercenaryName));
	else if (mercenary.life >= 0) Append(text, Percent(strings.mercenaryLife, mercenary.life));
	if (mercenary.level > 0) Append(text, level);
	return text;
}

std::string Say(const Companion& companion, const Strings::Table& strings) {
	const bool dead = companion.life == 0;
	std::string text = dead ? Named(strings.targetDead, companion.name) : companion.name;
	if (!companion.area.empty()) text += strings.listSeparator + Named(strings.inArea, companion.area);
	else if (companion.offset)
		text = TargetReadout::Say(text, *companion.offset, std::hypot(companion.offset->x, companion.offset->y), strings);
	if (companion.life > 0) Append(text, Percent(strings.vitalsLife, companion.life));
	Append(text, companion.level);
	return text;
}
}
