#pragma once

#include <D2RLPlugin/api.h>

#include <cstdint>

// The first order of each game of a test: to walk to where the character stands, which moves nobody. The client leaves out
// an order that is the same as its last one and given in the same step of the game's clock, also when that last one
// was given in the game before, at the same time since its start. Scripts do just that, one after the other in one loaded
// game: Escape on the death screen was lost (docs/engine-facts.md#dying). Test mode only.
namespace D2RAccess::FirstOrder {
class Watch {
public:
	// `session`: the game being played, 0 for none. Until the order was given.
	bool Due(uint64_t session, bool standing) const { return session && session != given_ && standing; }
	void Given(uint64_t session) { given_ = session; }
private:
	uint64_t given_ = 0;
};

void Tick(const D2RL::PluginContext* context);
}
