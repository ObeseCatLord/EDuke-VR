"""Alien Armageddon goop gun (family goop_gun; HUD 22278-22283, pickup 22276).

A fat drum-fed sprayer: in front a round cage (two heavy rings and four bars) around a blue glass cell whose
middle is lit goop, seen through a window on each flank, with a flange, chrome lip and short nozzle before it
and a belly tank under it; a chrome collar; behind it the octagonal housing with the stepped octagonal back
plates the HUD frames show from behind, a flat grey rail along the whole top, a blue light bar on each upper
flank, and a raked pistol grip under the back plates. The cell, light bars and lamps are fullbright.
All original parts (parts/goop_gun_*.vox, drawn by parts/src/goop_gun.py); nothing from AA's voxels or Voxel
Duke.
That is by_hand(), used without the AA install; with it the model is AA's pickup sprite traced (AA has no voxel
for it) with hand-set sections.
"""

RELEASE = True      # done (2026-12-08): pickup traced with hand-set sections, grip, HUD tiles (model viewer)
AATRACE = 22276      # AA's pickup sprite (no AA voxel exists): traced by build() with hand-set sections
from importlib.util import spec_from_file_location as _sffl, module_from_spec as _mfs
from pathlib import Path as _P
_s = _sffl('aa_aavox', _P(__file__).with_name('_aavox.py')); A = _mfs(_s); _s.loader.exec_module(A)


def by_hand(m):
    m.part('goop_gun_drum')
    m.part('goop_gun_body')
    m.part('goop_gun_grip')
    m.glow_material('goop_cell', 'goop_lamp')
    m.mark('grip', x=(58, 68), y=(-2, 2), z=(19, 33))
    m.mark('trigger', x=(52, 53), z=(20, 22))
    m.mark('muzzle', x=(0, 2), y=(-6, 6), z=(6, 18))
    m.mark('support', x=(13, 29), z=(15, 25))
    m.option(flash_colours=((225, 240, 255), (90, 140, 240)))


def build(m):
    # Pickup 22276 (70 x 35, muzzle left) traced: the nozzle (x 0-8) and the round cage drum (x 8-38) round, the cell
    # in it fullbright; the octagonal housing behind (x 38-70, rows 0-17) a box with wide chamfers; the raked grip
    # (rows 18-35) round. HUD (draw_dea_weapons): 22278 idle, 22279 / 22280 firing, 22281-22283 the whole gun tipped
    # for the reload (no part of it moves on its own; the hands never move): all at rest. No casing (goop).
    if not A.trace(m, AATRACE, [
            dict(x=(0, 8), section='round', half=4.5),
            dict(x=(9, 38), section='round', half=10.0),
            dict(x=(39, 70), z=(0, 17), section='box', half=6.5, chamfer=3),
            dict(x=(39, 70), z=(18, 35), section='round', half=3.0)]):
        return by_hand(m)
    m.glow((22, 28), (-11, 11), (5, 13))                    # the lit goop cell seen through the cage
    m.mark('grip', x=(55, 64), y=(-3, 3), z=(19, 33))
    m.mark('trigger', x=(51, 53), z=(17, 21))
    m.mark('support', x=(14, 32), z=(19, 24))
    m.mark('muzzle', x=(0, 2), z=(4, 18))
    m.option(grip_axis=(0.4, 1.0), support_hold=dict(kind='cradle'), flash_colours=((225, 240, 255), (90, 140, 240)))
    A.animate(m, hud=[(22278, 22283)])
