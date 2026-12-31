#include "image_slots.h"

#include <windows.h>

#include <algorithm>

namespace D2RAccess::ImageSlots {
std::vector<void**> Find(uintptr_t image, const void* target) {
	std::vector<void**> slots;
	const auto* dos = reinterpret_cast<const IMAGE_DOS_HEADER*>(image);
	if (dos->e_magic != IMAGE_DOS_SIGNATURE) return slots;
	const auto* nt = reinterpret_cast<const IMAGE_NT_HEADERS64*>(image + static_cast<uintptr_t>(dos->e_lfanew));
	if (nt->Signature != IMAGE_NT_SIGNATURE) return slots;
	const uintptr_t end = image + nt->OptionalHeader.SizeOfImage;
	constexpr DWORD Data = PAGE_READONLY | PAGE_READWRITE | PAGE_WRITECOPY;
	for (uintptr_t at = image; at < end;) {
		MEMORY_BASIC_INFORMATION region {};
		if (VirtualQuery(reinterpret_cast<const void*>(at), &region, sizeof(region)) == 0) break;
		const uintptr_t regionEnd = std::min(end, reinterpret_cast<uintptr_t>(region.BaseAddress) + region.RegionSize);
		if (region.State == MEM_COMMIT && (region.Protect & Data) != 0 && (region.Protect & PAGE_GUARD) == 0) {
			for (uintptr_t slot = (at + 7) & ~uintptr_t { 7 }; slot + sizeof(void*) <= regionEnd; slot += sizeof(void*)) {
				if (*reinterpret_cast<void* const*>(slot) == target) slots.push_back(reinterpret_cast<void**>(slot));
			}
		}
		at = regionEnd;
	}
	return slots;
}

bool Write(void** slot, void* value) {
	DWORD previous = 0;
	if (!VirtualProtect(slot, sizeof(void*), PAGE_READWRITE, &previous)) return false;
	InterlockedExchangePointer(slot, value);
	DWORD ignored = 0;
	(void)VirtualProtect(slot, sizeof(void*), previous, &ignored);
	return true;
}
}
