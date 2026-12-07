"""Ion Fury's Disperser (weapon 2; pickup 224, 135 x 48; HUD 5954-5976). A revolving-drum combat shotgun: a thick
barrel over a magazine tube with a vertical fore grip under it, the fat drum of shells (its red and orange rings),
the rear receiver and a raked pistol grip. Traced from the pickup; widths: barrel 11, fore grip 7, drum 27,
receiver 11, grip 9 (as the game's own pickup voxel).

The HUD's reload (5965-5976) shows the free hand feeding shells into the drum with nothing on the gun moving
visibly, so the model has no moving parts; the trigger hand holds the pistol grip, the off hand the fore grip.
"""
CONTRACT = 'shotgun'
RELEASE = True      # done: spritematch 1.00 / 1.00, validate ok, hold yaw 0 pitch 0.2, thumb wrapped; off hand on the fore grip (offline)
from importlib.util import spec_from_file_location, module_from_spec
from pathlib import Path
_s = spec_from_file_location('fury_gun', Path(__file__).with_name('_gun.py')); G = module_from_spec(_s); _s.loader.exec_module(G)


def build(m):
    G.gun(m, 224, [dict(x=(22, 38), z=(25, 48), section='box', half=3.5, chamfer=1),                   # fore grip
                   dict(x=(108, 134), z=(24, 47), section='box', half=4.5, chamfer=2),                 # pistol grip
                   dict(x=(58, 100), z=(3, 41), section='round', half=13),                             # the drum
                   dict(x=(0, 57), section='round', half=5, small=3.5),                                # barrel, magazine tube
                   dict(x=(99, 134), section='box', half=5, chamfer=1, small=3)],                      # rear receiver
          length_m=0.80, hud=[(5954, 5976)],
          grip=dict(x=(114, 128), y=(-2, 2), z=(30, 45)), grip_axis=(0.55, 1.0),
          muzzle=dict(x=(0, 2), z=(8, 17)),
          support=dict(x=(25, 35), z=(28, 44)), support_hold=dict(kind='peg'))
