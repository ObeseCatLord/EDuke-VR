"""Alien Armageddon ice bomb (family ice_bomb; HUD 19914, icon 19919, pickup 19915).

Pewter balls chased all over with paisley scrolls, carried and thrown three at a time (the gloved hand of
HUD 19914 holds three, the icon 19919 is three; the pickup shows one). Three balls of 17 voxels (7 cm) in a
clutch: one in the fist, two riding on top of it side by side and a little forward, joined by a dark knot.
Every ball is engraved on all sides (a boss in the eye of each scroll, a wound groove, a beaded border), the
two engravings turned differently so they do not repeat. All original parts (parts/ice_bomb_*.vox, drawn by
parts/src/ice_bomb.py); nothing from Voxel Duke or AA's voxels.
That is by_hand(), used without the AA install; with it the model is AA's pickup sprite traced (AA has no voxel
for it) with hand-set sections.
"""

RELEASE = True      # done (2026-12-08): pickup traced with hand-set sections, grip, HUD tiles (model viewer)
AATRACE = 19915      # AA's pickup sprite (no AA voxel exists): traced by build() with hand-set sections
from importlib.util import spec_from_file_location as _sffl, module_from_spec as _mfs
from pathlib import Path as _P
_s = _sffl('aa_aavox', _P(__file__).with_name('_aavox.py')); A = _mfs(_s); _s.loader.exec_module(A)


def by_hand(m):
    m.part('ice_bomb_core', at=(-1, 0, -5))
    m.part('ice_bomb_ball_a', at=(0, 0, 5))                       # the ball in the fist
    m.part('ice_bomb_ball_b', at=(-3, 9, -10))                    # two on top, left and right
    m.part('ice_bomb_ball_a', at=(-3, -9, -10), orient='zxy', flip='x')
    m.mark('grip', x=(-9, 9), y=(-9, 9), z=(0, 12))
    m.option(upright=True, scale_axis=2, length_m=32 * 0.0042)


def build(m):
    # Pickup 19915 (70 x 71: one engraved pewter ball drawn far finer than the pack) traced at 4:1 (18 x 18) round and
    # seen all round (under='mirror'): one ball in the fist, as the pickup shows it (HUD 19914 carries three; the
    # model is the pickup's one). HUD: 19914 held (19947 / 19948 the empty hand throwing are not the ball).
    if not A.trace(m, AATRACE, [dict(section='round', under='mirror')], down=4):
        return by_hand(m)
    m.mark('grip', x=(0, 17), y=(-9, 9), z=(4, 17))
    m.option(upright=True, scale_axis=2, length_m=0.07, flash=False, hold=dict(fist=dict(r=0.035, half=0.035)))
    A.animate(m, hud=[(19914, 19914)])
