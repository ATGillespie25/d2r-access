#include "pack_service.h"

#include "game_session.h"

#include "act_watch.h"
#include "async_log.h"
#include "body_state.h"
#include "kill_notice.h"
#include "map_survey_service.h"
#include "movement_service.h"
#include "news.h"
#include "pack.h"
#include "pack_words.h"
#include "screen_reader.h"
#include "skill_facts.h"
#include "speech_strings.h"
#include "target_service.h"

#include <windows.h>
#include <algorithm>
#include <cmath>
#include <string>
#include <utility>
#include <vector>

namespace D2RAccess::PackService {
namespace {
using CombatTarget::Candidate;
using CurrentTarget::Loss;
using EntityModel::Entity;
using Play::Command;
using Play::Lifecycle;
using Play::Scene;

// How often a pack held with no fight is looked at, as the target's other looks are; it decides nothing.
constexpr uint64_t PaceMs = 200;
// The reach of a look no skill is behind: whatever is walked to or seen near is reached.
constexpr CombatTarget::Reach AnyReach{true, CombatTarget::RangedReach, std::nullopt};

const D2RL::PluginContext* g_context = nullptr;
struct Chosen {
	Pack::Members members;
	Pack::Frame frame = Pack::Frame::Boss;
	uint32_t boss = 0;     // whose death is told, champion though it be
	bool promoted = false; // one of a higher rank has joined since the aim was taken
	uint64_t chosenMs = 0, look = 0;
};
std::optional<Chosen> g_pack;
Pack::Pass g_pass;
uint64_t g_ends = 0;
// How the last pack ended, for a key that finds it out: the enemy lost, or killed when it was alone.
struct Ended { std::optional<Entity> lost, alone; } g_ended;

void Drop(const char* why) {
	if (!g_pack) return;
	g_pack.reset();
	AsyncLog::InfoF(g_context, "[pack] dropped: %s", why);
}

// The pack, while the target is one of it; another choice ends it here.
Chosen* Current() {
	if (!g_pack) return nullptr;
	const auto* held = TargetService::Held().Get();
	if (held && held->source == CurrentTarget::Source::Pack && g_pack->members.Find(held->entity.id)) return &*g_pack;
	Drop("another target");
	return nullptr;
}

double Apart(CollisionWorld::Position a, CollisionWorld::Position b) { return std::hypot(a.x - b.x, a.y - b.y); }

bool MayChange() {
	return !MovementService::Underway() && !BodyState::Busy(BodyState::Now().body) && !ActWatch::Owes();
}

void Aim(const Entity& enemy, uint64_t chosenMs) {
	TargetService::Held().Choose(enemy, CurrentTarget::Source::Pack, chosenMs);
	TargetService::Log("pack aim");
}

void End(bool died) {
	const auto* held = TargetService::Held().Get();
	const Entity aim = held->entity;
	const auto* member = g_pack->members.Find(aim.id);
	const bool alone = g_pack->members.list.size() == 1;
	g_ended = {};
	++g_ends;
	if (!died && member && member->loss == Loss::Missing) {
		g_ended.lost = aim;
		TargetService::NoteOutcome(aim, Strings::Current().targetGone);
		KillNotice::Said(aim.id);
	} else if (alone) g_ended.alone = aim; // its death was told as any other
	else KillNotice::NotePackDead();
	AsyncLog::InfoF(g_context, "[pack] over: %zu members, last aim id=%u", g_pack->members.list.size(), aim.id);
	g_pack.reset();
	TargetService::Clear("pack over");
}

// The line of the pack as it stands, aimed at `aim`. `asked`: what is said of the boss when it is aimed at follows.
std::string Line(const Chosen& pack, const Scene& scene, std::span<const Candidate> ranked, const Entity& aim, bool asked) {
	const auto& strings = Strings::Current();
	const auto player = scene.world.player;
	std::vector<const Entity*> living;
	for (const auto& member : pack.members.list) if (member.loss == Loss::None) living.push_back(&member.entity);
	std::ranges::stable_sort(living, [&](const Entity* a, const Entity* b) { return Apart(player, a->position) < Apart(player, b->position); });
	const auto bossId = Pack::Boss(pack.members);
	const auto* boss = bossId ? &pack.members.Find(*bossId)->entity : nullptr;
	const bool atBoss = boss && boss->id == aim.id;

	MapSurvey::Landmark landmark;
	landmark.entity = aim;
	landmark.offset = {aim.position.x - player.x, aim.position.y - player.y};
	landmark.straightLine = Apart(player, aim.position);
	for (const auto& monster : ranked)
		if (monster.entity.id == aim.id) { landmark.steps = monster.steps; landmark.reachable = monster.steps >= 0; }
	const auto words = PackWords::Of(living, boss, atBoss, strings);
	if (!words) return MapSurveyService::Worded(landmark, asked);
	landmark.entity.name = words->name;
	landmark.entity.enemy.rank = words->rank;
	landmark.entity.enemy.nature.clear();
	landmark.entity.enemy.details.clear();
	std::string text = MapSurveyService::Worded(landmark);
	if (!words->after.empty()) text += ". " + words->after;
	if (asked && atBoss) {
		std::string details;
		for (const auto* part : {&aim.enemy.nature, &aim.enemy.details}) {
			if (part->empty()) continue;
			if (!details.empty()) details += strings.listSeparator;
			details += *part;
		}
		if (!details.empty()) text += ". " + details;
	}
	return text;
}

void Choose(const Lifecycle& state, Command command) {
	Scene scene;
	if (!Play::Look(state, scene, false) || !scene.read) { ScreenReader::Speak(Strings::Current().worldUnread, true); return; }
	const auto ranked = Play::Monsters(scene);
	const auto groups = Pack::Groups(scene.world, ranked);
	std::vector<std::vector<uint32_t>> ids;
	for (const auto& group : groups) {
		ids.emplace_back();
		for (const size_t i : group) ids.back().push_back(ranked[i].entity.id);
	}
	std::optional<size_t> pick;
	if (command != Command::PackNearest)
		pick = g_pass.Step(state.session, state.level, scene.world.player, ids, command == Command::PackNext ? 1 : -1);
	else if (!ids.empty()) {
		g_pass.Begin(state.session, state.level, scene.world.player, ids.front());
		pick = 0;
	}
	if (!pick) {
		AsyncLog::InfoF(g_context, "[pack] none of %zu monsters", ranked.size());
		KillNotice::SayNone();
		return;
	}
	const uint64_t now = GetTickCount64();
	Chosen pack;
	pack.frame = command == Command::PackNearest ? Pack::Frame::Nearest : Pack::Frame::Boss;
	pack.members = Pack::Start(ranked, groups[*pick], now);
	pack.boss = Pack::Boss(pack.members).value_or(0);
	pack.chosenMs = now;
	const auto among = Pack::OnScreenLiving(pack.members, ranked);
	const uint32_t aim = *Pack::Aim(pack.frame, among, 0, AnyReach, false, false);
	const Entity enemy = pack.members.Find(aim)->entity;
	for (const auto& member : pack.members.list) KillNotice::Alive(member.entity.id);
	g_pack = std::move(pack);
	Aim(enemy, now);
	const std::string text = Line(*g_pack, scene, ranked, enemy, false);
	ScreenReader::Speak(text, true);
	TargetService::Named(enemy);
	AsyncLog::InfoF(g_context, "[pack] %zu of %zu, %zu members, boss id=%u, aim id=%u -> %s", *pick + 1, groups.size(), g_pack->members.list.size(),
		g_pack->boss, aim, text.c_str());
}
}

void Register(const D2RL::PluginContext* context) { g_context = context; }

bool Run(const Lifecycle& state, Command command) {
	if (command != Command::PackNext && command != Command::PackPrevious && command != Command::PackNearest) return false;
	Choose(state, command);
	return true;
}

bool Follow(const Scene& scene, std::span<const Candidate> ranked, bool mayChange, const CombatTarget::Reach& reach, bool decisive) {
	auto* pack = Current();
	if (!pack || !scene.read) return false;
	const uint64_t now = GetTickCount64();
	const CurrentTarget::Reading reading{now, scene.world.player, &scene.entities, std::nullopt, scene.dead, decisive};
	std::vector<Entity> died;
	int top = 0;
	for (auto& member : pack->members.list) {
		const auto before = member.loss;
		if (before == Loss::None) top = std::max(top, Pack::BossRank(member.entity));
		CurrentTarget::Observe(member, reading);
		if (before != Loss::Dead && member.loss == Loss::Dead) died.push_back(member.entity);
		else if (before == Loss::Dead && member.loss == Loss::None) KillNotice::Alive(member.entity.id); // raised
	}
	for (const uint32_t id : Pack::Join(pack->members, scene.world, ranked, now)) {
		const auto& joined = pack->members.Find(id)->entity;
		KillNotice::Alive(id);
		AsyncLog::InfoF(g_context, "[pack] joined: id=%u name=%s", id, joined.name.c_str());
		if (Pack::BossRank(joined) <= top) continue;
		top = Pack::BossRank(joined);
		pack->promoted = true;
		pack->boss = id;
	}
	for (const auto& enemy : died) KillNotice::Died(enemy, false);
	if (!pack->members.Living()) {
		End(!died.empty());
		return true;
	}
	const uint32_t held = TargetService::Held().Get()->entity.id;
	const auto among = Pack::OnScreenLiving(pack->members, ranked);
	auto aim = Pack::Aim(pack->frame, among, pack->members.Lives(held) ? held : 0, reach, pack->promoted, mayChange);
	if (aim) pack->promoted = false;
	else if (!pack->members.Lives(held)) {
		// None on screen: the nearest of those left, so that the key can say it is out of reach.
		const CurrentTarget::Tracked* nearest = nullptr;
		for (const auto& member : pack->members.list)
			if (member.loss == Loss::None && (!nearest || Apart(scene.world.player, member.entity.position) < Apart(scene.world.player, nearest->entity.position)))
				nearest = &member;
		aim = nearest->entity.id;
	}
	if (aim && *aim != held) {
		const Entity enemy = pack->members.Find(*aim)->entity;
		AsyncLog::InfoF(g_context, "[pack] aim: id=%u -> %u name=%s", held, enemy.id, enemy.name.c_str());
		Aim(enemy, pack->chosenMs);
	}
	return false;
}

bool Active() {
	const auto* pack = Current();
	return pack && pack->members.Living() > 0;
}

bool Holds(uint32_t enemy) {
	const auto* held = TargetService::Held().Get();
	return g_pack && held && held->source == CurrentTarget::Source::Pack && g_pack->members.Find(enemy);
}

bool InCrowd(uint32_t enemy) { return Holds(enemy) && g_pack->members.list.size() > 1; }

bool Owes() {
	Scene scene;
	if (!Active() || !Play::Look(GameSession::Now(), scene, false)) return false;
	return std::ranges::any_of(g_pack->members.list, [&](const CurrentTarget::Tracked& member) {
		return member.loss == Loss::None && std::ranges::find(scene.dead, member.entity.id) != scene.dead.end();
	});
}

bool Silences(const Entity& enemy) {
	// A unique or better has a name worth hearing whoever else leads the pack.
	return InCrowd(enemy.id) && enemy.id != g_pack->boss && Pack::BossRank(enemy) < 2;
}

uint64_t Ends() { return g_ends; }

void Tick(const Lifecycle& state, uint64_t now) {
	auto* pack = Current();
	if (!pack || MovementService::CurrentMode() == MovementService::Mode::Fight || now < pack->look) return;
	pack->look = now + PaceMs;
	Scene scene;
	if (!Play::Look(state, scene, false) || !scene.read) return;
	(void)Follow(scene, Play::Monsters(scene), MayChange(), AnyReach, false);
}

std::optional<CollisionWorld::Position> Spot(const Scene& scene, int skill) {
	if (!SkillFacts::OverAnArea(skill) || !Active()) return std::nullopt;
	const uint32_t held = TargetService::Held().Get()->entity.id;
	const auto among = Pack::OnScreenLiving(g_pack->members, Play::Monsters(scene));
	const auto aim = std::ranges::find_if(among, [&](const Candidate& monster) { return monster.entity.id == held; });
	if (aim == among.end()) return std::nullopt;
	const auto spot = Pack::Spot(scene.world, among, static_cast<size_t>(aim - among.begin()), CombatTarget::RangedReach);
	AsyncLog::InfoF(g_context, "[pack] spot for skill %d: %.0f,%.0f, aim id=%u at %.0f,%.0f, %zu on screen", skill, spot.x, spot.y, held,
		aim->entity.position.x, aim->entity.position.y, among.size());
	return spot;
}

bool Say(const Lifecycle& state) {
	if (!Current()) return false;
	Scene scene;
	if (!Play::Look(state, scene, false, true) || !scene.read) { ScreenReader::Speak(Strings::Current().worldUnread, true); return true; }
	const auto ranked = Play::Monsters(scene);
	if (Follow(scene, ranked, MayChange(), AnyReach, true)) {
		// Found out by this press, which is what is answered.
		if (g_ended.lost) {
			News::Told(News::Kind::Outcome, g_ended.lost->id);
			ScreenReader::Speak(TargetService::LossText(Loss::Missing, Play::NameOf(*g_ended.lost)), true);
		} else if (g_ended.alone) KillNotice::Died(*g_ended.alone, true);
		else KillNotice::SayPackDead();
		return true;
	}
	const Entity aim = TargetService::Held().Get()->entity;
	const std::string text = Line(*g_pack, scene, ranked, aim, true);
	AsyncLog::InfoF(g_context, "[pack] the target -> %s", text.c_str());
	ScreenReader::Speak(text, true);
	TargetService::Named(aim);
	return true;
}

void Reset() noexcept {
	g_pack.reset();
	g_pass.Clear();
	g_ended = {};
}
}
