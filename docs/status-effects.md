# Harmful states on the player (2026-10-14)

A tester asked for poison, freezing, chill and every curse to be spoken with high priority as
they begin. They are said as "Poisoned", "Frozen", and a curse as its name alone, "Amplify Damage".

## Reading

The verified state checker `0x3351B0(unit, state)` takes any `states.txt` row. It checks the state index against the
active table bank and tail-calls `0x2F6220`, which tests the bit in the unit's active state list at `statlist+0xAF0`.
That it is what the screen shows is proved for poison (mapped image of 3.3.93787, 2026-09-23): `AttributeBallWidget`
colours the health orb with `poisonHsvTransform` (`+0x620`) when its colour method (`0x14C9D5A`) gets true from the
checker with state 2 for the local player (`0x14C9E25`). Tie any further state to the game's own rendered effect or
`states.txt` row before speaking it; the loader's `DataTables::States` describes states but not which are active. The
dated record is [in history](history/combat-status-evidence.md). `NativeStatus::PlayerStates`
asks it for each listed state on the live local player, under the same fingerprints; a fault or a
dead or absent player reads nothing, which changes nothing.

## Which states

`game-data/global/excel/states.txt` (232 rows, Reign of the Warlock included; `*ID` = row) has no
debuff column, so the list is explicit (`src/status_effects.h`):

| state | row | named by |
|---|---|---|
| poison, freeze, cold, stunned, slowed | 2, 1, 11, 21, 24 | the mod's own words (no game string names them) |
| amplifydamage, weaken, dimvision, ironmaiden, terror, attract, lifetap, confuse, decrepify, lowerresist | 9, 19, 23, 55, 56, 57, 58, 59, 60, 61 | the game's name of the skill whose `auratargetstate` they are (66, 72, 71, 76, 77, 86, 82, 81, 87, 91) |
| defense_curse, blood_mana | 113, 114 | the mod's own words: skills 309 and 310 have no description |

Left out on purpose: the `curse=1` rows that are buffs or shrines (battlecry 89, shrines
128-137, bloodlust 141, cloaked 156), taunt (27, a monster cannot cast it on the player), and the
Warlock's hex debuffs (199, 201, 217), which only a Warlock casts. Unverified whether monsters
can reach a player with them; add a row once a log shows one.

## Speaking

`StatusEffects::Tracker` takes a silent baseline on entering a game. A beginning waits its turn, since there
is nothing to do about it until it ends. An end is said only with `status-end-alerts` on (off by default; the
log has it either way), after `EndHoldMs` (500 ms since 2026-10-19, was 1 s) without the state, and a state back within that time is
the same one going on, so a chill renewed by each cold hit is one chill. The life key and BACK+X add the
states on the player. Switch `status-alerts` (Alerts, on). Log: `[vitals] effect began|ended`.

How far beginnings and endings may cut in is the player's choice ([speech priority](speech-priority.md)); both
wait by default. Testers of upstream had beginnings held and endings cutting in.

## Shrines ending (2026-10-15)

Shrine blessings (states.txt `shrine_armor` 128 to `shrine_experience` 137, one at a time) are watched the same
way: when the last one leaves the player, "Ended, shrine blessing" (the shrine's own text already says its start).
It is said whatever `status-end-alerts` is, since no key tells whether a blessing is still on. Logs: `[vitals] effect began`, `[vitals] shrine effect ended`.

## Stamina potions and running skills (2026-10-18)

A stamina potion's state (states.txt `staminapot` 180) holds the bar full; more potions add to its
time. Its start says "Stamina held full" and its end "Ended, stamina potion", under the same `status-alerts` switch (`[vitals] stamina
potion began|ended`). BACK+X can also say the skills running on the player (`skill-report`, on since 2026-10-18):
the states of `src/generated/skill_states.h` (`tools/gen_skill_states.py`: each class skill's
`aurastate`, not summons' and not a state two skills share), named by their skill, "aura" when
skills.txt says so.

## Antidote and thawing potions (2026-10-18)

Their states (states.txt `antidote` 178, `thawing` 179) add 50 poison or cold resistance for their
time; the game shows nothing for it. A state that begins says "Fortified" `EndHoldMs` later
and only once no ended effect waits to be said (`Tracker::EndPending`), so "Ended, poison"
comes first. More doses of the running potion say nothing, and the end is silent on purpose: a
sighted player gets no notice either (the tester). `[vitals] fortifying potion began`.

## Buff expiration

These are all **30 effects** that can trigger a buff expiration alert. The class
identifies the skill. You can also hear an alert when a buff an ally cast on you
wears off or when a shield breaks.

Ctrl+S or Mod+RB (Mod+R1 on PlayStation) opens settings. Alerts > Buff expiration
(`buff-end-alert`) offers off, chime (default), speech or both. It follows the master
vitals switch. The chime follows mod sounds and has a Sound glossary entry. Speech
uses the status-end priority, with the game's localized skill names.

| Class | Player effects |
|---|---|
| Assassin | Burst of Speed, Fade, Blade Shield, Cloak of Shadows, Venom |
| Barbarian | Shout, Battle Orders, Battle Command, Frenzy |
| Druid | Werewolf, Werebear, Feral Rage, Maul, Hurricane, Armageddon, Cyclone Armor |
| Necromancer | Bone Armor |
| Paladin | Holy Shield |
| Sorceress | Frozen Armor, Shiver Armor, Chilling Armor, Energy Shield, Enchant, Blaze, Thunder Storm |
| Warlock | Consume, Psychic Ward, Hex: Bane, Hex: Siphon, Hex: Purge |

**No potion triggers this alert.** With **Status effect and curse alerts** on,
a Stamina Potion announces its start and end. Antidote and Thawing Potions say
"Fortified" when their protection starts and stay silent when it ends.
Drinking another dose while the same effect is active gives no extra alert.
Shrine blessings, harmful effects and Assassin charge-ups also have separate alerts.

The on-demand skills report checks a wider list of 62 states, including the 30
above. It never announces expirations. Bind Demon appears only in that wider
list. No Amazon skill triggers the buff expiration alert.

### How the list is built

The [generated skill table](../src/generated/skill_states.h) lists the game state
and skill IDs in `SkillStates` and selects the 30 distinct states in `Buffs`.

`tools/gen_skill_states.py` selects player casts with `auralencalc` from skills.txt,
positive timed melee effects and shields that absorb damage. Enhanced Entropy (397)
has `passive=1`, `passivestate=shadow_mastery` and no timed player state. Auras,
charge-ups, penalties, periodic attacks and effects on pets are excluded.

`VitalsService::CheckBuffs` samples the local player.
The state disappearing is what matters, so depletion or early removal also counts.
A missing player, death or failed read clears the baseline. The same 500 ms hold as
harmful effects absorbs refreshes. A replacement in the same states.txt group cancels
the pending end. Feral Rage and Maul can coexist with their forms, so they are tracked
independently. Ends confirmed together share one cue and one list of names. Ends
confirmed outside foreground play are silent.
