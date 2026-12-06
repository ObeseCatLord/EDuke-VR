"""A.W.O.L. MP5 (cur_w 2; loadout icon 5601, 100 x 53; HUD 5200-5236). Traced from the icon; receiver 9 wide,
grip and magazine narrower. Sights: the hooded front post and the rear drum, on one line."""
CONTRACT = 'shotgun'
from importlib.util import spec_from_file_location, module_from_spec
from pathlib import Path
_s = spec_from_file_location('awol_gun', Path(__file__).with_name('_gun.py')); G = module_from_spec(_s); _s.loader.exec_module(G)


def build(m):
    G.gun(m, 5601, [dict(x=(0, 99), z=(0, 20), section='box', half=4.5, chamfer=2, small=1.5),
                    dict(x=(0, 99), section='box', half=2.5, chamfer=0)],
          length_m=0.55, hud=[(5200, 5236)],
          grip=dict(x=(70, 82), y=(-2, 2), z=(26, 42)), trigger=dict(x=(60, 64), z=(24, 28)), muzzle=dict(x=(0, 2), z=(10, 14)),
          support=dict(x=(20, 44), z=(12, 18)),
          sights=dict(front=dict(x=(6, 9), z=(2, 3)), rear=dict(x=(72, 79), z=(2, 3))))
