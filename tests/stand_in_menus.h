#pragma once
// The way through the game's menus that check.py goes, for the stand-in of test_driver_tests.cpp: the title, the list of
// characters, which follows the save folder as the game's does, a level and its game menu. A character that is played has
// that written into its file, and the log says on entering whether it had been played before.
#include <windows.h>

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <string>
#include <system_error>
#include <vector>

class StandInMenus {
public:
	StandInMenus(std::vector<std::string>& log, std::vector<std::string>& panels, std::string& focus, bool& playing) : log_(log), panels_(panels), focus_(focus), playing_(playing) {}

	void Open(const char* saves) {
		saves_ = saves;
		playing_ = false;
		Show({"TitleScreenPanel"}, "");
		log_.emplace_back("[modal] TitleScreenPanel/InputPrompt \"Press Any Key\"");
	}
	void Key(WPARAM key) {
		if (saves_.empty()) return;
		if (Shows("TitleScreenPanel")) { if (key == VK_SPACE) List(); }
		else if (Shows("CharacterSelectPanel")) ListKey(key);
		else if (Shows("PauseLayout")) {
			if (key == VK_UP) focus_ = "Exit";
			else if (key == VK_ESCAPE) Level();
			else if (key == VK_RETURN && focus_ == "Exit") { std::ofstream(File(played_), std::ios::app) << "played"; List(); }
		}
		else if (key == VK_ESCAPE) { playing_ = false; Show({"HUDPanel", "PauseLayout"}, "ReturnToGame"); }
	}

private:
	std::filesystem::path File(const std::string& name) const { return saves_ / (name + ".d2s"); }
	bool Shows(const char* panel) const { return std::ranges::find(panels_, panel) != panels_.end(); }
	void Show(std::vector<std::string> panels, const char* focus) { panels_ = std::move(panels); focus_ = focus; }
	void List() { Show({"MainMenuPanel", "CharacterSelectPanel"}, "ListItem0"); }
	void Level() { playing_ = true; Show({"HUDPanel"}, ""); }
	std::vector<std::string> Names() const {
		std::vector<std::string> names;
		std::error_code gone;
		for (const auto& entry : std::filesystem::directory_iterator(saves_, gone)) if (entry.path().extension() == ".d2s") names.push_back(entry.path().stem().string());
		std::ranges::sort(names);
		return names;
	}
	void ListKey(WPARAM key) {
		const auto names = Names();
		if (names.empty()) return;
		if (key == VK_UP) {
			row_ = (row_ + names.size() - 1) % names.size();
			log_.push_back("[speech] interrupts: " + names[row_] + ", Level 5 Paladin");
		}
		if (key != VK_RETURN) return;
		played_ = names[row_ % names.size()];
		std::string text;
		std::getline(std::ifstream(File(played_), std::ios::binary), text, '\n');
		log_.push_back("[stand-in] enters " + played_ + (text.ends_with("played") ? ", played before" : ", new"));
		Level();
	}

	std::vector<std::string>& log_;
	std::vector<std::string>& panels_;
	std::string& focus_;
	bool& playing_;
	std::filesystem::path saves_;
	std::string played_;
	size_t row_ = 0;
};
