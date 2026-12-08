"""Alien Armageddon: the D.E.A.'s shotgun (HUD 21946-21951, pickup 21945).

A wide, heavy gun as the HUD frames show it from above: a central body with a rail, two sight posts and a
silver vent grille, an armoured pod on each side with glowing lights on top (orange on the left pod, blue on
the right), a white muzzle plate across the front, a lower rail with orange slots and an angled fore grip, a
fat ribbed tube with a glowing blue light bar as the rear, a silver end cap, and a pistol grip with a blue
skeleton stock. All original parts (parts/aa_dea_shotgun_*.vox, drawn by parts/src/aa_dea_shotgun.py); AA's
pickup voxel 21945_dea_sg was used as reference only (its fine texture does not survive the downsample to
Voxel Duke density); nothing from Voxel Duke.
"""

AAVOX = '21945_dea_sg'   # AA's own pickup voxel (recipes/aa/_aavox.py); by_hand() without the AA install
from importlib.util import spec_from_file_location as _sffl, module_from_spec as _mfs
from pathlib import Path as _P
_s = _sffl('aa_aavox', _P(__file__).with_name('_aavox.py')); A = _mfs(_s); _s.loader.exec_module(A)



def by_hand(m):
    m.part('aa_dea_shotgun_body')
    m.part('aa_dea_shotgun_rear')
    # lights on the pods' tops and outer faces: orange left (+y), blue right (-y)
    for x in (7, 18, 30, 42):
        m.paint((x, x + 4), (5, 7), (3, 3), 'amber', shade=5)
        m.paint((x + 1, x + 3), (8, 8), (5, 6), 'amber', shade=5)
        m.paint((x, x + 4), (-7, -5), (3, 3), 'lblue', shade=6)
        m.paint((x + 1, x + 3), (-8, -8), (5, 6), 'lblue', shade=6)
    for x in range(9, 48, 6):                                             # orange slots in the lower rail
        m.paint((x, x + 2), (-2, 2), (14, 14), 'amber', shade=4)
    # the blue light bar on the rear tube (top and both sides)
    m.paint((57, 69), (-1, 1), (2, 3), 'lblue', shade=6)
    m.paint((57, 69), (-5, 5), (6, 7), 'lblue', shade=6)
    m.glow_material('amber', 'lblue')
    m.mark('grip', x=(55, 64), y=(-2, 2), z=(13, 22))
    m.mark('trigger', x=(51, 52), z=(16, 17))
    m.mark('muzzle', x=(0, 2), y=(-3, 3), z=(4, 8))
    m.mark('support', x=(16, 24), y=(-2, 2), z=(16, 21))
    m.option(flash_colours=((235, 245, 255), (90, 150, 255)))


def build(m):
    if not A.aavox(m, AAVOX):
        by_hand(m)
