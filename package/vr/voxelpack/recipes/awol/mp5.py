"""A.W.O.L. MP5 (cur_w 2; loadout icon 5601, 100 x 53; HUD 5200-5236). Traced from the icon; receiver 9 wide,
grip and magazine narrower. Sights: the hooded front post and the rear drum, on one line.Moving parts follow the HUD tiles: a kick with each shot (5201-5206, 5211-5216); the magazine drops (5222-5224),
is gone (5225-5229) and a new one goes in (5230-5232).
"""
CONTRACT = 'shotgun'
from importlib.util import spec_from_file_location, module_from_spec
from pathlib import Path
_s = spec_from_file_location('awol_gun', Path(__file__).with_name('_gun.py')); G = module_from_spec(_s); _s.loader.exec_module(G)


def build(m):
    G.gun(m, 5601, [dict(x=(0, 99), z=(0, 20), section='box', half=4.5, chamfer=2, small=1.5),
                    dict(x=(0, 99), section='box', half=2.5, chamfer=0)],
          frames=[(5201, 5206, 1), (5211, 5216, 1), (5222, 5224, 4), (5225, 5229, 5), (5230, 5232, 6)],
          length_m=0.55, hud=[(5200, 5236)],
          grip=dict(x=(70, 82), y=(-2, 2), z=(26, 42)), trigger=dict(x=(60, 64), z=(24, 28)), muzzle=dict(x=(0, 2), z=(10, 14)),
          support=dict(x=(20, 44), z=(12, 18)),
          irons=dict(front=dict(x=(8, 8), top=0), rear=dict(x=(73, 77), top=0), depth=3, zero_m=30))
    m.assign('mag', (34, 50), (-9, 9), (27, 53))
    G.poses(m, {1: {'all': dict(move=(1, 0, 0))}, 4: {'mag': dict(move=(-1, 0, 8))}, 5: {'mag': dict(hide=True)},
                6: {'mag': dict(move=(-1, 0, 8))}})
