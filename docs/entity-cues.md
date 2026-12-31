# NPC and enemy sounds

Enabled by default. These short synthesized pulses use the fixed screen
axes: stereo gives left/right, and a lower pitch marks screen-down.
Facing or turning the character does not rotate them. No audio assets or new
runtime dependencies are needed. This page also holds the [attack reach ping and the monster plate](#attack-reach-and-the-monster-plate) and the
[crosshair beep](#crosshair-beep).

| Target | Sound | Selection |
|---|---|---|
| Friendly NPC or another player | Light wooden tap | Nearest visible NPC or player; optional, off by default |
| Boss or elite | Deep resonant metallic swoop | Highest enemy priority |
| Resurrecting shaman (Fallen and fetish shamans, the Greater Mummy family, the Sarcophagus that spawns mummies, the Flesh Spawner's family that bears its young until killed — monstats AI `VileMother`, a tester, 2026-11-10; the [standing spawners](#nests-and-huts-are-raisers-2026-11-13); champions and uniques too, bosses keep theirs) | Mid-register resonant swoop | Next enemy priority |
| Ordinary ranged enemy | Brighter resonant swoop | Third enemy priority; optional |
| Any other enemy | Short rough growl | The nearest few, in the voices left; optional |

There are at most `max_voices` (default 6, 1-8) enemy streams plus the NPC. Each priority class has one
representative, so a crowd of archers makes one stream, not one per archer.
The streams the priority classes leave go to the nearest ordinary enemies in
sight, each heard on its own: a pack of Fallen sounds as its nearest
members, so its spread is audible. Each rank (nearest, second, ...) keeps its
own cadence, so the nearest changing does not burst. An ordinary ranged enemy
whose own cue is disabled growls instead. A special ranged enemy keeps the important-enemy sound even when
ordinary ranged cues are disabled. Selection uses native traits, not translated
names; classification evidence is in [entity units](entity-units-re.md).

The growl (2026-10-02, after the user and a friend asked for Diablo 1-style
monster sounds, so a ranged player stops shooting blind) follows
[mojsior/diablo-access](https://github.com/mojsior/diablo-access), the mod the
friend meant: one shared monster sound, the three nearest emitters, faster when
closer (100-1000 ms over 12 tiles; `Source/utils/proximity_audio.cpp`). That mod
shares its three emitters with items and doors and lowers volume with distance;
here items keep their own loops and distance stays in the tempo. It is a 90 ms band-limited
buzz falling from 175 to 125 Hz whose loudness flutters at 36 Hz: rougher and
lower than every swoop, and tonal, not noise. The same
service plays the attack reach ping; see [attack reach](#attack-reach-and-the-monster-plate).

Only loaded, living entities on screen are eligible (`on_screen = true`), using
`CombatTarget::OnScreen` (the extent the Tab key uses) widened by 3 subtiles for
ranged enemies, so archers and casters sound as they appear; `on_screen = false`
restores the `range` circle (15 subtiles). Both use a terrain line-of-sight check. This has the same limitation as the
entity scan: walk-blocking fences may hide a target. An ordinary target in
another room behind a wall does not get a cue. These are direct bearings, not
routes around obstacles.

Pulse intervals shorten continuously from 600 ms at the screen's far corner (or the range edge) to 150 ms
at contact. The scheduler leaves 100 ms between starts, with an 84 ms NPC tap
or 90 ms enemy swoop. Due targets take turns, so the nearest boss cannot starve
the shaman or NPC. The 100 ms snapshot cadence gives one isolated target about
one pulse every 200 ms nearby or 500 ms at the range edge. Three nearby classes
each sound about every 300 ms, alternating. These are sound-design defaults,
not game constants.
Changing the nearest representative keeps that class's cadence to prevent
rapid alternating cues; the next pulse uses the newly selected target's position.

The user found the first enemy whoosh too similar to a noise breath the radar of that time had
and requested much faster NPC/enemy repetition. The latest design uses a voiced,
low descending resonance with inharmonic phase modulation and only a little air
texture, instead of a noise-dominated swell. Enemy classes keep different sweep
ranges, and rear placement lowers them. NPCs retain the quickly damped wooden
tap. Nominal waits are roughly one third of the previous 450–1450 ms, and the
shorter spacing also accelerates mixed groups.

Dialogue, menu/focus gating, lifecycle changes, unavailable audio and failed
native reads silence playback and clear timing. Dead/unloaded targets disappear
from the next snapshot. The worker keeps only one pending pulse and cancels
current output on suspension; there is no queue of stale targets.

## Controls

The Ctrl+S list switches the cues, all of them or kind by kind, independently of NPC
speech (`Ctrl+N`). `access-entity-cues status` reports them, and the same command takes
the attack modes of [attack reach](#attack-reach-and-the-monster-plate).
Status and toggle feedback are localized in all 13 game languages.

The tap for townsfolk and other players is off by default since 2026-12-27: it ticked every 200 ms beside
Warriv, and the owner wants ambient sound for enemies, loot and the like. The settings list
(`entity-cues-npcs`), `npc-on` and `townsfolk` below turn it on. The "!" bell doesn't depend on it.

The key was `npcs` until 2026-12-29. The file is written once and never replaced, and every version shipped had
`npcs = true`, so an installed one would have kept the tap on without anybody having asked for it. `npcs` is therefore no
longer followed, and the log says so at start. A choice made in the settings list is saved apart from this file and stands.

Persistent settings in the plugin TOML:

```toml
[entity_cues]
enabled = true
townsfolk = false
enemies = true
ranged = true
ordinary = true
on_screen = true
range = 15
max_voices = 6
pan_strength = 100
pitch_strength = 100
volume = 100
reach = true
crosshair = true
attack = "auto"
melee_reach = 3
ranged_reach = 15
```

Restart after edits. `pan_strength` and `pitch_strength` are percent (0-200, clamped,
100 = the compiled sound) of the stereo spread and the rear pitch drop; the cues are
synthesized live, not samples. `range` is used only with `on_screen = false`;
`ranged_reach` no longer follows it. Volume is 0–100 percent of the deliberately soft synthesized
level. Range is in collision subtiles, greater than
zero and at most 100; the upper bound keeps this a local proximity scan.
Malformed or duplicate recognized keys discard this section and retain defaults.

## Validation

The original feature passed 67/67 CTest suites. The latest distinct-swoop/faster
cadence revision passed **4/4 affected suites** with no
compiler warnings and matching build/installed DLL hashes. New checks compare
the enemy's lower resonant band against a noise breath, require
each cue to fit the faster spacing, and simulate repetition at the service's
100 ms cadence. This measures signal differences, not perceptual acceptance;
listening to the latest revision remains pending.

Automated coverage checks native classification, selection priorities, dead and
friendly exclusions, occlusion, fixed screen directions, changing distance,
cadence, fairness, lifecycle silence, config parsing, PCM bounds, stereo balance,
front/rear differentiation, gain and invalid inputs.

Live listening remains necessary: approach a town NPC from both sides, then
find a Fallen shaman and a ranged pack outdoors, and compare against an elite.
Move closer/farther, kill the enemy, open dialogue/pause, and change areas.
Confirm cue loudness and identity alongside the game's combat audio.
`[entity-cues]` logs selection and suspension; `[entity-audio]` logs device state.

## Enemy classes by layer (2026-10-13)

A tester: elite, boss, shaman and archer cues were the same swoop at different
pitches, and pitch already says up or down, so a boss above sounded like an
ordinary enemy below. Now every enemy growls in the same register and its class
adds a layer, at about half the growl's level and swelling with it:
champion/unique/minion a bright buzz chattering at 62 Hz, act boss or super
unique a metallic ring (a struck bar's partials), raiser of the dead a wailing
tone with vibrato, ordinary ranged a thin whistle. Elite and boss are now two
sounds (`Cue::boss`, from `EnemyTraits::boss`). `enemy-class-sounds` (Ctrl+S,
on, the user's choice) brings back the swoops. The pan and pitch strengths go up
to 400 percent; the pitch never drops below a quarter. The NPC "!" bell is in
[NPC proximity](npc-proximity.md). Not yet heard by the user: the glossary
plays each one.

### Elite layer louder and higher (2026-10-13)

Tester: the champion buzz was too soft or low against six growls (the archer's 1.65 kHz whistle was fine).
Fundamental 300 -> 750 Hz (ratio 5 over the 150 Hz layer base), six harmonics at 1/h with spread phases
(1.3 rad per harmonic squared, which keeps the crest at 0.41 of full scale for the 14000 peak test),
level 0.15 -> 0.28; layer RMS 0.035 -> 0.064 (1.8x, now equal to the growl's), spectral centroid
880 -> 1830 Hz, still tonal and chattering at 62 Hz, never noise. The ping test now asks for twice,
not four times, the elite's zero-crossing rate (a buzz this bright crosses zero more often); the
growl still sits four times below. Static modelling only (numpy replica of the synth); listen in the glossary.

## Critters are no enemies (2026-10-25)

After Duriel died a tester still heard growls: the larvae crawling in his lair. They are
`larva` (monstats.txt 283), one of Duriel's Lair's critters (Levels.txt `cmon1-4`: rat, bat,
scorpion, larva), killable and named, with a hostile `Align`, so the reader took them for enemies;
the other critters are friendly, unkillable or unnamed. Every class a level lists as a critter is
now left out of the scan (`Generated::CritterMonster`, generated with the level flags by
`tools/gen_level_flags.py`): chicken, rat, bat, bug, scorpion, larva, snake, parrot, minispider,
bunny. Cows and camels are not
critters, but are left out too, since they can't be talked to (below).

**Placed critters (2026-11-02).** bfbeast: the maggots of Tal Rasha's chamber were listed as NPCs.
They are monstats `maggot` (*hcIdx 227: AI `Idle`, Align 1, killable, named "Maggot"), placed by the
level's layout rather than named in any level's `cmon1-4`, so the critter list missed them.
`tools/gen_level_flags.py` now adds `PLACED_CRITTERS` to it. Not every `Idle` monster is scenery:
Act V's barricade doors and walls, which must be broken, share that AI, so no rule on AI alone.

## Catapults sound as archers; the battlefield's barbarians (2026-10-27)

A tester in Act V: the catapults (monstats `catapult1`-`4`, *hcIdx 497-500, AI `Catapult`, MissA1
`catapultchargedball`) are enemies that shoot from afar, but their `rangedtype` column is empty, so
the ranged flag (`MonStats+0x3F` bit 4) was never set and they had the plain enemy cue. They are now
ranged by class (`CatapultClasses` in `native_entities_monsters.cpp`), as the shamans are. Their spotters
(516-519) are not killable and stay out.

## Who counts as townsfolk (2026-12-27)

Only a monster that a click talks to: the `interact` bit of its MonStats row (`EntityLayout::Talks`),
which is what the game's own click core asks (`0x102951`, [the click](keyboard-actions.md#interaction-reach)).
The camp's cow was on the townsfolk key and F on it ended in "Refused, Cow". Whatever is neither
hostile nor talked to is left out of the scan altogether: cows, camels, and Act V's allied fighters
(`act5barb1`/`2`, 522-523). That those rows have the bit clear is inferred from how the game treats
them. Rows without a name of their own, the animals among them, are left out on that count anyway.

## Nests and huts are raisers (2026-11-13)

A tester: the Foul Crow Nests "do not emit sounds at all". Nothing drops them: monstats rows
`crownest1`-`4` (*hcIdx 206-209, AI `FoulCrowNest`) are named, hostile and killable, the same kind
of row as the Sarcophagus (both cast the skill `Nest`), so they had the plain growl of the crows
they spawn and could not be told from them. Their MonStats2 rows (SizeX 3, `inert`, no `objCol`)
stamp MONSTER bits alone (D2MOO `PATH_AllocDynamicPath`), which the terrain layer strips, so their
own footprint does not hide them from the sight ray. Read from the tables, not heard live.

Every standing spawner now has the raiser's sound (`ShamanClasses` in `native_entities_monsters.cpp`), by
its AI row: `FoulCrowNest` (206-209), `MosquitoNest` (334-337, rows the game leaves disabled),
`MinionSpawner` (484-491, 710) and `GenericSpawner` (528, the Evil hut), Act V's huts. Left as they
were: the sand maggots, which fight and lay eggs on the side, and the Den's `evilhole` rows, unnamed
helper units the reader never lists.

## The player's own corpse tolls (2026-11-28)

A tester, recovering a body in Diablo's arena: aiming at the corpse for pickup takes too long under
attack. The player's own corpse now sounds a low bell struck twice, falling a fourth (G4, D4;
`Sound::OwnCorpse`), panned toward it like every cue and lower when behind. It repeats every
1500 ms from about a screen away (`OwnCorpseFarDistance`, twice the scan range) down to every 400 ms
within reaching distance (`OwnCorpseNearDistance`), toward the nearest own corpse loaded
(`EntityCues::OwnCorpseTracker`). It is the corpse's inventory owner link that says it is the
player's (`Entity::ownCorpse`, set in `ReadPlayerCorpse`), never the localized name; other
players' corpses stay silent. It plays first in the poll, so one toll takes the slot of one other
cue at most. The death screen (`YouDiedModal`) and every menu suspend it as they suspend all cues.

Ctrl+S `own-corpse-cue` (on), in the Enemies group. Unit-tested (`entity-cues-tests`,
`entity-cue-audio-tests`); not heard live.

## Attack reach and the monster plate

Two answers to one report (2026-10-02): the plate's names were spoken over and
over, for monsters the player could not even hit, and a ranged player wasted
arrows shooting blind. A suggestion completed it: Diablo 1's monsters
announce themselves, and a sound when the target is in reach would do the rest.

- Every enemy now has a presence cue: the three nearest ordinary enemies growl,
  each on its own, as in Diablo 1's diablo-access (above).
- A **reach ping** says when an enemy in sight comes within reach of the
  player's attacks. Since 2026-10-22 it is melee contact for every attack, by the
  game's own rule (below).
- The **monster plate** names a monster only within that reach, and never
  repeats a name the auto-target keeps trading.

### How far the attacks reach

`AttackReach::Classify` (`src/attack_reach.cpp`) decides melee or ranged from
the strongest evidence first:

1. a bow or crossbow in the active hands (ItemTypes.txt children of `miss`);
2. a bound skill whose skills.txt `Range` is `rng`;
3. a bound skill whose `Range` is `h2h`;
4. a bound skill with `Range` `none` that carries its own damage (`EType`,
   `EMin` or `MinDam` set): Fire Bolt, Bone Spear, Blizzard, Blessed Hammer;
5. otherwise melee (only `both` skills such as Attack, with a melee weapon).

"Bound" means both controller bars of the current weapon set
(`NativeSkillBar::BoundSkills`, the same getter the LT bar reader uses). Ranged
reaches `ranged_reach` (default: the entity cue range, 15 subtiles, so a shot
reaches every enemy the cues play). Melee reaches `melee_reach` (3 subtiles, a
monster at contact) plus the weapon's `rangeadder`. Both are sound-design
defaults, not game constants: the game decides contact from unit sizes this
mod does not read. `attack = "melee"|"ranged"` or the `attack-melee` /
`attack-ranged` commands fix the style when the rule guesses wrong.

This style and these distances now serve only the monster plate below. The
ping uses the game's own melee rule, and a ranged cast has no distance check in
the game ([controller targeting](controller-targeting.md)).

Known misreads, each fixable with the fixed mode: a whirlwind barbarian with War
Cry bound reads ranged (War Cry carries damage); a paladin with Zeal and Holy
Bolt reads ranged.

Keyboard play has no controller bars bound. `NativeAttack` then classifies the
two selected hand skills with the keyboard's own attack table
(`Generated::SkillAttackFor`, `tools/gen_skill_attacks.py`).

#### Game columns

Found by exhaustive correlation of every byte offset against every row of the
extracted tables in `game-data/global/excel/` (2026-10-02). Each offset is the
only one that fits; the in-memory rows share the `.bin` layout (the skill
description index at `+0x23C` and the item code at `+0x80` were already read
live at the same offsets).

| Table (stride) | Column | Offset | Width | Rows confirming |
|---|---|---|---|---|
| skills (0x2EC) | `Range`: none 0, h2h 1, rng 2, both 3, blank 0xFF | +0x34 | u8 | 429/429 |
| skills | `MinDam` | +0x250 | i32 | 429/429 |
| skills | `EType` (ElemTypes.txt row, 0 none) | +0x284 | i32 | 429/429 |
| skills | `EMin` | +0x288 | i32 | 429/429 |
| weapons (0x1C0) | `rangeadder` | +0x115 | u8 | 306/306 |

Missile columns were rejected as an attack test: Charged Bolt, Nova and Blizzard
keep their missile in `srvmissilea`, and Battle Orders has one too.

### The reach ping

The tester, 2026-10-22: the ping fired from mid-screen for a Warlock, whose
demons do the fighting, and for a Sorceress, whose spells reach past the screen.
For a ranged attack, "reach" was the 15-subtile sound-design default, not the
spell's. The game puts no distance on a ranged cast; the auto-target's own limit
is 20-22 subtiles ([controller targeting](controller-targeting.md)). So the ping
is now **melee contact for every attack**: an enemy the player could strike in
melee from where both stand.

The rule is the game's (`0x348650`, `AttackReach::InMeleeRange` in `src/melee_rule.h`): the distance
between the two footprints (`UnitDistance`, half-subtiles from the game's table)
is at most the player's melee range plus one. Melee range is the weapon's
`rangeadder`, plus two for a Warlock (`MeleeRange`; the class from
`NativeEntities::LastPlayerClass`). Bare-handed, a Fallen is in contact three
subtiles straight or two diagonally. Two inputs are not the game's:

- Every monster counts as size 2, as the Fallen, their shamans and zombies are:
  MonStats2 `SizeX` is not read. A size-3 monster is struck half a subtile
  sooner than the ping says, a size-1 one half a subtile later.
- A line of sight over the terrain stands in for the game's collision test (mask 0x804).

`AttackReach::Tracker` pings for the nearest enemy in contact when none was,
then stays quiet until every enemy is beyond the range plus `release` (2
half-subtiles, sound design), so one pacing at the edge does not ping on every
step. A menu or a level change resets it: closing a menu with an enemy still in
contact pings again. The ping is a 96 ms rising two-note sine (1320 then
1760 Hz), far above every other cue, placed and pitched like them. A pending ping
is never replaced by a presence pulse. Log: `[attack-reach] style=… reach=…
melee=… class=…` on every change, and `[attack-reach] in contact id=…
distance=… game=… melee=…` per ping.

Not yet: how many enemies are in contact. The tester asked for it (2026-10-22);
the burst that would say it is a sound design still to be settled.

### The blow of the fighting keys

A melee blow of F or a skill key is sent by the same rule since 2026-12-29 (`CombatTarget::Decide`, the rule itself in
`src/melee_rule.h`): a weapon with a `rangeadder`, and a Warlock's two more, strike from farther off than the 3 subtiles that
counted for all before. `CombatService` looks at the weapon once a second (`NativeAttack::ReadLoadout`).

- Every offset within 3 subtiles is in reach with a bare hand too, so nothing struck at before is now walked up to.
- The walk up still aims at 3 subtiles, and is over as soon as the rule holds.
- Farther than 3 subtiles off, only an enemy in sight is struck, since the game's collision test is not read.
- Until the hands have been read once, 3 subtiles count, as before. Later the last reading stays.
- Log: `[keyboard] fight: melee range 2`, each time it changes.

### The monster plate

The game's controller auto-target hops between a pack's monsters several times
a second. The 2026-09-29 log shows the plate trading *Trinchante* and *Chamán
trinchante* every 160 ms to 1.1 s for ten seconds, each one interrupting the
last, with the shaman fifteen subtiles away.

`MonsterNames::Gate` (`src/monster_names.cpp`), polled by the interaction
reader for the `HUDMonsterHealth` plate and for world labels naming an enemy:

- With a melee attack, a monster beyond reach is not named. Bosses and elites
  are named from first sight. A label no unit carries, or an unknown reach, drops
  only this rule. A ranged attack drops it too
  (`EntityCueService::NamingReach`). The game's auto-target already picks what a
  shot can hit, and `ranged_reach` is a sound-design default, not the spell's
  range. Live 2026-10-02: a sorceress killing with Glacial Spike from 20–23
  subtiles heard 5 names, 11 held back as out of reach.
- A name is said once, and again when nobody on screen has borne it any more and
  another comes (`Gate::Look`), so a pack's names stay quiet for as long as the
  trading goes on. Where the world can't tell who bears it, it is said again once
  the plate has been empty. Only an uninterrupted display, poll after
  poll, counts as the one already admitted.
- An admitted name is spoken at once, without the reader's second look. The gate
  marks a name heard when it admits it, and the auto-target hops faster than the
  reader could settle (80 ms then). Live 2026-10-02: a Fallen joined a rat on the plate for under 80 ms, the
  target hopped back, and the Fallen was never named.
- Monster names never interrupt.
- The plate's affix line (`• Invoca trinchantes`) is spoken after a comma. Its
  stray digits were the font command's index character, which `UiText::Clean`
  now drops with the command ([native tooltips](native-tooltips.md)).

The bearer's distance comes from `TargetSight::Find`, the nearest unit in sight
that carries the label's name ([target sight](target-sight.md)).

The gate governs only the HUD plate. The scanner and the keyboard's target keys
still say a monster's rank, nature, enchantments and immunities after its name
(`MonsterPlate`, `EntityModel::SpokenName`).

### Reach and plate settings

`access-entity-cues attack-auto|attack-melee|attack-ranged`;
`status` ends with the reach ("Alcance a distancia, 15 pasos, automático"), and
an attack mode command says the new reach. The Ctrl+S settings list holds
`enemy-growls` and `attack-reach`.
`d2r-access.toml` `[entity_cues]`: `reach`, and for the plate `attack`, `melee_reach`, `ranged_reach`.
The game's own target has its beep beside it ([crosshair](#crosshair-beep)).

### Reach and plate tests

Automated: `attack-reach` (style rules, reach, the game's melee rule and its
worked cases, sight, the ping's hysteresis),
`monster-names` (the 2026-09-29 trading pattern, flicker, edge, clock),
`interaction-reader` (plate gating end to end), `entity-cue-service` (loadout
cadence, ping before growl, commands), `entity-cue-audio` (the ping's band,
rise, placement). Live listening is pending: approach a pack with a bow and with
a melee weapon, and check the plate stays quiet while the target trades.

### Yards

The game's skills give ranges and radii in yards of two thirds of a subtile: `skilldesc.txt` says
Static Field's and Lower Resist's radius as `ln12*2` over `3` (`desccalca`/`desccalcb`), with
`ln12` in subtiles. The mod's units are subtiles, so 18 yards are 27 units, and 27 steps with
`step-click-interval` 1 (at 5, about 5 steps).

Ctrl+S `distance-yards` (Navigation, on since 2026-12-26) says every distance in yards
(`EntityModel::YardsPerSubtile`), over `distance-steps`. The word is the one the game's skill
text uses in that language (`StrSkill18`, `StrSkill56`): yards in English, Latin American
Spanish, Japanese and Chinese; metres in the others. Tested: `route-legs-tests`.

## Crosshair beep

A tester (2026-10-22): what matters is knowing when the character is targeting something, as a ray
from the front that beeps on an enemy would tell.

A ray of our own would disagree with the game. The pad's auto-target is not a ray: every frame
it scores each enemy in the front half by aim and distance ([controller
targeting](controller-targeting.md)). It writes the winner into the hover entry, the same one
the world target label names ([target sight](target-sight.md#the-games-own-target-2026-10-14)). The beep
follows that entry, so it plays for the enemy a sighted player sees outlined and the next
attack takes.

### How the beep behaves

- `EntityCueService` reads `NativeHover::Read` on its 100 ms poll. When the entry holds a
  monster that is a read enemy in sight, and not the one last beeped for, it plays the beep,
  placed and pitched toward that enemy like every other cue (`Crosshair::Tracker`).
- The pad's target hops between a pack's members several times a second (no stickiness in
  controller mode). A monster beeped for stays quiet until it is dead or off the screen,
  held as the target or back after a hop. A new monster beeps at once, unless it is within 250 ms of
  the last beep; then it waits for a later poll, and beeps then if the target held
  (`Settings::gapMs`, sound design).
- The game aims through walls. Like every automatic cue, the beep requires a line of sight.
- The hover entry holds the best target of every category, so an object or item nearby can
  win it over a monster, while an attack takes the best monster. The beep then stays silent.
- The sound: two flat 24 ms blips, 40 ms apart, at 1175 Hz with odd harmonics
  (`Sound::Sight`). It is unlike the reach ping's two rising sine notes and the pickup's single
  noisy tick. Like the other feedback cues, a presence pulse never replaces a pending one.
- Priority within one poll: corpse rattle, reach ping, crosshair beep, NPC "!", presence pulse.

### Crosshair switch

Ctrl+S `crosshair` (on by default);
`d2r-access.toml` `[entity_cues] crosshair = true`. `status` says it. The glossary plays it
after the melee reach ping, and the tutorial teaches it ([tutorial](tutorial.md#the-crosshair-2026-10-22)).

### Crosshair log lines

- `[crosshair] the game's target is read: type=… id=…`: once per game, the first time the
  hover entry is set. With a pad and no mouse, this line answers the open question of whether
  the controller's auto-target fills the entry.
- `[crosshair] id=… distance=…`: each beep.

### Crosshair tests

Automated: `crosshair` (enemy only, placement, hold, loss, hop gap, the 2026-10-22 trading,
repeat time, reset, walls),
`entity-cue-service` (beep through the service, once per target, switch),
`entity-cue-audio` (length, two equal blips, rear pitch, placement).
Live 2026-10-22 (a barbarian, two hours, pad): the target was read in every game; each beep
fell on the monster the HUD plate named, at the plate's distance; the farthest at 20.8
subtiles, inside the auto-target's limit. Without the repeat rule it beeped 2077 times, 26 in
ten seconds at peak: in packs the target traded back and forth every third of a second, a beep
each. Replayed over that log, the 3 s rule leaves 1166. Not yet heard with the rule. *Superseded 2026-11-01: testers finished the whole game, Acts I to V, with this in place.*
