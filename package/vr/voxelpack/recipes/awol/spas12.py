"""A.W.O.L. SPAS-12 (cur_w 3; loadout icon 5602, 142 x 38, stock folded over the top; HUD 5280, 5300, 5320-5332).
Traced from the icon; 7 wide, the pistol grip 5.Moving parts follow the HUD tiles: the fore-end runs back after a shot.
"""
CONTRACT = 'shotgun'
from importlib.util import spec_from_file_location, module_from_spec
from pathlib import Path
_s = spec_from_file_location('awol_gun', Path(__file__).with_name('_gun.py')); G = module_from_spec(_s); _s.loader.exec_module(G)


def build(m):
    G.gun(m, 5602, [dict(x=(0, 141), z=(0, 21), section='box', half=3.5, chamfer=2, small=1.5),
                    dict(x=(0, 141), section='box', half=2.5, chamfer=0)],
          frames=[(5281, 5284, 1), (5301, 5304, 1), (5321, 5322, 1)],
          length_m=0.93, hud=[(5280, 5280), (5300, 5300), (5320, 5332)],
          grip=dict(x=(128, 140), y=(-2, 2), z=(20, 37)), trigger=dict(x=(118, 122), z=(18, 22)), muzzle=dict(x=(0, 3), z=(8, 12)),
          support=dict(x=(34, 60), z=(12, 20)),
          irons=dict(front=dict(x=(13, 14), top=5), rear=dict(x=(64, 67), top=5), depth=3, zero_m=15))
    m.assign('pump', (33, 68), (-9, 9), (11, 21))
    G.poses(m, {1: {'pump': dict(move=(6, 0, 0))}})
