"""Ion Fury's Ion Bow (weapon 7; voxel 220_CROSSBOW of fury.grp, 137 x 123 x 38, its red limbs spread; HUD
6060-6067). A plasma crossbow. Ion Fury's own pickup voxel; no moving parts. Trigger hand on the pistol grip, off hand
under the box in the middle of the rail.
"""
CONTRACT = 'shotgun'
RELEASE = True      # done: see the ledger (spritematch, validate, hold checked offline)
from importlib.util import spec_from_file_location, module_from_spec
from pathlib import Path
_s = spec_from_file_location('fury_gun', Path(__file__).with_name('_gun.py')); G = module_from_spec(_s); _s.loader.exec_module(G)


def build(m):
    G.gun(m, '220_CROSSBOW', length_m=0.80, hud=[(6060, 6067)],
          grip=dict(x=(90, 102), y=(-2, 2), z=(18, 33)), grip_axis=(0.4, 1.0),
          muzzle=dict(x=(0, 2), z=(4, 14)),
          support=dict(x=(52, 72), y=(-4, 4), z=(18, 28)), support_hold=dict(kind='cradle'))
