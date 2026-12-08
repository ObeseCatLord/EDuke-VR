"""Demon Throne: the gunslinger's gauss rifle (weapon 9; voxel michaelvoxels/GAUSSRIFLE.KVX, 126 x 15 x 29, pickup
29; HUD 3547-3553). The coil barrel, the pistol grip under the receiver (x 72-82), the skeleton stock. HUD
(WGR2HUD.CON, currentweapon 9): the coils lit by the charge (3547-3553): lights, nothing moves, every tile `rest`."""
CONTRACT = 'freezer'
RELEASE = True      # done (2026-12-08): grip, HUD-tile frames, casing checked in the model viewer (ledger)
from importlib.util import spec_from_file_location, module_from_spec
from pathlib import Path
_s = spec_from_file_location('dt_gun', Path(__file__).with_name('_gun.py')); G = module_from_spec(_s); _s.loader.exec_module(G)


def build(m):
    G.gun(m, 'GAUSSRIFLE', length_m=1.05, hud=[(3547, 3553)],
          grip=dict(x=(72, 82), y=(-4, 4), z=(17, 28)), grip_axis=(0.3, 1.0),
          muzzle=dict(x=(0, 2), z=(5, 15)), support=dict(x=(25, 50), z=(15, 20)), support_hold=dict(kind='cradle'))
