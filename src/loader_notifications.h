#pragma once

#include <cstdint>
#include <string_view>

namespace D2RL {
struct PluginContext;
}

// D2RLoader's notification center over the main menu, which the loader toggles without a message to the game.
namespace D2RAccess::LoaderNotifications {

// D2RCore 1.4.1-beta: notification center layout binding at RVA 0x3C5710.
inline constexpr std::string_view Panel = "D2RLoaderNotificationCenterPanel";
inline constexpr std::string_view RowPrefix = "D2RLoaderNotificationRow";
inline constexpr std::string_view Close = "NotificationCloseButton";
inline constexpr std::string_view Detail[] = {"NotificationDetailSeverity", "NotificationDetailTitle", "NotificationDetailText"};
inline constexpr std::string_view Empty = "D2RLoaderNotificationEmptyState";

// The loader's own test, whether the center is open: shown and enabled.
bool Shown(uintptr_t panel);
// Puts the center among the open panels, or takes it out, before the menu's input is read. True when that changed.
bool Sync(const D2RL::PluginContext* context);
void Opened();
// While it is the panel on top: the notification chosen, as its details change.
void Tick();

}
