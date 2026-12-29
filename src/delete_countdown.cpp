#include "delete_countdown.h"

#include "async_log.h"
#include "input_direction.h"
#include "native_ui.h"
#include "native_widgets.h"
#include "screen_reader.h"

#include <windows.h>

#include <string>
#include <utility>

namespace D2RAccess::DeleteCountdown {
namespace {
// Deleting a character takes A held while the modal counts down on screen (a tester,
// 2026-10-22). The count is said from the hold; the Confirm button's live text is logged
// to learn whether the game shows it there. docs/delete-character-modal.md
constexpr std::string_view Confirm = "Confirm";
uint64_t g_heldSince = 0;
bool g_keyHolds = false; // the keyboard's A is held on Confirm
int g_said = 0;
std::string g_face;
}

void SetKeyHold(bool held) { g_keyHolds = held; }

int HoldCountdown(uint64_t heldMs) {
	const uint64_t whole = heldMs / 1000;
	return whole >= static_cast<uint64_t>(DeleteHoldSeconds) ? 0 : DeleteHoldSeconds - static_cast<int>(whole);
}

void Reset() {
	g_heldSince = 0;
	g_said = 0;
	g_face.clear();
}

void Tick(const D2RL::PluginContext* context) {
	const uint64_t now = GetTickCount64();
	if (!InputDirection::FaceButtonHeld(InputDirection::FaceButton::A) && !g_keyHolds) {
		if (g_heldSince) AsyncLog::InfoF(context, "[modal] delete: A let go after %llu ms",
			static_cast<unsigned long long>(now - g_heldSince));
		g_heldSince = 0;
		g_said = 0;
		return;
	}
	if (!g_heldSince) g_heldSince = now;
	const uintptr_t panel = NativeWidgets::FindPanel(Panel);
	if (const uintptr_t confirm = panel ? NativeWidgets::FindChild(panel, Confirm) : 0) {
		if (std::string face = NativeUi::ButtonCaption(confirm); face != g_face) {
			AsyncLog::InfoF(context, "[modal] delete: Confirm reads \"%s\" after %llu ms held", face.c_str(),
				static_cast<unsigned long long>(now - g_heldSince));
			g_face = std::move(face);
		}
	}
	const int left = HoldCountdown(now - g_heldSince);
	if (left > 0 && left != g_said) {
		g_said = left;
		ScreenReader::Speak(std::to_string(left), true);
	}
}
}
