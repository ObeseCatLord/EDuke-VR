"""A.W.O.L. Beretta 92 (cur_w 1; loadout icon 5600, 58 x 37; HUD 5150-5195). Traced from the icon; the slide and
frame 8 wide, the grip 7. Sights: the front blade and the rear notch, level with the slide.Moving parts follow the HUD tiles: the slide runs back with each shot (5151-5154, 5161-5164) and stays back on an
empty magazine (5158 / 5168) and through the reload; the magazine drops (5174-5175), is gone (5176-5180) and a
new one goes in (5181-5184); the slide is racked (5187-5190).
"""
CONTRACT = 'pistol'
from importlib.util import spec_from_file_location, module_from_spec
from pathlib import Path
_s = spec_from_file_location('awol_gun', Path(__file__).with_name('_gun.py')); G = module_from_spec(_s); _s.loader.exec_module(G)


def build(m):
    G.gun(m, 5600, [dict(x=(0, 57), z=(0, 13), section='box', half=4, chamfer=1),
                    dict(x=(20, 40), z=(13, 22), section='box', half=1.5),
                    dict(x=(38, 57), z=(13, 36), section='box', half=3.5, chamfer=1)],
          frames=[(5151, 5151, 2), (5152, 5153, 1), (5154, 5154, 2), (5158, 5158, 3), (5161, 5161, 2), (5162, 5163, 1), (5164, 5164, 2),
                  (5168, 5168, 3), (5174, 5175, 4), (5176, 5180, 5), (5181, 5184, 6), (5187, 5190, 7)],
          length_m=0.217, hud=[(5150, 5195)],
          grip=dict(x=(42, 56), y=(-3, 3), z=(22, 36)), trigger=dict(x=(30, 36), z=(16, 20)), muzzle=dict(x=(0, 2), z=(3, 10)),
          irons=dict(front=dict(x=(2, 3), top=0), rear=dict(x=(46, 48), top=0), depth=2, zero_m=15))
    # moving parts: the slide (the upper band) and the magazine (the core of the grip)
    m.assign('slide', (0, 52), (-9, 9), (-2, 7))
    m.assign('mag', (44, 50), (-1, 1), (15, 36))
    back = dict(move=(7, 0, 0))
    G.poses(m, {1: {'slide': back}, 2: {'slide': dict(move=(3, 0, 0))}, 3: {'slide': back},
                4: {'slide': back, 'mag': dict(move=(1, 0, 8))}, 5: {'slide': back, 'mag': dict(hide=True)},
                6: {'slide': back, 'mag': dict(move=(1, 0, 8))}, 7: {'slide': back}})
