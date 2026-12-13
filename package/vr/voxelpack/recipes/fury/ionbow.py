"""Ion Fury's Ion Bow (weapon 7; voxel 220_CROSSBOW of fury.grp, 137 x 123 x 38, its red limbs spread; HUD
6060-6067). A plasma crossbow. Ion Fury's own pickup voxel; the string is the moving part, in two halves (each from a
limb tip to the nock at x 68): on the shot (HUD 6061) both swing forward about their limb tips until the string lies
straight between the tips, and the following tiles 6062-6067 draw it back to the nock step by step (frames 5-12, none
of them a muzzle-flash frame of the shotgun contract). Trigger hand on the pistol grip, off hand under the box in
the middle of the rail.
"""
CONTRACT = 'shotgun'
RELEASE = True      # done: see the ledger (spritematch, validate, hold checked offline)
from importlib.util import spec_from_file_location, module_from_spec
from pathlib import Path
_s = spec_from_file_location('fury_gun', Path(__file__).with_name('_gun.py')); G = module_from_spec(_s); _s.loader.exec_module(G)


def build(m):
    G.gun(m, '220_CROSSBOW', length_m=0.80, hud=[(6060, 6067)],
          trigger=dict(x=(84, 86), y=(-2, 2), z=(16, 19)),
          hold=dict(fist=dict(r=0.022, half=0.015), fit_index=True, palm_sink=0.007, slide_up=0.009),
          grip=dict(x=(90, 102), y=(-2, 2), z=(18, 33)), grip_axis=(0.4, 1.0),
          muzzle=dict(x=(0, 2), z=(4, 14)),
          support=dict(x=(52, 72), y=(-4, 4), z=(18, 28)), support_hold=dict(kind='cradle'),
          frames=[(6061, 6062, 5), (6063, 6063, 6), (6064, 6064, 7), (6065, 6065, 8), (6066, 6066, 10), (6067, 6067, 11)])
    # the string's two halves: per column, a thin box round the string's line (measured on the voxel: |y| = 45 at x 45,
    # 1.7 voxels nearer the rail a column, from the limb tips at x 37, y -+59 to the nock at x 68), clear of the rail
    # (|y| >= 3) and of the limbs (x >= 40)
    for x in range(40, 69):
        w = 45.0 - 1.7 * (x - 45)
        for side, sign in (('string_r', -1), ('string_l', 1)):
            lo, hi = sorted((sign * (w - 2.5), sign * (w + 2.5)))
            lo, hi = (max(lo, 3), hi) if sign > 0 else (lo, min(hi, -3))
            if lo <= hi:
                m.assign(side, (x, x), (int(round(lo)), int(round(hi))), (3, 12))
    TIP = 30.0                                          # degrees: the half's turn from drawn to straight
    pose = lambda f: {'string_l': dict(rot=('z', -TIP * f, (37.0, 59.0, 8.0))),
                      'string_r': dict(rot=('z', TIP * f, (37.0, -59.0, 8.0)))}
    G.poses(m, {5: pose(1.0), 6: pose(0.8), 7: pose(0.6), 8: pose(0.4), 10: pose(0.2), 11: pose(0.0)})
