<p align="center">
  <img src="docs/media/mirror-rpg.gif" alt="Looking at Duke in a mirror, then firing the RPG in VR" width="320">
  <img src="docs/media/coop.gif" alt="Playing co-op in VR with another player" width="320">
</p>

<h1 align="center">EDuke VR</h1>

Duke Nukem 3D, along with Ion Fury and other TCs in VR, built on [EDuke32](https://www.eduke32.com/). This port focuses on multiplayer
and mod compatibility.

**Version 1.0: stable and tested, with a complete set of 3D models included **

You need your own copy of Duke Nukem 3D (for example the 20th Anniversary World Tour on Steam). No
game data is included.

**[Download the latest release](../../releases)**

## Features

- Hold and aim weapons with your hands, aim with both hands, throw pipebombs and kick with the
  mighty foot.
- A complete set of 3D voxel weapons and hands included ("Voxel (original)", made for this port):
  Duke Nukem 3D, its expansions, Alien Armageddon, Demon Throne, A.W.O.L. and AMC Squad (James and Zaxtor).
  Weapons animate with the game, have real iron sights and eject their shell casings.
- Any weapon still without a model is held as a solid object made from its pickup picture ("fat
  sprites"), so every gun is something you hold, never a flat card.
- Ion Fury's weapon models are built on your computer from your own copy of Ion Fury the first time
  you start it (none of its art is in the download).
- Swing melee (kick, knife, swords and hammers by swinging your hand), throw grenades and knives by
  hand, akimbo guns with one gun in each hand, Ion Fury's revolver fanning by sweeping your off hand
  over the hammer, and automatic aim-down-sights when you raise a gun to your eye.
- Co-op and DukeMatch with voice chat. VR and desktop players can play together.
- Weapon and gadget wheels, and a wrist HUD.
- Optional: Duke's full 3D body, hands and weapons made from Voxel Duke (see below).
- Snap or smooth turning and room-scale movement.
- Supports most EDuke32 mods, including Alien Armageddon, Ion Fury,
  Demon Throne, AMC Squad and A.W.O.L.
- Windows, Linux and Steam Frame.

## Installation

1. Download the archive for your system from [Releases](../../releases) and extract it.
2. Put `DUKE3D.GRP` in `data/grp/`, or let the game find your installed copy.
3. Start your VR runtime and run `play.bat vr` on Windows or `./play.sh vr` on Linux. Use
   `desktop` instead of `vr` to play without a headset.

To join a server, choose **Join Server** in the main menu, where you can also set your name (it
remembers the last server, so rejoining is one click), or run `join.bat HOST` or `./join.sh HOST`. To update, run `./update.sh`, or on
Windows right-click `update.ps1` > **Run with PowerShell**. Your settings, saves and model sets are
kept.

## Full body with Voxel Duke (optional)

The included voxel set has weapons, hands and the mighty foot but no Duke body (other players and
mirrors show Duke's sprites). For a full 3D Duke body, Duke's body, hands and weapons can be made on
your computer from
[Voxel Duke Nukem 3D](https://www.moddb.com/mods/voxel-duke-nukem-3d/addons/voxel-duke-3d), which is
not included. Download `voxel_duke3d.zip` and put it next to `play.sh`/`play.bat` (or leave it in
Downloads). The next time you start the game it builds them once, which takes about half an hour,
and the game world becomes voxels too. It needs [Python 3](https://www.python.org/downloads/) with
numpy, scipy and Pillow (`pip install numpy scipy pillow`). Without it you play with the included
voxel set. Either set can be picked in **Options > VR Setup > Models**.

## Other EDuke32 games

Ion Fury and Demon Throne also play in VR, with their own HUD, menus and weapons. Their HUD goes
on your wrists, the weapon wheel shows their weapons, and your shots leave from your hand.

**Easiest: put EDuke VR and your game and mod folders in one folder.** For example, unpack EDuke VR into
`Games/EDuke VR/` and put (or link) `alien_armageddon_566/`, `demon_throne_303/`, `amcsquad_522/`, `awol/`, your
Ion Fury folder and your Duke Nukem 3D folder (with `DUKE3D.GRP` and any add-on GRPs) inside it. In the game, the main menu's
**Mods** entry lists every game and mod it finds there (Duke Nukem 3D and its add-ons, Alien Armageddon, Demon
Throne, AMC Squad, A.W.O.L., Ion Fury, Serious Sam TC, user maps and mods) and switches to the one you pick. From a
terminal, `./play-game.sh` or `play-game.bat` with no arguments shows the same list. Type a number to play. `./play-game.sh 3 desktop` starts game 3 directly, and `--list` only lists them.

You can also run a game from its install folder:

```
./play-game.sh "/path/to/Ion Fury" vr          play-game.bat "C:\Games\Ion Fury" vr
```

AMC Squad (the folder with `AMCSQUAD.GRP` and `AMCART.GRP`, version 5.2.2) works the same way:

```
./play-game.sh "/path/to/AMCSquad-EP5-5.2.2" vr          play-game.bat "C:\Games\AMCSquad-EP5-5.2.2" vr
```

It runs on its own engine build (`eduke32-vr-amc`, `eduke32-vr-amc.exe`), which the script picks
automatically; the other games use the normal one. AMC Squad keeps its saves and progress in its own folder, so that folder must be writable,
as AMC Squad itself requires. Its weapon wheel follows the character and the loadout you bought. AMC's own screens (character select,
terminals, shops) float in front of you: point at them with the controller's laser and pull the trigger to click.

A.W.O.L. v1.3 (the folder with `awol.grp`) also runs this way, on the normal engine build. Its extra options
(ADS mode, subtitles, text speed, particles, weather, 3D models) are in Options > Game Setup.
In VR its right stick click reloads, the left trigger aims down sights and the right grip sprints.

Serious Sam: The Build Engine Encounter (Bruno Lombard's total conversion, its `SERIOUSTC` folder with your Duke 3D
Atomic `DUKE3D.GRP` copied into it, as its setup says) also runs this way. EDuke VR ships none of its files.
In VR its weapons are its own 2D art held in your hand (it has no 3D weapon models), the two Schofields are one per
hand, left X/Y open/close NETRICSA (laser up/down steps through it, trigger chooses) and the right stick click is the
TC's own sniper zoom / flashlight key (its zoom only hides the rifle in VR).

Use `desktop` instead of `vr` to play on a normal screen.

## Co-op

Everyone in a multiplayer game, including the server, needs the same version of EDuke VR. Co-op has
no friendly fire, shared keycards and name tags over other players by default. Turn friendly fire
on with `mp_friendlyfire 1` on the server.

## VR controls

| Input | Action |
| --- | --- |
| Left stick | Move |
| Right stick | Snap or smooth turn; flick down to kick |
| Right trigger | Fire; point and select in menus |
| Left trigger | Kick |
| Left grip | Use (doors, switches, buttons) |
| Right A / B | Jump / crouch (or duck for real) |
| Left X / Y | Previous / next weapon |
| Hold right stick click | Weapon wheel |
| Hold left stick click | Gadget wheel |
| Tap left stick click | Map on your left wrist |
| Right grip | Walk |
| Menu button | Menu |

On Index controllers, rest your thumb on a trackpad for the wheels (a quick touch of the left
one toggles the wrist map), and squeeze the grip to use things. VR options are under
**Options > VR Setup**, including **HUD: On wrists / In front** to show the whole HUD in front of
you instead of on your wrists. Everything else, including other controllers, multiplayer servers and model
sets, is in [docs/vr/PLAYING.md](docs/vr/PLAYING.md).

## Building from source

See [docs/BUILDING.md](docs/BUILDING.md).

## License

EDuke VR is a modified version of EDuke32 and uses the same licenses: the
[GNU GPL v2](package/common/gpl-2.0.txt), and Ken Silverman's
[BUILD engine license](package/common/buildlic.txt) for `source/build`, which allows non-commercial
use only, so EDuke VR may not be sold. Bundled libraries keep their own licenses, listed in each
release's `licenses/THIRD-PARTY.txt`.

Duke Nukem 3D is a trademark of Gearbox Software. This is a community project, not affiliated with
Gearbox, 3D Realms or Voidpoint.

## Credits

EDuke32 by Richard "TerminX" Gobeille, Evan "Hendricks266" Ramos and the Voidpoint team. The Build
engine by Ken Silverman. Duke Nukem 3D by 3D Realms. JFDuke3D by Jonathon Fowler.
