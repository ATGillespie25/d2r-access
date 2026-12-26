# Skill targeting and attacking in place

Ported by hand from bladestorm360's 97cb7c4 (2026-11-01); not tested live.

- **Enemy required or not.** `SkillRequiresEnemy` (generated from `skills.txt`
  `TargetableOnly`, minus pet/ally/corpse/item targets and the ground-targetable
  start functions 31/38/41: Charge, Whirlwind, Leap Attack) is separate from
  attack/reach. Active self states (an armour that also strikes back) are not
  attacks: Chilling Armor, Thunder Storm, Blade Shield, Blaze, Armageddon.
  `tools/gen_skill_attacks.py` makes `src/generated/skill_attacks.h`.
- **A non-attack** (a buff, Werebear) is cast once at the player's cell
  (`NativeActions::SkillHere`): no scan, no target, no "No enemies". The game decides
  town, mana and form. A non-attack that needs an enemy (Blood Oath) is cast at the
  one an attack would take ([current target](current-target.md#which-enemy-an-attack-means)), else says "No enemies".
- **An attack with no enemy** says "No enemies" and is not cast. Until 2026-12-26 one that needs no target was cast at the
  player's feet; that is now Shift with a [skill key](skill-hotkeys.md#where-a-cast-goes). An unreadable skill is
  fought with as the plain Attack.
- **In place** (Shift with a skill key, Shift+F): `SkillCast::OnUnit` picks the game's
  stand-still unit command (0x07, 0x0E; Charge and Whirlwind 0x0A, 0x11); it
  beats chase and retreat.
