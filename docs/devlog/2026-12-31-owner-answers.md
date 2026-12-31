# Three answers of the owner, 2026-12-31

None of this has been played.

- **The stash needn't say "Stash" as it opens,** since the player knows they opened it. The question said it began with the tab. By the time it was
  answered the first words had gained "Stash," ahead of the tab, so the code and the answer differ ([live bugs](../live-bugs.md)).
- **The Ctrl+Numpad scanner keys are removed.** Page Up, Page Down and both with Ctrl do the same in play. A binding the loader saved for them is
  ignored, as for any action no longer registered.
- **Townsfolk are not named in passing** ([speech design](../speech-design.md), 10.8), arriving in town included: it is the same announcement, with the
  same switch. We had recommended keeping it on. The scanner, the keys and the quest mark's chime are as before. A config file that already says
  `enabled = true` is followed, though that was only our former default: it cannot be told from a choice, and the owner's own game has it.
  Renaming the key, as was done for the townsfolk tap, would turn it off for everyone, and would also drop the choice of anyone who meant it.
