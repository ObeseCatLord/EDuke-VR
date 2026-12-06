"""A.W.O.L. AK-47 (cur_w 5; loadout icon 5604, 162 x 47; HUD 5410-5452). Traced from the icon; 9 wide, wooden
furniture, the grip and magazine narrower. Sights: the front post and the rear leaf, level."""
CONTRACT = 'shotgun'
from importlib.util import spec_from_file_location, module_from_spec
from pathlib import Path
_s = spec_from_file_location('awol_gun', Path(__file__).with_name('_gun.py')); G = module_from_spec(_s); _s.loader.exec_module(G)


def build(m):
    G.gun(m, 5604, [dict(x=(0, 161), z=(0, 16), section='box', half=4.5, chamfer=2, small=1.5),
                    dict(x=(0, 161), section='box', half=2.5, chamfer=0)],
          length_m=0.88, hud=[(5410, 5452)],
          grip=dict(x=(106, 116), y=(-2, 2), z=(18, 34)), trigger=dict(x=(96, 102), z=(14, 18)), muzzle=dict(x=(0, 2), z=(8, 10)),
          support=dict(x=(44, 76), z=(10, 14)),
          sights=dict(front=dict(x=(6, 9), z=(0, 1)), rear=dict(x=(60, 70), z=(0, 1))))
