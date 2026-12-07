"""Ion Fury's Loverboy (weapon 1; pickup 210, 121 x 40; HUD 6912-6929). A long-barrelled revolver: a round barrel
with an under-lug and a top rib, a fat six-shot cylinder, the frame with its hammer, a raked wooden grip.
Traced from the pickup; widths: barrel 9, cylinder 17, frame 9, grip 8 (as the game's own pickup voxel).

Moving parts follow the HUD tiles: the cylinder swings out to the left on its crane for the reload (6918-6921,
6925-6929: open, the cases drop, empty); nothing else moves (the hammer is too small to read).
"""
CONTRACT = 'pistol'
RELEASE = True      # done: spritematch 1.00 / 1.00, validate ok, hold yaw 0 pitch 0, thumb wrapped (offline)
from importlib.util import spec_from_file_location, module_from_spec
from pathlib import Path
_s = spec_from_file_location('fury_gun', Path(__file__).with_name('_gun.py')); G = module_from_spec(_s); _s.loader.exec_module(G)


def build(m):
    G.gun(m, 210, [dict(x=(70, 89), z=(7, 23), section='round', half=8, group='cylinder'),
                   dict(x=(97, 120), z=(13, 39), section='box', half=4, chamfer=2, small=2),     # the grip
                   dict(x=(0, 69), section='round', half=4.5, small=2.5),                        # barrel, under-lug, rib
                   dict(x=(68, 100), section='box', half=4.5, chamfer=1, small=2)],              # frame, hammer, guard
          length_m=0.40, hud=[(6912, 6929)], frames=[(6918, 6921, 2), (6925, 6929, 2)],
          grip=dict(x=(102, 116), y=(-2, 2), z=(20, 36)), grip_axis=(0.7, 1.0),
          muzzle=dict(x=(0, 2), z=(2, 9)))
    G.poses(m, {2: {'cylinder': dict(move=(0, 9, 2))}})
