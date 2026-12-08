"""Ion Fury's grenade launcher pickup (weapon 6 "Disperser grenades"; pickup 231, 135 x 65): the Disperser with
an orange-ringed drum of grenades and a folding ladder sight standing on the barrel. Traced from the pickup with
the Disperser's cross-sections (the sprite is the Disperser's, 17 rows lower under the sight); widths as the game's
own pickup voxel (barrel 11, drum 27, grip 9, the sight 3).

Ion Fury fires the grenades from the Disperser it holds (one HUD for both), so this model carries no HUD tiles:
the engine's per-weapon choice (slot 6) decides when it is shown. No moving parts.
"""
CONTRACT = 'shotgun'
RELEASE = True      # done: see the ledger (spritematch, validate, hold checked offline)
from importlib.util import spec_from_file_location, module_from_spec
from pathlib import Path
_s = spec_from_file_location('fury_gun', Path(__file__).with_name('_gun.py')); G = module_from_spec(_s); _s.loader.exec_module(G)

DZ = 17     # the sprite's rows below the Disperser's (the ladder sight above)


def build(m):
    z = lambda a, b: (a + DZ, b + DZ)
    G.gun(m, 231, [dict(x=(42, 50), z=(0, DZ + 4), section='box', half=1.5),                           # the ladder sight
                   dict(x=(22, 38), z=z(25, 48), section='box', half=3.5, chamfer=1),                  # fore grip
                   dict(x=(108, 134), z=z(24, 47), section='box', half=4.5, chamfer=2),                # pistol grip
                   dict(x=(58, 100), z=z(3, 41), section='round', half=13),                            # the drum
                   dict(x=(0, 57), section='round', half=5, small=3.5),                                # barrel, magazine tube
                   dict(x=(99, 134), section='box', half=5, chamfer=1, small=3)],                      # rear receiver
          length_m=0.80, hud=[],
          grip=dict(x=(114, 128), y=(-2, 2), z=z(30, 45)), grip_axis=(0.55, 1.0),
          muzzle=dict(x=(0, 2), z=z(8, 17)),
          support=dict(x=(25, 35), z=z(28, 44)), support_hold=dict(kind='peg'))
