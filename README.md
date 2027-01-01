# d2r-access

A [D2RLoader](https://d2rloader.net) plugin that makes Diablo II: Resurrected playable with a screen reader. You choose
a target from what the mod names around you, then act on it, the way a mouse player clicks on things. Menus, items,
skills and conversations are spoken, and sounds mark the enemies and loot near you.

It is made for a blind player who uses NVDA, plays the game in English, hears with one ear, and plays with sighted
friends over D2RLoader's TCP/IP mode. Others are welcome to it, and it speaks all thirteen of the game's languages. The
loader runs the game offline, so there is
[no Battle.net, no Ladder and no online character](docs/battle-net-and-ladder.md).

This is an independent fork of [Ali Bueno's d2r-access](https://github.com/Ali-Bueno/d2r-access), whose work it is built
on. It goes its own way, so please don't report its problems there.

- [The player's guide](GUIDE.md): how to play, and the keys to start with.
- [Every key](docs/keyboard-keys.md).
- [Status](STATUS.md): where things stand. [Jobs](docs/jobs.md): what is next. [Bugs](docs/live-bugs.md).

## Install

There is no release and nothing to download yet. You build the mod yourself, on the PC you play on.

You need:

- Diablo II: Resurrected on 64-bit Windows. We run it on 3.4.95041 from Steam, and have not tried a Battle.net copy.
- [D2RLoader](https://d2rloader.net), installed into the game folder first. We run 1.4.1-beta.
- NVDA, running before the game starts. Speech goes through [PRISM](https://github.com/ethindp/prism), which can use
  other screen readers and the Windows voice too; we have run only NVDA.
- Visual Studio 2022 or newer, or its Build Tools, with the C++ desktop workload and its CMake tools.
- FFmpeg on `PATH`. Only the build uses it.

Linux with Proton is not supported.

With the game closed, in PowerShell:

```powershell
git clone --recurse-submodules https://github.com/ATGillespie25/d2r-access.git
cd d2r-access
.\build.ps1
```

`build.ps1` finds the game in Steam's libraries, builds, and copies the plugin, PRISM and the starter `D2RAccess.exe`
into the game folder. `-GameDir <folder>` names the game folder yourself; an empty folder will do if you only want to
see what is built. To update, pull and build again. Your settings and explored maps are kept.

Start the game with `D2RAccess.exe` in the game folder. It also renews the offline licence in time
([what the starter does](docs/launcher.md)). When the mod runs, it says "Diablo 2 accessibility loaded", then
"development build".

The mod speaks the game's text language. D2RLoader starts the game in English unless `text_locale` in
`d2rloader\config\d2rloader.toml` says otherwise, for example `"esES"`.

## What works

- **Tried in the live game:** the target keys, walking and exploring as far as the Cold Plains, fighting with the skill
  keys, using and picking up things, levelling, death and the corpse, character creation, chat, dropping, selling and
  menus. An assistant played this, up to level 4, and judged it from the log. No player has listened to it yet.
- **Carried over from the original, not checked by us:** quests, trade, the controller and everything over TCP/IP.
- **Controller:** it can step through the scanner, but can't act on what the scanner chose. This fork is played with the
  keyboard.
- **Hearing with one ear:** directions are spoken, but the sounds still tell left from right by stereo alone.
- **After a game patch,** some of the mod may be off until it is updated. It says so at the title screen, for example
  "Mod: off, walking, fighting".

Comma says more about what you chose, and held with a skill key what that skill does ([the guide](GUIDE.md)). The owner has not
played it. The number keys still drink from the belt while comma is held.

What is likely to need more work, and only a player can judge, is listed in [live checks](docs/live-checks.md).

The main menu, the dialogs, the inventory's screens and the skill tree go
[in a set order](docs/keyboard-play.md#menus-in-a-set-order): Up and Down through a list, Tab to the next list. In the
skill tree a point takes two presses. The bag and the skill tree have been tried by scripts, not by a player. The other menus
still go by where things are drawn.

## Off by default

These are switches in the mod's settings list, which Ctrl+S opens:

- names of places and the ways out of each room, said as you walk
- names of items on the ground as you come near them
- the tap that marks the nearest townsperson or player
- the main menu's news and links, read as the menu opens
- an item's full description without asking for it
- the text of conversations that the game speaks aloud
- walking over ground nobody has explored yet
- hiding from the scanner what can't be reached
- the end of poison, chill and curses
- the loot filter, and the sounds of doors you have opened

## Reporting a problem

The fork's issue tracker is not open yet. If you are in touch with us, send what you were doing and
`d2rloader\logs\d2r-access.log`. Copy the log before you start the game again, because each start overwrites it. If the
game closed by itself, add what is in `d2rloader\crashes`.

## Working on it

`.\test.ps1` runs the tests of what `build.ps1` built. [Building and testing](docs/testing.md) has the details, the
[architecture](docs/architecture.md) says how the mod is put together, and [CLAUDE.md](CLAUDE.md) holds the rules.

### Console commands

Ctrl+grave opens the loader's developer console in the game, if `enable_console` is on in
`d2rloader\config\d2rloader.toml`. Most answers go to the log.

- `access-actions run|plain <dx> <dy>`: walk to a spot that many subtiles away. Also `cast <1 to 8>`, `explore`,
  `retreat`, `toward`, `away`, `stop`, `halt`, `status`, and `log on|off` for the game's own commands.
- `access-automap status|dump|watch`
- `access-boss-life status`
- `access-bytes on|off|once|again`: the bytes of the widget in focus.
- `access-dump-code text|image`: the game's code as it is in memory, written to a file. Never commit or share it.
- `access-entity-cues status|attack-auto|attack-melee|attack-ranged`
- `access-itemlog on|off`: each item tooltip in the log.
- `access-items status|chests-dump`
- `access-movement on|off|status`: the guard against sliding along walls.
- `access-navigation exploration|full|status`: what the scanner may list.
- `access-npc status|range <subtiles>`
- `access-places status|where|dump`
- `access-probe <panel>/<child>`: the texts inside a widget.
- `access-quests status`
- `access-rooms status|layout`
- `access-route`: the way to the target, as Ctrl+E says it.
- `access-say <text>`
- `access-skill-grid on|off`
- `access-skill-text <id>|watch|stop|compare|soak <calls>|forget`: the mod's own text of a skill, held against the game's tooltips, in the log.
- `access-terrain`: the area overview, as Ctrl+O says it.
- `access-text on|off|repeat|dump`: the reading of the game's texts.
- `access-trace on|off`: every message of the game's interface in the log.
- `access-vitals status|report`

## Licence

The code is under the [MIT licence](LICENSE). PRISM is under MPL-2.0. Its licence and those of the libraries in it are in
[third_party/prism/LICENSES](third_party/prism/LICENSES). Diablo II: Resurrected is a trademark of Blizzard
Entertainment. This project is not affiliated with or endorsed by Blizzard.
