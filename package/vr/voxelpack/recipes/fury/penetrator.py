"""Ion Fury's Penetrator (weapon 3; voxel 230_SMG of fury.grp, 106 x 21 x 61; HUD 6006-6023). A compact SMG of the
Kriss Vector kind. Ion Fury's own pickup voxel; on it: the straight magazine under the front as a moving part (it
drops out on 6013-6016, is gone on 6017-6020 and goes back in on 6021-6023), the casing port on the right of the
receiver, the trigger hand on the raked pistol grip, the off hand round the magazine like a fore grip, its forearm
running down and back 30 degrees (level, it lay along the gun's left side). The off hand stays on the magazine through
the reload frames (the support pose is in the weapon frame and the magazine is the moving part).
"""
CONTRACT = 'shotgun'
RELEASE = True      # done: see the ledger (spritematch, validate, hold checked offline)
from importlib.util import spec_from_file_location, module_from_spec
from pathlib import Path
_s = spec_from_file_location('fury_gun', Path(__file__).with_name('_gun.py')); G = module_from_spec(_s); _s.loader.exec_module(G)


def build(m):
    G.gun(m, '230_SMG', length_m=0.60, hud=[(6006, 6023)], frames=[(6013, 6016, 6), (6017, 6020, 7), (6021, 6023, 8)],
          parts=[('mag', (24, 42), (-12, 12), (29, 60))],
          trigger=dict(x=(46, 48), y=(-2, 2), z=(31, 34)),
          hold=dict(fist=dict(r=0.023, half=0.014), fit_index=True, palm_sink=0.007, slide_up=0.019),
          grip=dict(x=(50, 64), y=(-2, 2), z=(32, 52)), grip_axis=(0.3, 1.0),
          muzzle=dict(x=(0, 2), z=(9, 16)), casing=dict(x=(50, 60), y=(-5, -3), z=(12, 20)),
          support=dict(x=(26, 40), z=(30, 46)), support_hold=dict(kind='peg', wrist_pitch_deg=-30.0))   # forearm down-back, clear of the gun's left side
    G.poses(m, {6: {'mag': dict(move=(0, 0, 8))}, 7: {'mag': dict(hide=True)}, 8: {'mag': dict(move=(0, 0, 4))}})   # frames past the flash (1-4)
