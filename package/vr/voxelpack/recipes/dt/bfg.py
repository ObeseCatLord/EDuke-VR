"""Demon Throne: the gunslinger's BFG (weapon 6; voxel michaelvoxels/BFG.KVX, 115 x 54 x 35, pickup 25; HUD
5376-5387). The green-cored cannon with its ring of chain round the middle; the pistol grip under the rear (x 70-80),
the off hand under the fore-body. HUD (WGR2HUD.CON, currentweapon 6): 5376-5383 the core charging and glowing, 5384-5387
the green blast: lights, nothing moves, every tile is `rest`. No casing."""
CONTRACT = 'devastator'
RELEASE = True      # done (2026-12-08): grip, HUD-tile frames, casing checked in the model viewer (ledger)
from importlib.util import spec_from_file_location, module_from_spec
from pathlib import Path
_s = spec_from_file_location('dt_gun', Path(__file__).with_name('_gun.py')); G = module_from_spec(_s); _s.loader.exec_module(G)


def build(m):
    G.gun(m, 'BFG', length_m=0.95, hud=[(5376, 5387)],
          grip=dict(x=(70, 80), y=(-4, 4), z=(17, 31)), grip_axis=(0.3, 1.0),
          muzzle=dict(x=(0, 2), z=(2, 18)), support=dict(x=(20, 40), z=(16, 22)), support_hold=dict(kind='cradle'))
