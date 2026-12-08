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


def build(m):
    if not A.aavox(m, AAVOX, length_m=0.36):
        by_hand(m)
