"""A.W.O.L. M4 carbine (cur_w 4; loadout icon 5603, 157 x 50; HUD 5360-5388). Traced from the icon; receiver and
handguard 9 wide, stock, grip and magazine narrower. Sights: the front post and the carry handle's rear
aperture, the two highest points, level."""
CONTRACT = 'shotgun'
from importlib.util import spec_from_file_location, module_from_spec
from pathlib import Path
_s = spec_from_file_location('awol_gun', Path(__file__).with_name('_gun.py')); G = module_from_spec(_s); _s.loader.exec_module(G)


def build(m):
    G.gun(m, 5603, [dict(x=(0, 156), z=(0, 20), section='box', half=4.5, chamfer=2, small=1.5),
                    dict(x=(0, 156), section='box', half=2.5, chamfer=0)],
          length_m=0.84, hud=[(5360, 5388)],
          grip=dict(x=(108, 120), y=(-2, 2), z=(26, 44)), trigger=dict(x=(100, 104), z=(22, 26)), muzzle=dict(x=(0, 2), z=(12, 15)),
          support=dict(x=(44, 76), z=(12, 18)),
          sights=dict(front=dict(x=(30, 35), z=(1, 2)), rear=dict(x=(100, 116), z=(1, 2))))
