"""Demon Throne: the gunslinger's gauss rifle (weapon 7, DEVISTATOR_WEAPON: the pickup FLAMETHROWERSPRITE 29 gives it,
WGR2ITEMS.CON; voxel michaelvoxels/GAUSSRIFLE.KVX, 126 x 15 x 29; HUD 2510 / 2511 and 2676 / 2677, the gun bodies). The coil barrel, the pistol grip under the receiver (x 72-82), the skeleton stock. HUD
(WGR2HUD.CON, currentweapon 7): idle / firing bodies; 2512 / 2513 (drawn before the gun), 2617 (the bare arm), 2675 and
2678 (flash, beam) are left unmapped. Nothing on the gun moves: every mapped tile `rest`."""
CONTRACT = 'devastator'
RELEASE = True      # done (2026-12-08): grip, HUD-tile frames, casing checked in the model viewer (ledger)
from importlib.util import spec_from_file_location, module_from_spec
from pathlib import Path
_s = spec_from_file_location('dt_gun', Path(__file__).with_name('_gun.py')); G = module_from_spec(_s); _s.loader.exec_module(G)


def build(m):
    G.gun(m, 'GAUSSRIFLE', length_m=1.05, hud=[(2510, 2511), (2676, 2677)],
          grip=dict(x=(72, 82), y=(-4, 4), z=(17, 28)), grip_axis=(0.3, 1.0),
          muzzle=dict(x=(0, 2), z=(5, 15)), support=dict(x=(25, 50), z=(15, 20)), support_hold=dict(kind='cradle'))
