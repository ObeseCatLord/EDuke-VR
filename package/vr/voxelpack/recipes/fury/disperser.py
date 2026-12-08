"""Ion Fury's Disperser (weapon 2; voxel 224_SHOTGUN of fury.grp, 135 x 27 x 48; HUD 5954-5976). A revolving-drum
combat shotgun. Ion Fury's own pickup voxel; the HUD's reload (5965-5976) shows the free hand feeding shells into the
drum with nothing on the gun moving, so no moving parts. Trigger hand on the pistol grip, off hand on the fore grip.
"""
CONTRACT = 'shotgun'
RELEASE = True      # done: see the ledger (spritematch, validate, hold checked offline)
from importlib.util import spec_from_file_location, module_from_spec
from pathlib import Path
_s = spec_from_file_location('fury_gun', Path(__file__).with_name('_gun.py')); G = module_from_spec(_s); _s.loader.exec_module(G)


def build(m):
    G.gun(m, '224_SHOTGUN', length_m=0.80, hud=[(5954, 5976)],
          grip=dict(x=(114, 128), y=(-2, 2), z=(30, 45)), grip_axis=(0.55, 1.0),
          muzzle=dict(x=(0, 2), z=(8, 17)),
          support=dict(x=(25, 35), z=(28, 44)), support_hold=dict(kind='peg'))
