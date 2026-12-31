#include "target_readout.h"

#include "spoken_direction.h"

#include <cstdio>

namespace D2RAccess::TargetReadout {
namespace {
// Whether a way out may be called after its destination alone. A name the mod put together says
// more: whose portal, which of the seven tombs, the way back to where the player died.
bool CalledAfterDestination(const EntityModel::Entity& entity) {
	using EntityModel::Category;
	return entity.kind == EntityModel::Kind::Exit && entity.owner.empty() && entity.worldName.empty()
		&& (entity.category == Category::Exit || entity.category == Category::Portal || entity.category == Category::Quest);
}
}

std::string Name(const EntityModel::Entity& entity, std::string_view destination, const Strings::Table& strings) {
	if (entity.kind == EntityModel::Kind::Room && entity.category == EntityModel::Category::UnexploredRoom) return strings.unexplored;
	if (!destination.empty() && CalledAfterDestination(entity)) return std::string(destination);
	return entity.name;
}

std::string Ranked(const EntityModel::Entity& entity, const std::string& name, const Strings::Table& strings) {
	return entity.enemy.rank.empty() ? name : entity.enemy.rank + strings.listSeparator + name;
}

std::string Full(const EntityModel::Entity& entity, const std::string& name, CollisionWorld::Position offset, double distance,
	const std::string& detail, bool asked, const Strings::Table& strings) {
	std::string details;
	for (const auto* part : {asked ? &entity.enemy.nature : nullptr, &entity.enemy.details, &detail}) {
		if (!part || part->empty()) continue;
		if (!details.empty()) details += strings.listSeparator;
		details += *part;
	}
	const auto where = Say(Ranked(entity, name, strings), offset, distance, strings);
	return details.empty() ? where : where + ". " + details;
}

std::string Way(const std::string& name, CollisionWorld::Position offset, double distance, const Strings::Table& strings) {
	char text[512]{};
	std::snprintf(text, sizeof text, strings.surveyBearing, name.c_str(),
		EntityModel::UnderPlayer(distance, {}) ? strings.scanAdjacent : SpokenDirection::Of(offset, strings));
	return text;
}

std::string Say(const std::string& name, CollisionWorld::Position offset, double distance, const Strings::Table& strings) {
	const EntityModel::Settings settings;
	char text[512]{};
	if (EntityModel::UnderPlayer(distance, settings)) {
		std::snprintf(text, sizeof text, strings.surveyBearing, name.c_str(), strings.scanAdjacent);
		return text;
	}
	const std::string number = EntityModel::Yards() ? std::to_string(EntityModel::SpokenCount(distance))
		: EntityModel::DistancePhrase(distance, settings, strings);
	std::snprintf(text, sizeof text, strings.surveySteps, name.c_str(), SpokenDirection::Of(offset, strings), number.c_str());
	return text;
}
}
