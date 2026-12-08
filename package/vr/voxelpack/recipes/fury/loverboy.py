"""Ion Fury's Loverboy (weapon 1; voxel 210_LOVERBOY of fury.grp, 121 x 21 x 40; HUD 6912-6929). A long-barrelled
revolver. Ion Fury's own pickup voxel; on it: the cylinder as a moving part, which swings out to the left on its
crane for the reload (HUD 6918-6921, 6925-6929: open, the cases drop, empty). Trigger hand on the raked wooden grip.
"""
CONTRACT = 'pistol'
RELEASE = True      # done: see the ledger (spritematch, validate, hold checked offline)
from importlib.util import spec_from_file_location, module_from_spec
from pathlib import Path
_s = spec_from_file_location('fury_gun', Path(__file__).with_name('_gun.py')); G = module_from_spec(_s); _s.loader.exec_module(G)


def build(m):
    G.gun(m, '210_LOVERBOY', length_m=0.40, hud=[(6912, 6921), (6925, 6929)], frames=[(6918, 6921, 2), (6925, 6929, 2)],
          parts=[('cylinder', (70, 89), (-12, 12), (9, 22))],
          grip=dict(x=(102, 116), y=(-2, 2), z=(20, 36)), grip_axis=(0.7, 1.0),
          muzzle=dict(x=(0, 2), z=(2, 9)))
    G.poses(m, {2: {'cylinder': dict(move=(0, 9, 2))}})
