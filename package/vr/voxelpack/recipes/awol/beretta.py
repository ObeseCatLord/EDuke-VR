"""A.W.O.L. Beretta 92 (cur_w 1; loadout icon 5600, 58 x 37; HUD 5150-5195). Traced from the icon; the slide and
frame 8 wide, the grip 7. Sights: the front blade and the rear notch, level with the slide."""
CONTRACT = 'pistol'
from importlib.util import spec_from_file_location, module_from_spec
from pathlib import Path
_s = spec_from_file_location('awol_gun', Path(__file__).with_name('_gun.py')); G = module_from_spec(_s); _s.loader.exec_module(G)


def build(m):
    G.gun(m, 5600, [dict(x=(0, 57), z=(0, 13), section='box', half=4, chamfer=1),
                    dict(x=(20, 40), z=(13, 22), section='box', half=1.5),
                    dict(x=(38, 57), z=(13, 36), section='box', half=3.5, chamfer=1)],
          length_m=0.217, hud=[(5150, 5195)],
          grip=dict(x=(42, 56), y=(-3, 3), z=(22, 36)), trigger=dict(x=(30, 36), z=(16, 20)), muzzle=dict(x=(0, 2), z=(3, 10)),
          sights=dict(front=dict(x=(2, 5), z=(0, 1)), rear=dict(x=(44, 48), z=(0, 1))))
