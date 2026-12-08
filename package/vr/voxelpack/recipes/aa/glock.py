"""Alien Armageddon: the Glock machine pistol (family glock; HUD 8177-8185, pickup 8176).

A black Glock 18 as the HUD shows it from behind: a boxy dark slide with the white U of the rear sight and a
white front dot, the bright barrel hood in the ejection port, rear serrations and the fire selector, a matt
polymer frame with a squared trigger guard, a stippled raked grip and the long magazine standing out of it,
and the wire shoulder stock of the pickup sprite and HUD 8179: a rod from the grip's heel to an open
rectangular frame and a butt pad. The stock is carried on the right (AA's voxel has it on the right too),
set out on a cross bar so that it lies beside the forearm instead of through the wrist.
All original parts (parts/glock_*.vox, drawn by parts/src/glock.py); proportions follow AA's pickup voxel
8176_glock at half its resolution, none of its voxels are used. length_m: the v6 file is the bare pistol
(0.21 m); with the stock the model is 0.36 m long, as the old automatic build had it.
"""

AAVOX = '8176_glock'   # AA's own pickup voxel (recipes/aa/_aavox.py); by_hand() without the AA install
RELEASE = True      # done (2026-12-08): grip, HUD-tile frames, casing, handle checked in the model viewer (ledger)
from importlib.util import spec_from_file_location as _sffl, module_from_spec as _mfs
from pathlib import Path as _P
_s = _sffl('aa_aavox', _P(__file__).with_name('_aavox.py')); A = _mfs(_s); _s.loader.exec_module(A)


# The automatic trace (build_recipes.auto_trace_aa) took the shoulder stock / a magazine for the grip: the
# trigger hand's grip set by hand on the pistol grip, in the traced sprite's pixels
AUTO_MARKS = dict(grip=dict(x=(27, 36), z=(16, 33)), support=None)


def by_hand(m):
    m.part('glock_gun')
    m.part('glock_stock')
    m.mark('grip', x=(18, 33), y=(-2, 2), z=(8, 23))
    m.mark('trigger', x=(14, 15), z=(7, 9))
    m.mark('muzzle', x=(0, 2), z=(1, 4))
    m.option(length_m=0.36)


def _stock_aside(m):
    # AA's voxel has the wire stock on the bore line, where the forearm runs: as HUD 8179 / 8180 show it (the open
    # frame low on the right of the forearm), it is set out 20 voxels (6.8 cm) to the right on a bar from the butt
    A.move(m, (59, 106), (-4, 4), (0, 38), (0, -20, 0))
    A.move(m, (95, 106), (-4, 4), (39, 59), (0, -20, 0))       # the butt pad's lower half
    A.fill_like(m, (57, 60), (-20, -4), (35, 37), src=((62, 65), (-24, -16), (29, 31)))


def build(m):
    # AA's pickup voxel 8176_glock (106 x 9 x 60): slide x 3-53 / z 0-9, raked grip x 37-57 / z 11-40, the long
    # magazine below it (z 41-59), wire stock x 59-105.
    # HUD (weapons_hud.CON draw_glock18 / draw_dual_glock): 8177 idle, 8178 shot, 8179 reload (gun tilted),
    # 8180 reload held (counters 15-24: the magazine is out); Shelly's 8182-8185 the same. Frames: fire_05 slide
    # back (8178 / 8183), fire_06 magazine out (8180 / 8185); the hands never move.
    if not A.aavox(m, AAVOX, length_m=0.36, after=_stock_aside,
                   marks=dict(grip=dict(x=(40, 56), y=(-4, 4), z=(13, 38)), support=None,
                              trigger=dict(x=(27, 31), z=(13, 18)), muzzle=dict(x=(0, 2), z=(1, 8)),
                              casing=dict(x=(24, 31), y=(-4, -3), z=(1, 5))),
                   grip_axis=(0.22, 1.0),
                   parts=[('slide', (3, 53), (-4, 4), (0, 9)), ('mag', (34, 58), (-4, 4), (41, 59))],
                   hud=[(8177, 8180), (8182, 8185)],
                   frames=[(8178, 8178, 5), (8183, 8183, 5), (8180, 8180, 6), (8185, 8185, 6)],
                   poses={5: {'slide': dict(move=(4, 0, 0))}, 6: {'mag': dict(hide=True)}}):
        by_hand(m)
