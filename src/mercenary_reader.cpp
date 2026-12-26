#include "mercenary_reader.h"

#include "auto_detail.h"
#include "mercenary_stats.h"
#include "native_widgets.h"
#include "on_demand_reader.h"
#include "phrase.h"
#include "tooltip_text.h"

#include <utility>

namespace D2RAccess::MercenaryReader {
using OnDemandReader::OfferDetail;
using Phrase::Append;

bool MercenaryPanel(uintptr_t panel) { return panel && NativeWidgets::ReadName(panel) == MercenaryStats::Panel; }
UiText::Readout MercenarySkill(NativeUi::Focus focus) {
	UiText::Readout readout;
	readout.context = NativeWidgets::ReadName(focus.panel);
	readout.focusKey = std::to_string(focus.widget);
	const std::string name = NativeWidgets::ReadName(focus.widget);
	size_t index = 0;
	if (name.size() <= 5 || !name.starts_with("Skill")) return readout;
	for (size_t i = 5; i < name.size(); ++i) {
		if (name[i] < '0' || name[i] > '9') return readout;
		index = index * 10 + static_cast<size_t>(name[i] - '0');
	}
	const auto skills = MercenaryStats::Skills(focus.panel);
	if (index >= skills.size()) return readout;
	const auto lines = TooltipText::Read(skills[index].text).lines;
	if (lines.empty()) return readout;
	readout.option = lines.front();
	std::string detail;
	for (size_t i = 1; i < lines.size(); ++i) Append(detail, lines[i]);
	if (AutoDetail::Enabled()) Append(readout.option, detail);
	OfferDetail(readout.focusKey, detail);
	return readout;
}
std::vector<std::string> MercenaryLines(uintptr_t panel) {
	std::vector<std::string> lines;
	for (auto line : {MercenaryStats::Name(panel), MercenaryStats::LevelAndType(panel), MercenaryStats::Experience(panel)})
		if (!line.empty()) lines.push_back(std::move(line));
	for (auto& line : MercenaryStats::SkillLines(panel)) lines.push_back(std::move(line));
	for (auto& line : MercenaryStats::Lines(panel))
		if (!line.empty()) lines.push_back(std::move(line));
	return lines;
}
}
