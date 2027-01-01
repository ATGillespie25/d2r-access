# The menu keys that said nothing, or the wrong thing first

Decided by an assistant on 2026-12-31 while mending bugs of [live-bugs](../live-bugs.md). Checked in test copies, not played.

**A second press.** Menu clicks were dropped when they came within 200 ms of the last, to keep a held key from clicking twice. That dropped deliberate presses
too, in silence. A press is now told from a repeat by whether the key came up ([menus](../menus.md#a-second-press)). Acting on every press was turned down:
after Ctrl+A the next item slides under the cursor, and a fast second press would sell or drop it unheard. Queuing the press till the outcome was turned
down too: it would then act on something the player did not have in front of them when they pressed. So it is answered "Not yet".

**Outcomes that came second.** The Shift or Ctrl that the mod holds for a click was counted as a key the player pressed since, which put the outcome behind
what the cursor read. Shift, Ctrl and Alt alone are no longer counted as presses anywhere. With that the outcome of a Shift or Ctrl key cuts in, as the
scripts had not expected and as the design asks of an answer to a key.

**Ctrl+Tab in a shop.** Going on to the game menu was turned down, since opening it shuts the shop.

**The version button** in character creation is the game's help icon and takes no click. Its words are about the version chosen, so Enter on it names that.
