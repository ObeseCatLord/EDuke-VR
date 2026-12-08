"""Alien Armageddon: Wes's Benelli (HUD 19455-19460 and 19690-19696, pickup 19689).

The vampire hunter's shotgun: a silver stake fixed at the muzzle, a chromed barrel and receiver with a
ventilated rib running the whole top (the row of slots of the HUD frames), a bright panel and three slots on
the receiver side, a black grooved pump, and a black pistol-grip stock with a blue mark behind the receiver.
All original parts (parts/aa_benelli_*.vox, drawn by parts/src/aa_benelli.py); AA's pickup voxel 19689_wes_sg
(an 8-voxel slab) was used as reference only; nothing from Voxel Duke.
"""

AAVOX = '19689_wes_sg'   # AA's own pickup voxel (recipes/aa/_aavox.py); by_hand() without the AA install
from importlib.util import spec_from_file_location as _sffl, module_from_spec as _mfs
from pathlib import Path as _P
_s = _sffl('aa_aavox', _P(__file__).with_name('_aavox.py')); A = _mfs(_s); _s.loader.exec_module(A)


# The automatic trace (build_recipes.auto_trace_aa) took the shoulder stock / a magazine for the grip: the
# trigger hand's grip (and the off hand's support) set by hand, in the traced sprite's pixels
AUTO_MARKS = dict(grip=dict(x=(70, 78), z=(8, 18)), grip_axis=(0.6, 1.0))


def by_hand(m):
    m.part('aa_benelli_front')
    m.part('aa_benelli_receiver')
    m.part('aa_benelli_stock')
    m.mark('grip', x=(69, 78), y=(-2, 2), z=(12, 22))
    m.mark('trigger', x=(65, 66), z=(12, 13))
    m.mark('muzzle', x=(13, 15), z=(1, 5))
    m.mark('support', x=(29, 51), z=(6, 11))


def build(m):
    if not A.aavox(m, AAVOX):
        by_hand(m)
