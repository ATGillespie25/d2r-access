#include "close_cause.h"

#include "input_direction.h"
#include "menu_mouse.h"

namespace D2RAccess::CloseCause {
namespace { Watch g_watch; }

void Tick(uint64_t now) { g_watch.Update(InputDirection::Pressed() || MenuMouse::Busy(), now); }
bool ByKey() { return g_watch.Near(); }
}
