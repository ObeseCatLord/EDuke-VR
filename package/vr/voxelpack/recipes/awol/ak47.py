"""A.W.O.L. AK-47 (cur_w 5; loadout icon 5604, 162 x 47; HUD 5410-5452). Traced from the icon; 9 wide, wooden
furniture, the grip and magazine narrower. Sights: the front post and the rear leaf, level.Moving parts follow the HUD tiles: a kick and the bolt handle with each shot; the magazine rocks out (5423-5426),
is gone (5427) and a new one goes in (5428-5431); the bolt is racked (5434-5436).
"""
CONTRACT = 'shotgun'
from importlib.util import spec_from_file_location, module_from_spec
from pathlib import Path
_s = spec_from_file_location('awol_gun', Path(__file__).with_name('_gun.py')); G = module_from_spec(_s); _s.loader.exec_module(G)


def build(m):
    G.gun(m, 5604, [dict(x=(0, 161), z=(0, 16), section='box', half=4.5, chamfer=2, small=1.5),
                    dict(x=(0, 161), section='box', half=2.5, chamfer=0)],
          frames=[(5411, 5414, 1), (5416, 5419, 1), (5423, 5426, 4), (5427, 5427, 5), (5428, 5431, 6), (5434, 5436, 7)],
          length_m=0.88, hud=[(5410, 5452)],
          grip=dict(x=(106, 116), y=(-2, 2), z=(18, 34)), trigger=dict(x=(96, 102), z=(14, 18)), muzzle=dict(x=(0, 2), z=(8, 10)),
          support=dict(x=(44, 76), z=(10, 14)),
          irons=dict(front=dict(x=(7, 8), top=0), rear=dict(x=(63, 67), top=0), depth=2, zero_m=40))
    m.assign('mag', (66, 84), (-9, 9), (20, 46))
    m.assign('bolt', (78, 83), (-9, -3), (7, 10))
    G.poses(m, {1: {'all': dict(move=(1, 0, 0)), 'bolt': dict(move=(5, 0, 0))}, 4: {'mag': dict(move=(-3, 0, 8))},
                5: {'mag': dict(hide=True)}, 6: {'mag': dict(move=(-3, 0, 8))}, 7: {'bolt': dict(move=(9, 0, 0))}})
