#pragma once

#include <cstdint>
#include <string>
#include <string_view>

// The loader's multiplayer window: whether it is up, and which panel of its own is in front. It draws its Direct Join
// form, the wait and the failure over its tabs, inside one panel of the game, so nothing but their names tells which
// of them has the player. UI thread. docs/multiplayer.md
namespace D2RAccess::MultiplayerWindow {
inline constexpr std::string_view Panel = "D2RLoaderMultiplayerPanel";

// How a name ranks among the panels in front: the higher is drawn over the lower. 0 for anything else.
// DirectJoinContainer is MEASURED (2026-12-29); the others are the names in the loader's own code, so INFERRED.
constexpr int Rank(std::string_view name) {
	constexpr std::string_view Fronts[] = {"DirectJoinContainer", "JoinPasswordContainer", "DirectJoinWaitContainer",
		"DirectJoinFailedContainer", "FingerprintReportContainer"};
	int rank = 1;
	// Something of the loader's this does not know yet, by the name its forms have.
	if (name.ends_with("Modal")) return rank;
	for (const auto front : Fronts) if (++rank; name == front) return rank;
	return 0;
}

// Widget 0: the window itself is in front. The name is the window's and its own, "D2RLoaderMultiplayerPanel/DirectJoinContainer".
struct Front { uintptr_t widget = 0; std::string name; };

bool Open();
// Of the window's panel, as it shows now.
Front FrontOf(uintptr_t panel);
}
