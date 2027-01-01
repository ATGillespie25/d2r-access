#include "target_service.h"

#include "async_log.h"
#include "ground_items.h"
#include "native_actions.h"
#include "native_ground_items.h"
#include "pack_service.h"
#include "phrase.h"
#include "play_scene.h"
#include "screen_reader.h"
#include "speech_strings.h"

#include <windows.h>

#include <atomic>
#include <cstdio>
#include <utility>

namespace D2RAccess::TargetService {
namespace {
const D2RL::PluginContext* g_context = nullptr;
CurrentTarget::Holder g_held;
std::atomic<bool> g_nearestAfterKill{true}, g_keepsDistance{false};
std::optional<EntityModel::Entity> g_named; // by the last line that named something
// The target as last logged.
struct Logged {
	uint32_t id = 0;
	EntityModel::Kind kind{};
	uint64_t placeId = 0;
	CurrentTarget::Loss loss = CurrentTarget::Loss::None;
	bool held = false;
	bool operator==(const Logged&) const = default;
} g_logged;
}

void Register(const D2RL::PluginContext* context) { g_context = context; }
CurrentTarget::Holder& Held() { return g_held; }

void Log(const char* why) {
	const auto* target = g_held.Get();
	Logged now;
	if (target) now = {target->entity.id, target->entity.kind, target->entity.placeId, target->loss, true};
	if (now == g_logged) return;
	g_logged = now;
	if (!g_context) return;
	if (!target) { AsyncLog::InfoF(g_context, "[target] cleared: %s", why); return; }
	const char* state = target->loss == CurrentTarget::Loss::Dead ? "dead" : target->loss == CurrentTarget::Loss::Missing ? "missing" : "chosen";
	AsyncLog::InfoF(g_context, "[target] %s id=%u kind=%d place=%llu by=%s seen=%llu ms ago at=%.0f,%.0f name=%s (%s)", state, target->entity.id,
		static_cast<int>(target->entity.kind), static_cast<unsigned long long>(target->entity.placeId), CurrentTarget::Name(target->source),
		static_cast<unsigned long long>(GetTickCount64() - target->seenMs),
		target->entity.position.x, target->entity.position.y, target->entity.name.c_str(), why);
	// Whether a monster keeps its id when its room is loaded again is not measured.
	if (target->namesake) AsyncLog::InfoF(g_context, "[target] an enemy of that name is there under a new id=%u", target->namesake);
}

void Choose(const EntityModel::Entity& entity, CurrentTarget::Source source) {
	const uint64_t now = GetTickCount64();
	g_held.Choose(entity, source, now);
	Log("chosen");
}

void Observe(const CurrentTarget::Reading& reading) {
	g_held.Observe(reading);
	Log("read");
}

void Clear(const char* why) {
	g_held.Clear();
	Log(why);
}

void Finish(const EntityModel::Entity& entity, const char* why) {
	// A pack's own look moves on from a member that is done with.
	if (PackService::Active() && PackService::Holds(entity.id)) return;
	if (g_held.Holds(entity)) Clear(why);
}

void Reset() noexcept {
	g_held.Clear();
	g_named.reset();
	g_logged = {};
}

std::string LossText(CurrentTarget::Loss loss, const std::string& name) {
	if (loss == CurrentTarget::Loss::None) return {};
	const auto& strings = Strings::Current();
	char text[512]{};
	std::snprintf(text, sizeof text, loss == CurrentTarget::Loss::Dead ? strings.targetDead : strings.targetGone, name.c_str());
	return text;
}

void Named(const EntityModel::Entity& entity) { g_named = entity; }
void NameNext() { g_named.reset(); }
bool JustNamed(const EntityModel::Entity& entity) {
	return g_named && CurrentTarget::Same(*g_named, entity) && (ScreenReader::JustSaid(Play::NameOf(entity)) || ScreenReader::JustSaid(Play::RankedName(entity)));
}

void SayStart(const EntityModel::Entity& entity) {
	const std::string name = Play::NameOf(entity);
	if (PackService::InCrowd(entity.id)) return ScreenReader::Withhold(name, "order", "of the pack");
	if (JustNamed(entity)) return ScreenReader::Withhold(name, "order", "already named");
	ScreenReader::Speak(name, true);
	Named(entity);
}

void NoteStart(const EntityModel::Entity& entity) {
	News::Note({.kind = News::Kind::Order, .words = [entity]() -> std::string {
		if (!Held().Holds(entity) || PackService::InCrowd(entity.id) || JustNamed(entity)) return {};
		Named(entity);
		return Play::NameOf(entity);
	}, .about = entity.id});
}

std::string OutcomeText(const EntityModel::Entity& entity, const char* format) {
	// Ground not explored yet has no name worth hearing: "Arrived" alone.
	const auto& strings = Strings::Current();
	if (format == strings.walkArrived && entity.category == EntityModel::Category::UnexploredRoom) return strings.arrived;
	// What was refused is always named: the player has to know what is still lying there.
	return format != strings.outcomeRefused && format != strings.outcomeLocked && JustNamed(entity) ? Phrase::Bare(format) : Phrase::Formatted(format, Play::NameOf(entity));
}
void NoteOutcome(const EntityModel::Entity& entity, const char* format, News::Kind kind) {
	News::Note({.kind = kind, .words = [entity, format] { return OutcomeText(entity, format); }, .about = entity.id});
}

std::optional<std::vector<EntityModel::Entity>> Items(uint32_t player, uint64_t session, bool wholeLevel) {
	GroundItems::Snapshot snapshot;
	if (!(wholeLevel ? NativeGroundItems::ReadLevel(player, session, snapshot) : NativeGroundItems::Read(player, session, snapshot)))
		return std::nullopt;
	std::vector<EntityModel::Entity> items;
	for (const auto& item : snapshot.items) {
		if (item.source != GroundItems::SourceKind::Item || item.name.empty()) continue;
		EntityModel::Entity entity;
		entity.id = item.id;
		entity.kind = EntityModel::Kind::Item;
		entity.category = EntityModel::Category::Item;
		entity.position = {item.position.x, item.position.y};
		entity.name = item.name;
		entity.unit = static_cast<uint8_t>(NativeActions::Unit::Item);
		entity.filtered = !GroundItems::LootFilter::Loops(item);
		entity.gold = item.gold;
		items.push_back(std::move(entity));
	}
	return items;
}

bool NearestAfterKill() { return g_nearestAfterKill.load(); }
void SetNearestAfterKill(bool on) { g_nearestAfterKill = on; }
bool KeepsDistance() { return g_keepsDistance.load(); }
void SetKeepsDistance(bool on) { g_keepsDistance = on; }
}
