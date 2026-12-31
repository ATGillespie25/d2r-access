#pragma once

#include <cstdint>
#include <vector>

// The game's own pointers to a function of Windows, found by the value they hold and replaced one by one: a filter on
// what the game calls, without touching its code.
//
// D2R's image is protected: its header lists no XInput import at all, and the protector fills the real import slots at
// run time. MEASURED offline 2026-09-21 in the 3.3.93787 image dump: the pad poll at 0x141210AC2 calls a thunk, jmp qword
// ptr [rip+...], whose slot at RVA 0x1CB1258 holds the XInput function. Finding slots by value keeps this free of
// build-specific addresses.
namespace D2RAccess::ImageSlots {
// Every aligned place in the image's data that holds `target`. Only data pages are read, never code, and only inside
// the image that begins at `image`.
std::vector<void**> Find(uintptr_t image, const void* target);
bool Write(void** slot, void* value);
}
