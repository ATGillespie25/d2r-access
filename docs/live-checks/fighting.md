# Live checks: fighting

F, the skill keys, what is said in a fight and after it. Guests' versions are on the [multiplayer page](multiplayer.md).

## First

1. Cast with no mana and in town: "Refused" once, within about a second. Nobody about: "No enemies", cutting in over other speech. Hold an attack until the mana is gone: "Refused" once, and the arrows walk again; the same with a corpse skill. "Refused" with mana left is a bug; a cast the game won't take has `taken=0` in its `skill order` line.
2. Kill the last enemy beside a chest and press F at the same moment: "No enemies", and you stay. The next F says the chest and goes, also after "No enemies" came by itself. Does mashing F walk you off too soon?
3. Take damage: "Life 48" waits its turn, 25 and 10 cut in, healing says nothing. Is 25 the right line, or does it cut in too often? Life key: "Life 23, 47 of 203", then any poison or curse.
4. Fight with quests, gold and places about: none said till no enemy is on screen, then one by one. Does an enemy you can't get at, behind a wall, hold them too long? Is one "450 gold" for the fight welcome? Tab quickly several times mid fight: waiting news, such as a quest update, still comes once calm.
5. Aura on the right hand and on a key, cast another right-hand skill: the aura returns with no word. Also with the aura on no key, and with Attack in the right hand. "Off, Prayer", "Right skill, Fire Bolt" or `could not be given back` in the log is a bug. Log: `giving the right hand back skill 99 by slot 2: taken=1`, or `by itself: taken=1`.
6. Press 1 to 4 on a slot with a potion: nothing from the mod. Empty slot: "Empty", also with Shift. With a potion in the bag, if the game drinks that one, "Empty" is wrong. Log: `[belt]`.

## The skill keys

Use a character with an attack spell, and a Paladin with an aura for the aura checks. Turn the game's Quick Cast off unless a check says on. Keep the log: the lines
`[skill-key]` and `[skill-assign]` settle most of it. Turn on `access-actions log on` for the two questions. **Do the first question and then assigning first:** the rest rests on them.

- Does the hand change at once? Alone it is: `waited=15`. As a guest tap Q for a skill no hand holds: `waited=` in its `[skill-key]` line is about 16 ms if at once, the round trip if not. If a hand is seen to change, change back and change again ("the hand holds 99 instead of 36"), say so.
- Is every order a cast? Hold Q at an enemy that lives ten seconds, then tap Q twice and Q then R about 200 ms apart: the mana falls for every order. Log: `[actions] skill order ... taken=1 count 7 -> 8 ... 520 ms long`, held 530 to 560 ms apart. No mana spent means the time is too short, a gap by ear too long. Then other skills, a blow, Zeal, and faster-casting gear, which must shorten both.
1. Assigning, new character: Alt+S, "Right Mouse-Button Skill", then the first skill's name alone, without its damage or anything about F1. Shift+Q on a skill: "Fire Bolt, Q" once. Put another on Q: it, then "Replaced, Fire Bolt", heard to the end. "Refused" means our way is wrong: does F1 work there? Then the list says "Assigned to Q". Assign and close with Q still down: nothing is cast. The key survives a restart; the same with Alt+A. Escape in the list, tapped and held: it shuts silently and the pause menu stays shut; once more opens it. Log: `[skill-assign] slot=0 skill=36 had=0 taken=1`, `ClosePanel SkillSelect`, no `OpenPanel` of `PauseLayoutGarden`.
2. Tab to an enemy, tap Q: one cast, no word if you had chosen it. Tap as fast as you can: one cast each. Any delay you notice?
3. Hold Q: it goes on at the pace of the game's quick cast, names the next enemy after a kill, stops when let go. With after-kill-nearest off it stops at the kill. Hold Q, add E, let go of E: Q goes on.
4. Tap a melee skill at a far enemy: one walk up, one blow, the name once. With Shift it swings where you stand.
5. An aura's key switches to it, says it, and it stays.
6. The hand gets its skill back about half a second after a cast. Too late for an aura?
7. At an enemy you must walk to, two skill keys as a quick pair, ten times: both cast each time, in order. If one is ever left out, a quarter second is too short for your hands. Tap one key twice on such a walk: two casts, no pause in the walk.
8. The same, but change your mind once you hear the walk: the second is named and goes at once, the first is not cast. Two skills tapped quickly in place: both, in order, and the aura comes back, not the first skill. Swap weapons or open the inventory right after a cast: is the hand right afterwards?
9. Under blows from several enemies, tap one and then two skills: each comes, in order. "Refused" here is a bug.
10. Hold a skill at an enemy out of reach, and after "Out of reach" tap a buff: it comes at once.
11. A skill key in place of one not cast yet, at an enemy: the skill's name, then the enemy's, neither cut off.
12. Teleport with an arrow held, with S held, at an exit chosen with L, and with no target: "No target". Held, it hops on. Hold S, tap Teleport, let go of both at once: you land away from the enemies, never on your target. Hold both and let go of S first: hopping ends. Flee into a pack and say if you still land in one; the log has every aim.
13. Tap Teleport at open ground: silence. Hold it where it can't land: "Refused, Teleport", once.
14. Hold S, tap an attack: it casts and you go on backing away. How long do you stand? Blizzard lands on the target.
15. Game's Quick Cast on: a cast says no skill name, selecting a skill does. F1 with nobody about: "No enemies", no cast. Kill with a quick cast, and with poison: "Dead" as it happens.
16. Quick Cast on, choose a farther monster and press a flying skill's key: that monster is hit, log `aimed=1`. Never yet confirmed.
17. Die with a skill key held: after coming back nothing is cast until you press again.
18. Skills with their own target: Telekinesis at a chest, a potion and an enemy chosen with the scanner; Taunt with nothing chosen; Iron Golem at a metal item; Enchant with a friend chosen and none. Each acts on what was chosen or says why not. Telekinesis says "Picked up", "Used" or "Refused" and the name, a kill is "Dead". A ring, a town portal, stairs: "Refused", nobody goes anywhere. A waypoint's menu opens.
19. Tap a skill and at once F at a chest, then Shift+Home, then Ctrl+R: the first two cast then go, Ctrl+R goes at once. Log: `[keyboard] act: after the skill key before it`, or `[speech] silent, replaced, skill key: ...`.

## F and attacking

1. F once at a chosen monster: one blow, walking up first if far, its name heard. Held: still one. With a bow too, and Shift+F takes no step.
2. F twice quickly at a monster: the second blow follows, or you hear why not.
3. Nothing chosen, an enemy on screen and a nearer chest, F: the enemy's name and direction, no number, and the walk or blow begins.
4. F with nothing chosen and no enemy on screen: it names the nearest loot or chest and takes it. Beside an exit, waypoint or townsperson alone: "Nothing near".
5. Type a chat line with F, Q and D in it: nothing opens, nobody moves.
6. In the inventory press Q, F or J, keep it down and close the inventory: nothing happens until you let go and press again. The same with Ctrl+R after "repair all", with an arrow first pressed in the inventory, and with a key held as a conversation or chat closes.
7. Walk with F, hold End two seconds: "Stopped" once, Home still names the target. The same while holding a skill key. Hold Y: one weapon swap.
8. Alt+R, then walk with arrows and F: "Walking" or "Running", and the steps match. Kept after a restart.
9. F at a monster: no "Refused" while blows land. Without mana for the skill: "Refused".
10. F on a chest and at once an arrow, End or another F: nothing is said of the first. Hold an arrow and F on a near chest: you walk to it, "Used", then on by the arrow. The same with Ctrl+R and Shift+Home. Let go of the arrow on the way: you still get there.
11. Hold a skill key at an enemy behind a barrel or in a crowd: "Blocked, going round" and you get there, or "Out of reach". You never run off screen or change enemy while the chosen one lives.
12. Hold Attack with a spear or polearm, then a short weapon: the blows land. Log: `[keyboard] fight: melee range N` changes.
13. Hold a skill key at an enemy and let go right after the first blow: the outcome is still told. One the game refuses says "Refused" once, about a second after.
14. Hold a bow or spell attack while monsters close in: you stay where you are.
15. Tab to a farther monster, hold A: it is attacked and no other name is spoken.
16. Hold a skill key through two kills of one kind: "Fallen, left", then "Next, up", never "Killed" between, and the attack goes on. Till none is left: "No enemies", without "Killed".
17. Ctrl+S, Enemies, turn off going on after a kill: only the death is spoken and the attack stops until you press again.
18. Unsummon with a chest, unexplored ground or nothing chosen: "Refused, Unsummon".
19. Y in the middle of a cast, so that the game refuses: "Refused".
20. Y mid blow: "Refused" at once. Y with no weapon in either set: "Weapon set 2, no weapons", at once.
21. "Refused" for a thing the next F uses: keep the log's `[act] refused id=` line.
22. Any "Mod: can't read the world" or "Mod: off, ..." heard in play: keep the log.

## Names, deaths and news

1. Kill one of two and Tab at once: the other's name, direction and number whole, then "Killed Fallen". Does that still sound like the first one?
2. Tab to an enemy, wait ten seconds with nothing else said, kill it with others about: "Dead", without the name. Is the name missed? If something was said since, "Killed Fallen" once.
3. A spell that kills several at once: one line, "Killed 3".
4. Kill one of two while the other, chosen with Tab, runs off screen: no "No enemies" while it lives.
5. Poison an enemy, stay in sight: "Killed Fallen" whenever it dies. Walk away from a poisoned one: nothing, and the log says "is gone: its death is not watched for any more".
6. Tab to a minion: "Fallen, down, 2. Minion". Backslash: "Fallen, down, 2. Demon, Minion".
7. Tab to a unique: "Unique, Grief Tongue the Cold, up, 12. Extra Strong". F with nothing chosen: "Unique, Grief Tongue the Cold, down right". Its death: "Killed Grief Tongue the Cold".
8. Rakanishu or Blood Raven: life at 75, 50, 25 and 10 percent, then "Dead" and the name, once. Once each too when killed with a held skill key, by poison while you walk up with W or Shift+Home, and by a friend.
9. Kill the last enemy in sight as something comes into view, such as the Den: "No enemies" first, then "Found, Den of Evil".
10. F on a shrine: "Used, Mana Recharge Shrine" whole, then "Your spiritual force recovers quickly.", or only the second. Neither is cut off.
11. Run until you can't: "Out of stamina" once, and nothing about stamina before.
12. Fall below a quarter life and press Z in the same moment: the life once.
13. Drop below half life and drink at once while something is said: no "Life 48" afterwards. Get "Life 48" to wait and press the life key: its answer, and no "Life 48" after it.
14. Cast until mana is low: one "Mana 18", nothing more until it has been well up again.
15. Get poisoned and cursed: "Poisoned", the curse's name, no word when they end.
16. Game's options, life orb text off, Z: "Life unknown" at once, then what to turn on.
17. Z, X and low life speak as before, and the tutorial repeats or skips nothing.
18. Tab to an enemy, X, then F: the mana, then the enemy's name again. Tab, then F alone: the name once.
19. Any key during the tutorial's words or "Life 20": the answer at once, and the words don't come back.
20. X just as you cross into another area: the mana whole, then the area's name before the game's banner, nothing before it. In a terror zone "Terrorized" follows with the banner.
21. Is the pause between two lines of news long enough? News goes when the reader reports silence, one line at a time.
22. Ctrl+S, Announcements: eleven rows, each on or off.
23. Gain a level: "Level 3. Stat points to spend: 5, skill points: 1" once, and nothing like it on joining. Log: `[progress] level 3, 5 stat and 1 skill point(s) to spend`; short numbers mean the points came later than 300 ms.
