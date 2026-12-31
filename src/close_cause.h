#pragma once

// Whether a window that shut did so for a key of the player's, who then needs no word of it. UI thread.
// docs/speech-design.md 10.7
namespace D2RAccess::CloseCause {
// The game shuts a window in the frame of the key, or a few after the click the mod made of it: a wait for its answer,
// counted in updates, as nothing in the message says what caused it.
inline constexpr int NearUpdates = 15;

class Watch {
public:
	// Each update. `acts`: a key or a button went down, or a click of the mod's is under way.
	void Update(bool acts) { since_ = acts ? 0 : since_ > NearUpdates ? since_ : since_ + 1; }
	bool Near() const { return since_ <= NearUpdates; }
private:
	int since_ = NearUpdates + 1;
};

// After the input of the update was read.
void Tick();
bool ByKey();
}
