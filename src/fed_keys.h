#pragma once

#include <array>
#include <atomic>
#include <cstddef>

// The keyboard of test mode: which keys a test holds down, by Windows' key code. Any thread. Pure.
// Unit-tested (tests/test_mode_tests.cpp).
namespace D2RAccess {
class FedKeys {
public:
	static constexpr size_t Codes = 256; // Windows has no more key codes

	void Set(int key, bool down) { if (key > 0 && key < static_cast<int>(Codes)) down_[static_cast<size_t>(key)] = down; }
	bool Down(int key) const { return key > 0 && key < static_cast<int>(Codes) && down_[static_cast<size_t>(key)]; }
	void Clear() { for (auto& key : down_) key = false; }
private:
	std::array<std::atomic<bool>, Codes> down_{};
};
}
