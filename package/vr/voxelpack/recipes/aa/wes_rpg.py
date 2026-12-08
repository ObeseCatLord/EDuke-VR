"""Alien Armageddon Wes's rocket launcher (HUD 19697-19702, pickup 19696; AA voxel 19696_wes_rl as the measure).

A dark grey shoulder launcher: the bright steel warhead of the loaded rocket in the open muzzle collar, a
panelled jacket with the carry rail on two posts, the boxy sight with its dark red lens on the left (HUD
19697), the framed ribbed foregrip the HUD hand holds, a raked trigger grip, the ribbed block with a light
plate, the lower bar with the rear post, and the rear collar with an open exhaust. All original parts
(parts/wes_rpg_*.vox, drawn by parts/src/wes_rpg.py); nothing pasted from AA's voxel or Voxel Duke.
"""

AAVOX = '19696_wes_rl'   # AA's own pickup voxel (recipes/aa/_aavox.py); by_hand() without the AA install
RELEASE = True      # done (2026-12-08): grip, HUD-tile frames, casing, handle checked in the model viewer (ledger)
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
    # AA's own pickup voxel (147 x 23 x 36), an RPG-7: the white warhead at the front (x 3-30), the tube, the front
    # grip (x 32-52, the off hand) and the rear pistol grip (x 84-94) under it.
    # HUD (weapons_hud.CON draw_wes_weapons, RPG_WEAPON): 19697 idle (19699 empty), 19698 shot, 19699-19703 the
    # tube empty while the new rocket is fetched (counters 8-31), 19704-19706 it slides in, 19707 / 19708 the sight.
    # Frames: fire_07 the warhead gone (19698-19703); the hands never move. No casing.
    if not A.aavox(m, AAVOX,
                   marks=dict(grip=dict(x=(85, 94), y=(-4, 4), z=(22, 35)), trigger=dict(x=(80, 83), z=(22, 26)),
                              support=dict(x=(34, 50), y=(-4, 4), z=(21, 32)), muzzle=dict(x=(0, 2), z=(4, 18))),
                   grip_axis=(0.2, 1.0), support_hold=dict(kind='peg'),
                   parts=[('warhead', (0, 30), (-12, 12), (0, 22))],
                   hud=[(19697, 19708)], frames=[(19698, 19703, 7)], poses={7: {'warhead': dict(hide=True)}}):
        by_hand(m)
