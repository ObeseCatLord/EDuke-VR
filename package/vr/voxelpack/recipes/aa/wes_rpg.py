"""Alien Armageddon Wes's rocket launcher (HUD 19697-19702, pickup 19696; AA voxel 19696_wes_rl as the measure).

A dark grey shoulder launcher: the bright steel warhead of the loaded rocket in the open muzzle collar, a
panelled jacket with the carry rail on two posts, the boxy sight with its dark red lens on the left (HUD
19697), the framed ribbed foregrip the HUD hand holds, a raked trigger grip, the ribbed block with a light
plate, the lower bar with the rear post, and the rear collar with an open exhaust. All original parts
(parts/wes_rpg_*.vox, drawn by parts/src/wes_rpg.py); nothing pasted from AA's voxel or Voxel Duke.
"""

AAVOX = '19696_wes_rl'   # AA's own pickup voxel (recipes/aa/_aavox.py); by_hand() without the AA install
from importlib.util import spec_from_file_location as _sffl, module_from_spec as _mfs
from pathlib import Path as _P
_s = _sffl('aa_aavox', _P(__file__).with_name('_aavox.py')); A = _mfs(_s); _s.loader.exec_module(A)


# The automatic trace (build_recipes.auto_trace_aa) took the shoulder stock / a magazine for the grip: the
# trigger hand's grip (and the off hand's support) set by hand, in the traced sprite's pixels
AUTO_MARKS = dict(grip=dict(x=(88, 96), z=(22, 36)))


def by_hand(m):
    m.part('wes_rpg_tube')
    m.part('wes_rpg_sight')
    m.part('wes_rpg_grips')
    m.mark('grip', x=(50, 58), y=(-2, 2), z=(12, 21))
    m.mark('trigger', x=(47, 48), z=(12, 14))
    m.mark('muzzle', x=(0, 2), z=(3, 11))
    m.mark('support', x=(26, 31), z=(11, 20))
    m.option(flash_colours=((255, 240, 200), (255, 140, 40)))


def build(m):
    if not A.aavox(m, AAVOX):
        by_hand(m)
