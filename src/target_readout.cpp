#include "target_readout.h"

#include "spoken_direction.h"

#include <cstdio>

namespace D2RAccess::TargetReadout {
namespace {
// Whether a way out may be called after its destination alone. A name the mod put together says
// more: whose portal, which of the seven tombs, the way back to where the player died.
bool CalledAfterDestination(const EntityRadar::Entity& entity) {
	using EntityRadar::Category;
	return entity.kind == EntityRadar::Kind::Exit && entity.owner.empty() && entity.worldName.empty()
		&& (entity.category == Category::Exit || entity.category == Category::Portal || entity.category == Category::Quest);
}
}

std::string Name(const EntityRadar::Entity& entity, std::string_view destination, const Strings::Table& strings) {
	if (entity.kind == EntityRadar::Kind::Room && entity.category == EntityRadar::Category::UnexploredRoom) return strings.unexplored;
	if (!destination.empty() && CalledAfterDestination(entity)) return std::string(destination);
	return EntityRadar::SpokenName(entity, strings.listSeparator);
}

std::string Say(const std::string& name, CollisionWorld::Position offset, double distance, const Strings::Table& strings) {
	const EntityRadar::Settings settings;
	char text[512]{};
	if (EntityRadar::UnderPlayer(distance, settings)) {
		std::snprintf(text, sizeof text, strings.surveyBearing, name.c_str(), strings.scanAdjacent);
		return text;
	}
	const std::string number = EntityRadar::Yards() ? std::to_string(EntityRadar::SpokenCount(distance))
		: EntityRadar::DistancePhrase(distance, settings, strings);
	std::snprintf(text, sizeof text, strings.surveySteps, name.c_str(), SpokenDirection::Of(offset, strings), number.c_str());
	return text;
}
}
