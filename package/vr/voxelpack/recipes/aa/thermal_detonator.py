"""Alien Armageddon thermal detonator (family thermal_detonator; HUD 20713 / 20718, pickup 20717).

A chrome ball the size of a grapefruit, thrown from the palm: eight polished segments meeting at the poles
(HUD 20718), a recessed black belt just below the middle with blue lamps glowing in it (the pickup), a blue
arming button on the top cap and a black thumb slot running back from it (HUD 20713 / 20718), a dark foot
underneath. All original parts (parts/thermal_detonator_*.vox, drawn by parts/src/thermal_detonator.py);
nothing from Voxel Duke or AA's voxels.
That is by_hand(), used without the AA install; with it the model is AA's pickup sprite traced (AA has no voxel
for it) with hand-set sections.
"""

RELEASE = True      # done (2026-12-08): pickup traced with hand-set sections, grip, HUD tiles (model viewer)
AATRACE = 20717      # AA's pickup sprite (no AA voxel exists): traced by build() with hand-set sections
from importlib.util import spec_from_file_location as _sffl, module_from_spec as _mfs
from pathlib import Path as _P
_s = _sffl('aa_aavox', _P(__file__).with_name('_aavox.py')); A = _mfs(_s); _s.loader.exec_module(A)


def by_hand(m):
    m.part('thermal_detonator_ball')
    m.part('thermal_detonator_controls')
    m.glow_material('lblue')
    m.mark('grip', x=(-4, 4), y=(-12, 12), z=(-6, 8))


def build(m):
    # Pickup 20717 (36 x 34) traced round and seen all round (under='mirror'): the chrome ball of segments with the
    # black belt and its blue lamps, held in the fist like a ball (HUD 20713). HUD: 20713 held (20711 /
    # 20714 / 20715 the empty hand before and after the throw are not the ball). No moving part.
    if not A.trace(m, AATRACE, [dict(section='round', under='mirror')]):
        return by_hand(m)
    m.mark('grip', x=(8, 28), y=(-17, 17), z=(14, 33))
    m.option(upright=True, flash=False, hold=dict(fist=dict(r=0.04, half=0.04)))
    A.animate(m, hud=[(20713, 20713)])
