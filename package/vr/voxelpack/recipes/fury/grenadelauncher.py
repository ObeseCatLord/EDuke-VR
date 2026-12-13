"""Ion Fury's grenade launcher pickup (weapon 6 "Disperser grenades"; voxel 231_MGL of fury.grp, 135 x 27 x 65; the
game's voxels.def puts 231_MGL on tile 231): the Disperser with its ladder sight. Ion Fury fires the grenades from
the Disperser it holds (one HUD for both), so this model carries no HUD tiles: the engine's per-weapon choice
(slot 6) decides when it is shown. No moving parts.
"""
CONTRACT = 'shotgun'
RELEASE = True      # done: see the ledger (spritematch, validate, hold checked offline)
from importlib.util import spec_from_file_location, module_from_spec
from pathlib import Path
_s = spec_from_file_location('fury_gun', Path(__file__).with_name('_gun.py')); G = module_from_spec(_s); _s.loader.exec_module(G)

DZ = 17     # the voxel's rows below the Disperser's (the ladder sight above)


def build(m):
    z = lambda a, b: (a + DZ, b + DZ)
    G.gun(m, '231_MGL', length_m=0.80, hud=[],
          trigger=dict(x=(109, 111), y=(-2, 2), z=(43, 46)),
          hold=dict(fist=dict(r=0.023, half=0.015), fit_index=True, palm_sink=0.007, slide_up=0.016),
          grip=dict(x=(114, 128), y=(-2, 2), z=z(30, 45)), grip_axis=(0.55, 1.0),
          muzzle=dict(x=(0, 2), z=z(8, 17)),
          support=dict(x=(25, 35), z=z(28, 44)), support_hold=dict(kind='peg'))
