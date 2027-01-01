# Checks worth a script

What isn't proven, can be proven in a test game, and may well be wrong. For assistants, never for the owner. The most worthwhile come first. Write each as a [check script](check-scripts.md) where it goes, or play it once with
[`run.py send`](driving.md). One that holds leaves this page, and a fault goes to the [bugs](../live-bugs.md). That something is new, or unheard, is no reason to add it.

Some need a prepared character that we don't have yet: a sorceress with a bolt, Blizzard, Telekinesis and Teleport, and a paladin with an aura and Zeal.

## In a fight and on the way

1. **Skill keys.** Every order is a cast: in the log the count rises and the mana falls (`[actions] skill order ... count 7 -> 8`), held, as a pair, under blows, and with faster casting. The aura is back after a cast, also one on no key. A skill put in another's place, and Escape held in the list. A melee skill at a far enemy; a bow or spell held while they close in; an attack while S is held. Teleport with an arrow, with S, at an exit, without a target, and where it can't land. Telekinesis, Taunt, Iron Golem and Enchant with and without a target. With the game's Quick Cast on, a flying skill at a farther monster (`aimed=1`), never yet confirmed.
2. **Keys and blows.** Keys held through a death, and through a window closing: nothing until they are pressed anew. An attack held until the mana is gone: "Refused" once. Let go after the first blow: the outcome is told. F on a chest right after a skill key, and F replaced at once by an arrow, End or another F. A walk ordered in the middle of a blow.
3. **What stands in the way.** A barricade, somebody in the camp, a Fallen in a passage of the Den, a shut door ("Blocked", then the door and where). An exit past unexplored ground: "No known way", and H names the same place.
4. **W and S.** S in a passage, in a dead end, with a boss among followers, and in the middle of a blow. W to an exit, which it must not cross, at a walking monster, and at the edge of known ground. Arrow, W, S, Shift and a skill key let go in every order, and F with W or S down. Log: `[steer]`.
5. **Loot.** A champion's drop: once, as it lands, the best and a count. A scroll with its tome, a key onto a stack, piles that merge, gold walked over. The loot filter: no name for what it hides, and "No loot. Filtered: 3".
6. **News of a fight.** Several killed at once; the last one killed as a place comes into view; one of two out of sight but alive; two of a kind under a held key; poison, in sight and walked away from. A unique's name and a boss's life at 75, 50, 25 and 10, once each. A shrine's words, stamina gone, mana low, poisoned and cursed.
7. **Packs.** Blizzard on a pack: where it lands and what it hits (`[pack] spot`), which needs the sorceress. A pack led by a unique or a champion, which no set-up makes: the boss, its line and its death.

## The rest

- **The describe key.** Checks 61 to 65 leave out: an enemy below full life, a boss, a player, a dropped item, a dead character, a
  text box, and the real keyboard, whose path through the loader `do` and `hold` don't take.

8. **The tutorial,** from the question to the end, on a new character, doing only what it says. Left in the middle and taken up again; Alt+L twice quickly. None of it was played since it was rewritten for the keyboard.
9. **Lists of the bag.** Stash tabs by Page Up and Down, a gem tab and a shared page among them, with the cursor on the gold. Alt+S on the bag and on a tab. U in a full bag. Free sockets under a gem. Worn gear that breaks. A potion key whose slot is empty, with such a potion in the bag.
10. **Levels of their own kind.** The Arcane Sanctuary with H and F to the end, pads included. The seals of the Chaos Sanctuary. The Flayer Jungle: how long K, L and H take, and whether the walk stutters (`ms=` in the `[known]` lines). A level explored to "No unexplored ground" and "100 percent explored", and one explored in an earlier game.
11. **Main menu.** Arrows pressed quickly and then Enter: the one named last begins. Back from the choice of class: the button or character once, no other before it.
12. **Camp.** A waypoint never lit before. The game's NPC Speech on text only and on audio only, backslash while somebody speaks, a quest's dialogue from the log, and the arrow during the words: what the `[speech] silent, game voice` lines hold.
13. **Windows not opened yet:** the cube, the mercenary's screen, Chronicle, the loot filter, a cinematic. The settings list over the main menu, the bag and the box for a name.
