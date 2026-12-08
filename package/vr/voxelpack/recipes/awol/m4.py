"""A.W.O.L. M4 carbine (cur_w 4; loadout icon 5603, 157 x 50; HUD 5360-5388). Traced from the icon; receiver and
handguard 9 wide, stock, grip and magazine narrower. Sights: the front post and the carry handle's rear
aperture, the two highest points, level.Moving parts follow the HUD tiles: a kick with each shot; the magazine drops (5373-5376), is gone (5377) and a
new one goes in (5378-5381); the charging handle is pulled (5384-5386).
"""
CONTRACT = 'shotgun'
from importlib.util import spec_from_file_location, module_from_spec
from pathlib import Path
_s = spec_from_file_location('awol_gun', Path(__file__).with_name('_gun.py')); G = module_from_spec(_s); _s.loader.exec_module(G)


def build(m):
    G.gun(m, 5603, [dict(x=(0, 156), z=(0, 20), section='box', half=4.5, chamfer=2, small=1.5),
                    dict(x=(0, 156), section='box', half=2.5, chamfer=0)],
          frames=[(5361, 5364, 1), (5366, 5369, 1), (5373, 5376, 4), (5377, 5377, 5), (5378, 5381, 6), (5384, 5386, 7)],
          length_m=0.84, hud=[(5360, 5388)],
          grip=dict(x=(108, 120), y=(-2, 2), z=(26, 44)), trigger=dict(x=(100, 104), z=(22, 26)), muzzle=dict(x=(0, 2), z=(12, 15)),
          support=dict(x=(44, 76), z=(12, 18)),
          irons=dict(front=dict(x=(32, 33), top=0), rear=dict(x=(106, 110), top=0), depth=3, zero_m=40))
    m.assign('mag', (79, 94), (-9, 9), (27, 50))
    m.assign('charge', (108, 114), (-1, 1), (9, 11))
    G.poses(m, {1: {'all': dict(move=(1, 0, 0))}, 4: {'mag': dict(move=(0, 0, 9))}, 5: {'mag': dict(hide=True)},
                6: {'mag': dict(move=(0, 0, 9))}, 7: {'charge': dict(move=(7, 0, 0))}})
