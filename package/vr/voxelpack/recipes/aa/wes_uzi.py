"""Alien Armageddon Wes' Uzi (HUD 19709-19711, pickup 19673).

The stamped-steel submachine gun as the HUD frames show it from behind and above: a boxy receiver with
embossed ribs along both flanks and a lit top-cover edge, the cocking knob in its slot, front and rear
sights between protective ears, a short barrel with its knurled nut, the magazine through the grip, the
grip safety, and the steel stock folded under and behind the receiver (pickup 19673).
All original parts (parts/wes_uzi_*.vox, drawn by parts/src/wes_uzi.py) at Voxel Duke density: AA's own
pickup voxel (19673_uzi) is twice as fine and turns to mush when halved, so it was only looked at for the
proportions. Nothing from AA's voxels or Voxel Duke is in the model.
"""

AAVOX = '19673_uzi'   # AA's own pickup voxel (recipes/aa/_aavox.py); by_hand() without the AA install
RELEASE = True      # done (2026-12-08): grip, HUD-tile frames, casing, handle checked in the model viewer (ledger)
from importlib.util import spec_from_file_location as _sffl, module_from_spec as _mfs
from pathlib import Path as _P
_s = _sffl('aa_aavox', _P(__file__).with_name('_aavox.py')); A = _mfs(_s); _s.loader.exec_module(A)


# The automatic trace (build_recipes.auto_trace_aa) took the shoulder stock / a magazine for the grip: the
# trigger hand's grip set by hand on the pistol grip, in the traced sprite's pixels
AUTO_MARKS = dict(grip=dict(x=(37, 46), z=(18, 33)), support=None)


def by_hand(m):
    m.part('wes_uzi_body')
    m.part('wes_uzi_grip')
    m.mark('grip', x=(28, 33), y=(-2, 2), z=(11, 21))
    m.mark('trigger', x=(25, 25), z=(10, 12))
    m.mark('muzzle', x=(0, 2), y=(-1, 1), z=(5, 7))
    m.option(support='v6')


def build(m):
    # AA's own pickup voxel (94 x 11 x 47), an Uzi: the magazine runs up through the pistol grip (x 54-63), its base
    # below it (z 37-46); the wire stock at the rear is not a grip. The off hand under the fore-end.
    # HUD (weapons_hud.CON draw_wes_weapons, CHAINGUN_WEAPON): 19709 idle, 19710 shot, 19711 the reload. Frames:
    # fire_07 the magazine out (19711); the hands never move.
    if not A.aavox(m, AAVOX,
                   marks=dict(grip=dict(x=(54, 62), y=(-3, 3), z=(19, 37)), trigger=dict(x=(47, 50), z=(18, 23)),
                              support=dict(x=(27, 41), y=(-5, 5), z=(13, 18)), muzzle=dict(x=(0, 2), z=(9, 15)),
                              casing=dict(x=(48, 58), y=(-5, -4), z=(7, 12))),
                   grip_axis=(0.15, 1.0), support_hold=dict(kind='cradle'),
                   parts=[('mag', (53, 64), (-4, 4), (38, 46))],
                   hud=[(19709, 19711)], frames=[(19711, 19711, 7)], poses={7: {'mag': dict(hide=True)}}):
        by_hand(m)
