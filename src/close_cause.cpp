#include "close_cause.h"

#include "input_direction.h"
#include "menu_mouse.h"

namespace D2RAccess::CloseCause {
namespace { Watch g_watch; }

void Tick() { g_watch.Update(InputDirection::Pressed() || MenuMouse::Busy()); }
bool ByKey() { return g_watch.Near(); }
}
