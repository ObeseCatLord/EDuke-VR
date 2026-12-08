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
RELEASE = True      # done (2026-12-08): grip, HUD-tile frames, casing, handle checked in the model viewer (ledger)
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
    # AA's own pickup voxel (123 x 31 x 40): the blue pistol grip behind its curved guard (x 70-80, z 28-38), the
    # fore-body ahead of it where the off hand cradles it.
    # HUD (weapons_hud.CON draw_dea_weapons, SHOTGUN_WEAPON): 21946 idle, 21947 / 21948 shot, 21949-21954 the reload
    # with the gun turned on its side while shells go into its side racks: the gun turns, nothing on it moves, so
    # every tile is `rest`. Casing from the right of the receiver.
    if not A.aavox(m, AAVOX,
                   marks=dict(grip=dict(x=(70, 80), y=(-5, 5), z=(28, 38)), trigger=dict(x=(64, 67), z=(27, 31)),
                              support=dict(x=(22, 46), y=(-6, 6), z=(24, 29)), muzzle=dict(x=(0, 2), z=(4, 22)),
                              casing=dict(x=(60, 70), y=(-16, -15), z=(6, 12))),
                   grip_axis=(0.2, 1.0), support_hold=dict(kind='cradle'), hud=[(21946, 21954)]):
        by_hand(m)
