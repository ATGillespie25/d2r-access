#include "multiplayer_lists.h"
#include "test_support.h"

using namespace D2RAccess;
using namespace D2RAccess::MultiplayerLists;

int main() {
	Check(OwnsWindow("D2RLoaderMultiplayerPanel") && !OwnsFront("D2RLoaderMultiplayerPanel"), "the window");
	Check(OwnsFront("D2RLoaderMultiplayerPanel/DirectJoinContainer") && !OwnsWindow("D2RLoaderMultiplayerPanel/DirectJoinContainer"), "and what is in front of it");

	using MultiplayerWindow::Rank;
	Check(!Rank("BrowseContainer") && !Rank("GameInfoContainer") && !Rank("HostContainer"), "the tabs are not in front");
	Check(Rank("FingerprintReportContainer") > Rank("DirectJoinFailedContainer") && Rank("DirectJoinFailedContainer") > Rank("DirectJoinWaitContainer")
		&& Rank("DirectJoinWaitContainer") > Rank("DirectJoinContainer"), "a failure is over the wait, and that over the form");
	Check(Rank("SomethingNewModal") && Rank("DirectJoinModal") < Rank("DirectJoinContainer"), "a form nobody knows is in front too, and never instead of a known one");
	Check(Tells("D2RLoaderMultiplayerPanel/DirectJoinFailedContainer") && !Tells("D2RLoaderMultiplayerPanel/DirectJoinContainer")
		&& !Tells("D2RLoaderMultiplayerPanel/JoinPasswordContainer") && !Tells(""), "a failure is read out, a form is not");

	Check(Raises("MaxPlayersIncrementButton") && !Raises("MaxPlayersDecrementButton") && !Raises("IncrementButton"), "a number is its raising button");
	Check(LowerOf("MaxPlayersIncrementButton") == "MaxPlayersDecrementButton", "and has the other beside it");
	Check(Spelled("LanOnlyToggle") == "Lan Only" && Spelled("MaxPlayersIncrementButton") == "Max Players" && Spelled("HostGameNameInput") == "Game Name", "a control with no caption: " + Spelled("HostGameNameInput"));
	Check(Row("JOHAN, 3/8, -") == "JOHAN, 3/8" && Row("JOHAN, 3/8, 45 ms") == "JOHAN, 3/8, 45 ms" && Row("-").empty(), "a row without its empty columns");
	Check(Summary("Normal \xE2\x80\xA2 Vanilla \xE2\x80\xA2 3/8 Players") == "Normal, Vanilla", "a summary without what the row said");
	constexpr std::string_view Hint = "Do not show this game in the game browser.";
	Check(WithoutHint("Unlisted, Do not show this game in the game browser.", Hint) == "Unlisted", "a caption loses the comma before its tooltip too");
	Check(WithoutHint("Refresh. Do not show this game in the game browser.", Hint) == "Refresh" && WithoutHint("Unlisted", Hint) == "Unlisted"
		&& WithoutHint(Hint, Hint) == Hint, "however they are joined, and is left alone where there is none");
	Check(Pressed(true, false) == Number::Steps && Pressed(false, true) == Number::Stays && Pressed(false, false) == Number::Off,
		"at its highest a number stays as it is, and is not unavailable");
	Check(Page({"Extension", "Version / Role", "Extension", "Version / Role", "Loot filter", "1.2 / Host", "Loot filter", "1.2 / Host"}, true)
		== "Extension. Version / Role. Loot filter. 1.2 / Host. Loot filter. 1.2 / Host", "the extensions' headings are said once, and a line of theirs as often as it is there");
	Check(Page({"JOHAN", "Level 5", "JOHAN", "Level 5", "Ends."}, false) == "JOHAN. Level 5. JOHAN. Level 5. Ends." && Page({"Extension"}, true) == "Extension" && Page({}, true).empty(),
		"and two players alike are two");
	Check(Summary("Hell \xE2\x80\xA2 and/or") == "Hell, and/or", "where only a count is left out");

	{
		constexpr std::string_view Form = "D2RLoaderMultiplayerPanel/DirectJoinContainer", Waiting = "D2RLoaderMultiplayerPanel/DirectJoinWaitContainer",
			Failed = "D2RLoaderMultiplayerPanel/DirectJoinFailedContainer";
		Wait wait;
		Check(!wait.Look("", 99999), "nothing asked for, nothing waited for");
		Check(!wait.Waiting(), "nothing is owed before anything was asked");
		wait.Begin(Form, 1000);
		Check(!wait.Look(Form, 3999) && wait.Look(Form, 4000) && !wait.Look(Form, 90000), "no answer is told of once");
		Check(!wait.Waiting(), "nor after the wait was told of");
		wait.Begin(Form, 1000);
		Check(wait.Waiting(), "what was asked for is owed");
		wait.Begin(Form, 1000);
		Check(!wait.Look(Waiting, 1500) && !wait.Look(Waiting, 60000), "the loader's own wait is an answer, and says itself that it waits");
		wait.Begin(Form, 1000);
		Check(!wait.Look(Failed, 1500) && !wait.Look(Form, 9000), "so is a failure");
	}
	Passed();
}
