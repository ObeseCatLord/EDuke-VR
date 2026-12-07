"""Ion Fury's Penetrator (weapon 3; pickup 230, 106 x 61; HUD 6006-6023). A compact bullpup-ish SMG of the Kriss
Vector kind in olive green: a short barrel with a flash hider, the tall receiver with a top rail and sights, the
straight black magazine under the front, the raked pistol grip behind it (the trigger hand), and a skeleton stock.
Traced from the pickup; widths: barrel 7, receiver 9, magazine 6, grip 7, stock 7 (as the game's own pickup voxel).

Moving parts follow the HUD tiles: the magazine drops out (6013-6016), is gone (6017-6020) and goes back in
(6021-6023); the off hand holds the magazine well when both hands are on the gun.
"""
CONTRACT = 'shotgun'
RELEASE = True      # done: spritematch 1.00 / 1.00, validate ok, hold yaw 0 pitch 0.3, thumb wrapped; off hand on the magazine (offline)
from importlib.util import spec_from_file_location, module_from_spec
from pathlib import Path
_s = spec_from_file_location('fury_gun', Path(__file__).with_name('_gun.py')); G = module_from_spec(_s); _s.loader.exec_module(G)


def build(m):
    G.gun(m, 230, [dict(x=(24, 42), z=(29, 60), section='box', half=3, chamfer=1, group='mag'),       # magazine
                   dict(x=(46, 69), z=(28, 60), section='box', half=3.5, chamfer=1),                   # pistol grip
                   dict(x=(0, 21), section='round', half=3.5, small=2),                                # barrel
                   dict(x=(70, 105), section='box', half=3.5, chamfer=1, small=2),                     # stock
                   dict(x=(20, 82), section='box', half=4.5, chamfer=1, small=2.5)],                   # receiver, rail, sights
          length_m=0.60, hud=[(6006, 6023)], frames=[(6013, 6016, 4), (6017, 6020, 5), (6021, 6023, 6)],
          grip=dict(x=(50, 64), y=(-2, 2), z=(32, 52)), grip_axis=(0.3, 1.0),
          muzzle=dict(x=(0, 2), z=(9, 16)),
          support=dict(x=(26, 40), z=(30, 46)), support_hold=dict(kind='peg'))
    G.poses(m, {4: {'mag': dict(move=(0, 0, 8))}, 5: {'mag': dict(hide=True)}, 6: {'mag': dict(move=(0, 0, 4))}})
