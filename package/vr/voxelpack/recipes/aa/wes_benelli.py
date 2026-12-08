"""Alien Armageddon: Wes's Benelli (HUD 19455-19460 and 19690-19696, pickup 19689).

The vampire hunter's shotgun: a silver stake fixed at the muzzle, a chromed barrel and receiver with a
ventilated rib running the whole top (the row of slots of the HUD frames), a bright panel and three slots on
the receiver side, a black grooved pump, and a black pistol-grip stock with a blue mark behind the receiver.
All original parts (parts/aa_benelli_*.vox, drawn by parts/src/aa_benelli.py); AA's pickup voxel 19689_wes_sg
(an 8-voxel slab) was used as reference only; nothing from Voxel Duke.
"""

AAVOX = '19689_wes_sg'   # AA's own pickup voxel (recipes/aa/_aavox.py); by_hand() without the AA install
RELEASE = True      # done (2026-12-08): grip, HUD-tile frames, casing, handle checked in the model viewer (ledger)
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
    # AA's own pickup voxel (141 x 8 x 29): a straight-stocked shotgun, so the trigger hand takes the stock's wrist
    # behind the trigger (x 104-114, z 6-18), the off hand the fore-end (x 50-85) that slides on the pump stroke.
    # HUD (weapons_hud.CON draw_wes_weapons, SHOTGUN_WEAPON): 19691 idle (19690 with stakes loaded), 19692 shot
    # (19455 a stake), 19693 / 19694 / 19695 the fore-end worked back (counters 8-9 and 20-21 / 10-12 and 17-19 /
    # 13-16), the stake gun's 19452-19454 the same. Frames fire_07 / 08 / 09: the fore-end 3 / 6 / 9 voxels back;
    # the hands never move.
    pump = lambda d: {'pump': dict(move=(d, 0, 0))}
    if not A.aavox(m, AAVOX,
                   marks=dict(grip=dict(x=(104, 114), y=(-3, 4), z=(6, 18)), trigger=dict(x=(98, 101), z=(13, 17)),
                              support=dict(x=(55, 80), y=(-4, 4), z=(11, 18)), muzzle=dict(x=(0, 2), z=(3, 8)),
                              casing=dict(x=(88, 96), y=(-3, -2), z=(4, 9))),
                   grip_axis=(0.55, 1.0), support_hold=dict(kind='cradle'),
                   parts=[('pump', (50, 86), (-4, 5), (10, 19))],
                   hud=[(19452, 19455), (19690, 19695)],
                   frames=[(19693, 19693, 7), (19694, 19694, 8), (19695, 19695, 9), (19452, 19452, 7), (19453, 19453, 8),
                           (19454, 19454, 9)],
                   poses={7: pump(3), 8: pump(6), 9: pump(9)}):
        by_hand(m)
