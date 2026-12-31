# Menus as fast as the game

2026-12-31. The owner: play feels sluggish, and "those timers need to go". The [measurements](../answer-times.md) said where: an arrow to an item took 118 ms and a window about as long after its click, nearly all of it ours, and the
menu beside this one 500. They are 17, 17 and 84 now. The rule is the owner's: decide by what is true in the game, not by time, and where no fact exists ask for updates and time together. What stands for each wait was decided while building it. None of it has been
played by the owner yet; tests in the game used its own mouse events, not Windows' ones.

What decides now is in [how soon a menu answers](../menus.md#how-soon-a-menu-answers). What it rests on was read in the game's code and then seen in a game:

- The game knows what is under the pointer as it is put there, and draws its tooltip in that same update. 45 of 45 first tooltips after a landing were the new place's. The 90 ms that kept the old one out kept nothing out.
- The four handlers of the mouse's buttons all pass through a function we had hooked already. So we can count the presses and releases the game has had without another hook.
- New windows were whole at the first look, 68 of 68.

## Turned down

- **A shorter time.** 30 ms instead of 90 would have done at 60 updates a second, and failed on the slow screens and the fast ones.
- **A fixed number of updates between press and release.** It is a time that differs from player to player. The count says when the game has had it. Only a press that is never counted is given up on, after 3 updates and 50 ms.
- **Waiting for a tooltip with another text** than the one before. Two potions of a kind have the same.
- **The game's own record of the hovered place** as the sign for a grid. It knows the widget, but the place in a grid stayed 0 while the pointer went from cell to cell.
- **Pressing in the very moment of the key.** It would save one more update. But some of our own bookkeeping on a click is done after the click is given, and it would then come after the game's answer.
- **Reading an open menu again in every update, always.** It takes up to 6.5 ms, which is most of an update at 144 a second. After a click it is worth it, for 15 updates and a quarter of a second.
- **Stopping that look-out at the first change.** A window opens in one update and can be filled in the next.
- **The pad's 150 ms for a quest's text.** It stays: a pad comes to a quest without a click, and nothing we know tells when the pane is its own.

## What the game showed besides

An item just taken from a slot or the belt was said to be refused, half a second later. The reader looked at the hand once the click was over, and used to be too slow to find the item there already. It is judged now by what was
in hand as the button went down.

## What sounds different

A window opens as the key goes down, not as it comes up. The mod used to hold the mouse button for as long as the player held the key, everywhere, because one button in the game needs it: Yes in the question whether to delete a character.
Now only that one is held.
