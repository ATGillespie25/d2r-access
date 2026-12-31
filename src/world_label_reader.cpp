#include "world_label_reader.h"

#include "async_log.h"
#include "entity_cue_service.h"
#include "npc_service.h"
#include "game_word.h"
#include "ground_item_service.h"
#include "monster_names.h"
#include "native_actions.h"
#include "native_hover.h"
#include "native_widgets.h"

#include <optional>
#include <string>
#include <string_view>
#include <utility>

namespace D2RAccess::WorldLabelReader {
namespace {
// The world label last dropped for being out of sight, so the log records each
// one once instead of on every UI poll.
std::string g_hiddenLabel, g_quietMonster;
std::string g_monster; // the last one admitted, as the plate has it
uint32_t g_worldTargetId = 0; // the unit the world label last named, and that label
std::string g_worldTargetBody;
MonsterNames::Gate g_monsterNames;
bool g_unborne = false; // the readout of the last Read names no unit
GameWord g_gameWord;
// The game's monster health plate: the panel the auto-target names its monster in.
constexpr std::string_view MonsterPlate = "HUDMonsterHealth";
}

bool Read(const D2RL::PluginContext* context, NativeUi::Focus focus, UiText::Readout& readout,
	bool& renderedDescription, UiText::Reader& reader) {
	// The health plate also shows friendly summons. Use identity before the enemy
	// reach/repeat rules, including when the plate still shows the previous unit.
	const auto summon = !focus.panel ? NpcService::AimedSummon() : std::nullopt;
	if (summon) {
		readout = {"Summon target", {}, summon->name, std::to_string(summon->id)};
		renderedDescription = false;
	} else if (!focus.panel && readout.Empty()) {
		const auto target = NativeUi::Snapshot(NativeWidgets::FindPanel(MonsterPlate), 0);
		if (target.surface == UiText::Surface::Target) readout = UiText::Describe(target);
	}
	if (!focus.panel && GroundItemService::OwnsWorldLabel(readout.body)) {
		readout = {};
		renderedDescription = false;
	}
	// The game targets through walls, so either world label — the monster health
	// plate and the world target tooltip — can name something in the next room,
	// which the right-stick scan would never list. Those are dropped and the
	// reader is left with nothing to say, so the same entity announces itself as
	// soon as it is really in sight.
	const auto bearer = !focus.panel && !summon && !readout.Empty() ? NpcService::LabelTarget(readout.body) : TargetSight::Bearer{};
	// A monster the plate names is said once it is within melee reach (a ranged
	// attack reaches what the auto-target picks), and not again while the
	// auto-target keeps trading it with the rest of its pack.
	const bool monsterLabel = !focus.panel && !readout.Empty() && bearer.sight != TargetSight::Sight::Hidden
		&& (bearer.sight == TargetSight::Sight::Visible ? bearer.kind == EntityModel::Kind::Enemy : readout.context == MonsterPlate);
	if (bearer.sight == TargetSight::Sight::Hidden) {
		if (g_hiddenLabel != readout.body) {
			g_hiddenLabel = readout.body;
			AsyncLog::InfoF(context, "[interaction] behind a wall, not spoken -> \"%s\"", readout.body.c_str());
		}
		readout = {};
		renderedDescription = false;
	} else if (!readout.Empty()) g_hiddenLabel.clear();
	// A barrel broken with another in reach: the target moves to a unit of the same
	// name and the label never changes, so the new unit is what makes it news (a tester).
	if (!focus.panel && !monsterLabel && bearer.sight == TargetSight::Sight::Visible && bearer.id) {
		if (bearer.id != g_worldTargetId && g_worldTargetId && readout.body == g_worldTargetBody) reader.Reset();
		g_worldTargetId = bearer.id;
		g_worldTargetBody = readout.body;
		// The scan's name says which one of a shared label: "Cairn Stone, downward drop" (a tester, 2026-10-14).
		readout.body = TargetSight::Spoken(readout.body, bearer);
	}
	g_monsterNames.Look(NpcService::EnemyShown);
	if (!monsterLabel) g_monsterNames.Absent();
	else {
		const bool visible = bearer.sight == TargetSight::Sight::Visible;
		if (!g_monsterNames.Admit(readout.body, visible ? std::optional{bearer.distance} : std::nullopt,
			visible && bearer.important, EntityCueService::NamingReach())) {
			if (g_quietMonster != readout.body) {
				g_quietMonster = readout.body;
				AsyncLog::InfoF(context, "[interaction] out of reach or heard already, not spoken -> \"%s\" distance=%.1f",
					readout.body.c_str(), visible ? bearer.distance : -1.0);
			}
			readout = {};
			renderedDescription = false;
		} else {
			g_quietMonster.clear();
			g_monster = readout.body;
			readout.body = MonsterNames::Speakable(readout.body);
		}
	}
	g_unborne = !focus.panel && !summon && !monsterLabel && !readout.Empty() && bearer.sight == TargetSight::Sight::Unknown;
	return monsterLabel;
}

News::Words MonsterWords(std::string text) {
	// A name the world's own list has nobody for can't be looked up again.
	const bool borne = NpcService::EnemyShown(g_monster) == true;
	return [text = std::move(text), label = g_monster, borne] { return borne && NpcService::EnemyShown(label) == false ? std::string{} : text; };
}

bool Said(std::string_view text, uint64_t now) {
	if (!g_unborne) return false;
	// LabelTarget leaves out what lies on the ground.
	const auto hovered = NativeHover::Read();
	if (hovered && hovered->type == static_cast<uint32_t>(NativeActions::Unit::Item)) return false;
	g_gameWord.Said(text, now);
	return !hovered;
}

bool GameSaid(std::string_view name, uint64_t ordered) { return g_gameWord.Tells(name, ordered); }

void Reset() {
	g_hiddenLabel.clear();
	g_quietMonster.clear();
	g_monster.clear();
	g_monsterNames.Reset();
	g_unborne = false;
	g_gameWord.Reset();
}
}
