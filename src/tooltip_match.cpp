#include "tooltip_match.h"

#include "async_log.h"
#include "native_ground_items.h"
#include "native_skill_icons.h"
#include "tooltip_text.h"
#include "ui_text.h"

namespace D2RAccess::TooltipMatch {
namespace {
uintptr_t g_skillHeld = 0;
constexpr uint64_t NamesItemMs = 400;
uintptr_t g_namingWidget = 0;
uint64_t g_namingSelection = 0, g_namingSince = 0;
bool g_namingLogged = false;
}

bool NamesSkill(const D2RL::PluginContext* context, const std::string& body, uintptr_t widget) {
	const std::string name = NativeSkillIcons::Name(widget);
	if (name.empty()) return true;
	const auto lines = TooltipText::Read(body).lines;
	for (size_t i = 0; i < lines.size() && i < 2; ++i)
		if (lines[i].find(name) != std::string::npos) return true;
	if (g_skillHeld != widget) {
		g_skillHeld = widget;
		D2RAccess::AsyncLog::InfoF(context, "[interaction] held back a skill tooltip that is not \"%s\"'s: \"%s\"", name.c_str(),
			lines.empty() ? "" : lines.front().c_str());
	}
	return false;
}

bool NamesItem(const D2RL::PluginContext* context, const std::string& body, uintptr_t item, uintptr_t widget, uint64_t selection, uint64_t now) {
	if (widget != g_namingWidget || selection != g_namingSelection) {
		g_namingWidget = widget;
		g_namingSelection = selection;
		g_namingSince = now;
		g_namingLogged = false;
	}
	if (!item) return true;
	const std::string name = NativeGroundItems::ItemBaseName(item);
	if (name.empty() || UiText::Clean(body).find(name) != std::string::npos) return true;
	if (now - g_namingSince >= NamesItemMs) {
		D2RAccess::AsyncLog::InfoF(context, "[interaction] a tooltip without \"%s\" taken after %llu ms", name.c_str(),
			static_cast<unsigned long long>(NamesItemMs));
		return true;
	}
	if (!g_namingLogged) {
		g_namingLogged = true;
		D2RAccess::AsyncLog::InfoF(context, "[interaction] held back a tooltip that does not name \"%s\": the last place's", name.c_str());
	}
	return false;
}
}
