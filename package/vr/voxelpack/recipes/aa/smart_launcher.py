"""Alien Armageddon Smart Launcher (HUD 9966-9978, pickup 9965; AA voxel 9965_sl as the measure, turned so
its scope eyepiece and raked grips face the rear).

An olive shoulder launcher: tan-capped launch box with an open mouth and warning triangles, a tan-framed fore
housing with vents and the vertical foregrip (the hand of the HUD frames), a slim steel tube, the big grey
stepped breech of the HUD frames on the olive body, the scope with its black ring and red-brown eyepiece on the
left, a thumbhole trigger grip and a small rear grip, open exhaust. All original parts
(parts/smart_launcher_*.vox, drawn by parts/src/smart_launcher.py); nothing pasted from AA's voxel or Voxel Duke.
"""

AAVOX = '9965_sl'   # AA's own pickup voxel (recipes/aa/_aavox.py); by_hand() without the AA install
from importlib.util import spec_from_file_location as _sffl, module_from_spec as _mfs
from pathlib import Path as _P
_s = _sffl('aa_aavox', _P(__file__).with_name('_aavox.py')); A = _mfs(_s); _s.loader.exec_module(A)


# The automatic trace (build_recipes.auto_trace_aa) took the shoulder stock / a magazine for the grip: the
# trigger hand's grip (and the off hand's support) set by hand, in the traced sprite's pixels
AUTO_MARKS = dict(grip=dict(x=(56, 62), z=(18, 29)), support=dict(x=(46, 51), z=(18, 28)))


def by_hand(m):
    m.part('smart_launcher_front')
    m.part('smart_launcher_body')
    m.part('smart_launcher_scope')
    m.part('smart_launcher_grips')
    m.mark('grip', x=(46, 52), y=(-2, 2), z=(12, 19))
    m.mark('trigger', x=(43, 44), z=(12, 14))
    m.mark('muzzle', x=(0, 2), z=(3, 9))
    m.mark('support', x=(11, 15), z=(12, 19))
    m.option(flash_colours=((235, 245, 255), (120, 170, 235)))


def build(m):
    if not A.aavox(m, AAVOX):
        by_hand(m)
