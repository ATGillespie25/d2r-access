#pragma once

#include <string>
#include <utility>

// The name of the area the player comes into, said as the level changes. The game's banner follows and only adds what the
// level alone does not tell, a terror zone's word. Pure; docs/speech-design.md, 2.9
namespace D2RAccess::AreaName {
class Names {
public:
	// The player came into a level. What to say; empty when its name can't be read, and then the banner's own words stand.
	std::string Entered(std::string name) {
		name_ = std::move(name);
		awaited_ = true;
		if (name_.empty() || shown_.whole.empty()) return last_ = name_;
		return Add(std::exchange(shown_, {}), true); // the banner was there first
	}
	// A banner came up: all its words, and those beside the area's name. `unsaid`: the name still waits to be said.
	// What to say, in the place of the name where that waits; empty when there is nothing new in it.
	std::string Banner(std::string whole, std::string extra, bool unsaid) {
		Shown shown{std::move(whole), std::move(extra)};
		if (awaited_) return Add(std::move(shown), unsaid);
		shown_ = std::move(shown); // the level's event may still come; if none does, the player is where they were
		return {};
	}
	void BannerGone() { shown_ = {}; }
	const std::string& Last() const { return last_; }
	void Reset() { *this = {}; }

private:
	struct Shown { std::string whole, extra; };
	std::string Add(Shown shown, bool unsaid) {
		awaited_ = false;
		if (name_.empty()) return last_ = std::move(shown.whole);
		if (shown.extra.empty()) return unsaid ? last_ = name_ : std::string{};
		last_ = name_ + ". " + shown.extra;
		return unsaid ? last_ : shown.extra;
	}
	std::string name_, last_;
	Shown shown_;
	bool awaited_ = false; // the banner of the level come into has not been seen yet
};
}
