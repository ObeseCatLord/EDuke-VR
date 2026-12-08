"""Alien Armageddon: Shelly's heavy pistol (family shelly_heavy_pistol; HUD 10378-10383; AA voxel shellly_gun).

Shelly's Desert Eagle in black with the long hunting barrel: a slim steel barrel with a bright ribbed top
running out 12 voxels ahead of the triangular barrel block, a dark slide with serrations and a steel safety,
a green bead at the muzzle and two red dots on the black rear sight (as in every HUD frame), the blued flat
along the flank, a pale steel dust cover and trigger guard (HUD 10383) and the black rubber grip.
All original parts (parts/shelly_heavy_pistol_gun.vox, drawn by parts/src/shelly_heavy_pistol.py); it is
Shelly's pistol with eight more voxels of barrel, proportions checked against AA's voxel shellly_gun (none of
its voxels are used). length_m: the v6 file squeezes the long gun into 0.30 m, which leaves a 7 cm grip; it is
built at the same scale as Shelly's pistol (0.0071 m per voxel) so both guns share one frame and grip size.
"""

AAVOX = 'shellly_gun'   # AA's own pickup voxel (recipes/aa/_aavox.py); by_hand() without the AA install
RELEASE = True      # done (2026-12-08): grip, HUD-tile frames, casing, handle checked in the model viewer (ledger)
from importlib.util import spec_from_file_location as _sffl, module_from_spec as _mfs
from pathlib import Path as _P
_s = _sffl('aa_aavox', _P(__file__).with_name('_aavox.py')); A = _mfs(_s); _s.loader.exec_module(A)



def by_hand(m):
    m.part('shelly_heavy_pistol_gun')
    m.glow((2, 2), (0, 0), (0, 0))
    m.glow((42, 42), (-1, 1), (0, 0))
    m.mark('grip', x=(35, 47), y=(-2, 2), z=(9, 23))
    m.mark('trigger', x=(32, 33), z=(8, 10))
    m.mark('muzzle', x=(0, 2), z=(1, 4))
    m.option(length_m=0.341)


def build(m):
    # AA's own pickup voxel (115 x 11 x 50), the long-slide heavy pistol: slide x 0-108 / z 0-12, grip x 87-109 /
    # z 25-49, the magazine's base at its foot.
    # HUD (weapons_hud.CON draw_shelly_weapons, PISTOL_WEAPON with the upgrade): 10378 idle, 10379 shot, 10380-10382
    # the recovery, 10383 the reload (the gun swung off and back). Frames: fire_05 slide back (10379), fire_06 half
    # back (10380), fire_07 the magazine out (10383); the hands never move.
    if not A.aavox(m, AAVOX,
                   marks=dict(grip=dict(x=(88, 108), y=(-4, 4), z=(26, 48)), support=None, trigger=dict(x=(73, 77), z=(21, 27)),
                              muzzle=dict(x=(0, 2), z=(1, 9)), casing=dict(x=(80, 90), y=(-6, -5), z=(2, 8))),
                   grip_axis=(0.3, 1.0),
                   parts=[('slide', (0, 110), (-6, 6), (0, 12)), ('mag', (88, 108), (-6, 6), (42, 49))],
                   hud=[(10378, 10383)], frames=[(10379, 10379, 5), (10380, 10380, 6), (10383, 10383, 7)],
                   poses={5: {'slide': dict(move=(6, 0, 0))}, 6: {'slide': dict(move=(3, 0, 0))}, 7: {'mag': dict(hide=True)}}):
        by_hand(m)
