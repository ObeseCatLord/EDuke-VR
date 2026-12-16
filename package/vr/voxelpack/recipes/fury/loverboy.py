"""Ion Fury's Loverboy (weapon 1; voxel 210_LOVERBOY of fury.grp, 121 x 21 x 40; HUD 6912-6929). A long-barrelled
revolver. Ion Fury's own pickup voxel; on it: the cylinder as a moving part, which swings out to the left on its
crane for the reload (HUD 6918-6921, 6925-6929: open, the cases drop, empty). Trigger hand on the raked wooden grip.
tag_hammer marks the hammer spur (the off hand fans it).
"""
CONTRACT = 'pistol'
RELEASE = True      # done: see the ledger (spritematch, validate, hold checked offline)
from importlib.util import spec_from_file_location, module_from_spec
from pathlib import Path
_s = spec_from_file_location('fury_gun', Path(__file__).with_name('_gun.py')); G = module_from_spec(_s); _s.loader.exec_module(G)


def build(m):
    G.gun(m, '210_LOVERBOY', length_m=0.52, hud=[(6912, 6921), (6925, 6929)], frames=[(6918, 6921, 10), (6925, 6929, 10)],
          parts=[('cylinder', (70, 89), (-12, 12), (9, 22))],
          trigger=dict(x=(95, 97), y=(-2, 2), z=(22, 25)),
          hold=dict(fist=dict(r=0.021, half=0.01), fit_index=True, palm_sink=0.007, slide_up=-0.019),
          grip=dict(x=(102, 116), y=(-2, 2), z=(20, 36)), grip_axis=(0.7, 1.0),
          muzzle=dict(x=(0, 2), z=(2, 9)))
    G.poses(m, {10: {'cylinder': dict(move=(0, 9, 2))}})   # frame 10: a contract frame without the muzzle flash
    # the hammer spur on the rear top of the frame behind the cylinder (a 3-voxel-wide fin rising to z 3; it never
    # moves): tag_hammer, where the off hand fans the hammer
    m.mark('hammer', x=(98, 102), y=(-1, 1), z=(3, 6))
