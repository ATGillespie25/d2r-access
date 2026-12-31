#include "native_text_box.h"

#include "async_log.h"
#include "layout_check.h"
#include "native_memory.h"
#include "native_pointer.h"
#include "native_ui.h"
#include "text_field_edit.h"

#include <windows.h>

#include <functional>
#include <string>

namespace D2RAccess::NativeTextBox {
namespace {
// READ, 3.4.95041. The box's handler inserts a character (0x887B30) and takes a key (0x88B280) only when IsEditing says
// so: out of controller mode that is HasFocus, FocusManager+0x190 == box, and the box's input switch +0x589.
constexpr uintptr_t IsEditingRva = 0x88B180;
// The text of a box, size at +0x560: read by the key handler, which every kind of box inherits (INFERRED for the masked
// one, whose class the dump cannot name).
constexpr size_t TextOffset = 0x558;
struct Evidence { uintptr_t rva; size_t size; uint64_t hash; };
constexpr Evidence TypingChecks[] = {
	{IsEditingRva, 93, 0x7298296C487290B9ULL},
	{0x876160, 30, 0x5BCF373D67BF65B9ULL}, // HasFocus
};
constexpr Evidence SecretChecks[] = {{0x88B280, 1996, 0x5418715FED4D1374ULL}}; // a box's key handler

uintptr_t g_isEditing = 0;
bool g_secrets = false;

bool CallIsEditing(uintptr_t box, bool& editing) noexcept {
	__try {
		editing = reinterpret_cast<bool(*)(uintptr_t)>(g_isEditing)(box);
		return true;
	} __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
}
bool IsBox(uintptr_t widget) { return widget && NativeUi::Visible(widget) && NativeUi::Classify(widget).kind == UiText::Kind::TextInput; }
}

bool Initialize(const D2RL::PluginContext* context) {
	g_isEditing = 0;
	g_secrets = false;
	if (!context) return false;
	if (LayoutCheck::Verify(context, context->exeBase, TypingChecks, "text-boxes", "boxes of text can't be typed in with the keyboard"))
		g_isEditing = context->exeBase + IsEditingRva;
	g_secrets = LayoutCheck::Verify(context, context->exeBase, SecretChecks, "passwords", "the length of a password is not said");
	AsyncLog::InfoF(context, "[text-box] typing %s, passwords %s.", g_isEditing ? "verified" : "unavailable", g_secrets ? "counted" : "not counted");
	return Available();
}

bool Available() { return g_isEditing && NativePointer::Available(); }

bool TakeFocus(uintptr_t box) { return Available() && IsBox(box) && NativePointer::SelectInPlace(box); }

std::optional<bool> TakesKeys(uintptr_t box) {
	bool editing = false;
	if (!Available() || !IsBox(box) || !CallIsEditing(box, editing)) return std::nullopt;
	return editing;
}

bool HasKeys(uintptr_t box) noexcept {
	bool editing = false;
	return g_isEditing && box && CallIsEditing(box, editing) && editing;
}

bool Masked(uintptr_t box) { return box && NativeUi::Classify(box).name == "MaskedInputTextBoxWidget"; }

std::optional<Secret> SecretOf(uintptr_t box) {
	std::string text;
	if (!g_secrets || !Masked(box) || !NativeMemory::ReadEngineString(box + TextOffset, text)) return std::nullopt;
	const Secret secret{TextField::Characters(text), std::hash<std::string>{}(text)};
	SecureZeroMemory(text.data(), text.size());
	return secret;
}
}
