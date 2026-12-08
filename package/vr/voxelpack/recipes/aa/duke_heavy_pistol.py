"""Alien Armageddon: Duke's heavy pistol (family duke_heavy_pistol; HUD 10384-10388, pickup 10377).

A long-slide silver .45: bright slide with a black sight deck over the rear third (two green dots facing the
shooter, a red front bead), cocking serrations, a radiation badge on each flank, the white barrel bushing, a
steel frame with beavertail and hammer, wooden grip panels with screws, a black magazine base, and the black
tactical light clamped under the dust cover that the HUD frames show (the pickup voxel is the bare gun).
All original parts (parts/duke_heavy_pistol_*.vox, drawn by parts/src/duke_heavy_pistol.py); proportions follow
AA's pickup voxel 10377_Duke_Pistol_Up at half its resolution, none of its voxels are used.
"""

AAVOX = '10377_Duke_Pistol_Up'   # AA's own pickup voxel (recipes/aa/_aavox.py); by_hand() without the AA install
RELEASE = True      # done (2026-12-08): grip, HUD-tile frames, casing, handle checked in the model viewer (ledger)
from importlib.util import spec_from_file_location as _sffl, module_from_spec as _mfs
from pathlib import Path as _P
_s = _sffl('aa_aavox', _P(__file__).with_name('_aavox.py')); A = _mfs(_s); _s.loader.exec_module(A)



def by_hand(m):
    m.part('duke_heavy_pistol_gun')
    m.part('duke_heavy_pistol_light')
    m.glow((36, 36), (-1, 1), (0, 0))
    m.mark('grip', x=(28, 41), y=(-2, 2), z=(9, 22))
    m.mark('trigger', x=(25, 26), z=(7, 9))
    m.mark('muzzle', x=(0, 2), z=(1, 5))


def build(m):
    # AA's own pickup voxel (84 x 9 x 47): slide x 0-75 / z 0-12, the wooden grip x 58-80 / z 12-46 behind the trigger
    # guard, the magazine's base at its foot.
    # HUD (weapons_hud.CON draw_left_pistol / G_DrawTileScaled, hud_tilenum 10384-10388): 10384 idle, 10385 / 10386
    # shot, 10387 the reload, 10388 the gun turned to the free hand. Frames: fire_05 slide back (10385), fire_06 half
    # back (10386), fire_07 the magazine out (10387 / 10388); the hands never move.
    if not A.aavox(m, AAVOX,
                   marks=dict(grip=dict(x=(59, 79), y=(-4, 4), z=(14, 45)), support=None, trigger=dict(x=(48, 52), z=(14, 20)),
                              muzzle=dict(x=(0, 2), z=(1, 9)), casing=dict(x=(42, 52), y=(-5, -4), z=(2, 7))),
                   grip_axis=(0.25, 1.0),
                   parts=[('slide', (0, 77), (-5, 5), (0, 12)), ('mag', (59, 80), (-5, 5), (41, 46))],
                   hud=[(10384, 10388)], frames=[(10385, 10385, 5), (10386, 10386, 6), (10387, 10388, 7)],
                   poses={5: {'slide': dict(move=(5, 0, 0))}, 6: {'slide': dict(move=(2, 0, 0))}, 7: {'mag': dict(hide=True)}}):
        by_hand(m)
