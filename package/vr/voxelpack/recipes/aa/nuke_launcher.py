"""Alien Armageddon nuke launcher (HUD 10353-10358, pickup 10357; AA voxel 10357_atomic_launcher as the
measure).

A fat camouflaged olive tube with a dark open muzzle collar (the warhead's yellow nose down the bore) and a
pale rear cap; the big steel scope of the HUD frames on the top left, on its square bolted bracket, with the
green lens facing the player; the yellow radiation disc and the grey plate on the left side, a row of red
lights on both sides (the bright one lit), and the lower receiver with an upright front grip and the raked
trigger grip. All original parts (parts/nuke_launcher_*.vox, drawn by parts/src/nuke_launcher.py); nothing
pasted from AA's voxel or Voxel Duke.
"""

AAVOX = '10357_atomic_launcher'   # AA's own pickup voxel (recipes/aa/_aavox.py); by_hand() without the AA install
RELEASE = True      # done (2026-12-08): grip, HUD-tile frames, casing, handle checked in the model viewer (ledger)
from importlib.util import spec_from_file_location as _sffl, module_from_spec as _mfs
from pathlib import Path as _P
_s = _sffl('aa_aavox', _P(__file__).with_name('_aavox.py')); A = _mfs(_s); _s.loader.exec_module(A)



def by_hand(m):
    m.part('nuke_launcher_tube')
    m.part('nuke_launcher_marks')
    m.part('nuke_launcher_scope')
    m.part('nuke_launcher_lower')
    m.glow_material('led_red', 'led_green')
    m.mark('grip', x=(44, 52), y=(-2, 2), z=(20, 27))
    m.mark('trigger', x=(40, 41), z=(20, 22))
    m.mark('muzzle', x=(0, 2), z=(2, 14))
    m.mark('support', x=(29, 34), z=(20, 27))
    m.option(flash_colours=((255, 240, 160), (255, 110, 20)))


def build(m):
    # AA's own pickup voxel (161 x 36 x 57): the raked pistol grip under the rear half (x 82-96, z 32-54) behind its
    # trigger, the flat plate ahead of it where the off hand cradles the tube; the automatic choice took both.
    # HUD (weapons_hud.CON draw_nuke, 10353-10356): idle and the launch flames; nothing moves (`rest`). No casing.
    if not A.aavox(m, AAVOX,
                   marks=dict(grip=dict(x=(84, 98), y=(-8, -1), z=(34, 50)), trigger=dict(x=(74, 78), z=(30, 35)),
                              support=dict(x=(40, 62), y=(-8, 8), z=(28, 34)), muzzle=dict(x=(0, 2), z=(5, 30))),
                   grip_axis=(0.45, 1.0), support_hold=dict(kind='cradle'), hud=[(10353, 10356)]):
        by_hand(m)
