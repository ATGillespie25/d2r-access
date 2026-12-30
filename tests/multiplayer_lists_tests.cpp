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
	Check(Summary("Hell \xE2\x80\xA2 and/or") == "Hell, and/or", "where only a count is left out");

	{
		constexpr std::string_view Form = "D2RLoaderMultiplayerPanel/DirectJoinContainer", Waiting = "D2RLoaderMultiplayerPanel/DirectJoinWaitContainer",
			Failed = "D2RLoaderMultiplayerPanel/DirectJoinFailedContainer";
		Wait wait;
		Check(!wait.Look("", 99999), "nothing asked for, nothing waited for");
		wait.Begin(Form, 1000);
		Check(!wait.Look(Form, 3999) && wait.Look(Form, 4000) && !wait.Look(Form, 4100), "three seconds without an answer are told of once");
		Check(!wait.Look(Form, 20999) && wait.Look(Form, 21000) && !wait.Look(Form, 90000), "and twenty, and no more");
		wait.Begin(Form, 1000);
		Check(!wait.Look(Waiting, 5000) && wait.Look(Waiting, 21000), "the loader's own wait has said that it waits");
		wait.Begin(Form, 1000);
		Check(!wait.Look(Failed, 1500) && !wait.Look(Form, 9000), "a failure is an answer");
		wait.Begin("", 1000);
		Check(!wait.Look(Waiting, 1500) && !wait.Look("", 1600) && !wait.Look("", 30000), "as is a wait that was cancelled");
	}
	Passed();
}
