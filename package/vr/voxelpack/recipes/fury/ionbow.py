"""Ion Fury's Ion Bow (weapon 7; pickup 220, 137 x 38; HUD 6060-6067). A plasma crossbow: the long rail with the
glowing red bolt channel, a box under its middle, a pistol grip and a skeleton stock; at the front the bow, whose
two red limbs sweep out to the sides (the pickup sees them edge-on; HUD 6060 shows them spread, about as wide as
the gun is long; Ion Fury's own pickup voxel is 123 wide there).

The body is traced from the pickup (widths: rail 9, box 9, grip 7, stock 7); the limbs are hand-modelled after
HUD 6060: swept slabs from the riser to tips 55 voxels out on each side, in the HUD's limb reds (palette indices
sampled from HUD 6060), with a thin string from the tips back to the rail. No moving parts.
"""
CONTRACT = 'shotgun'
RELEASE = True      # done: spritematch 1.00 / 0.97, validate ok, hold yaw 0 pitch 0.2, thumb wrapped; off hand under the box (offline)
from importlib.util import spec_from_file_location, module_from_spec
from pathlib import Path
_s = spec_from_file_location('fury_gun', Path(__file__).with_name('_gun.py')); G = module_from_spec(_s); _s.loader.exec_module(G)


def build(m):
    G.gun(m, 220, [dict(x=(86, 106), z=(14, 37), section='box', half=3.5, chamfer=1),                 # pistol grip
                   dict(x=(100, 136), section='box', half=3, chamfer=1),                               # stock
                   dict(x=(50, 74), z=(17, 29), section='box', half=4.5, chamfer=1),                   # box under the rail
                   dict(x=(0, 99), section='box', half=4.5, chamfer=1, small=2.5)],                    # rail, riser, sights
          length_m=0.80, hud=[(6060, 6067)],
          grip=dict(x=(90, 102), y=(-2, 2), z=(18, 33)), grip_axis=(0.4, 1.0),
          muzzle=dict(x=(0, 2), z=(4, 14)),
          support=dict(x=(52, 72), z=(18, 28)), support_hold=dict(kind='cradle'))
    m.material('limb', [165, 167, 168, 169, 170, 171, 179])            # HUD 6060's red limbs, dark to light
    m.material('string', [2, 5, 7, 9, 10, 12, 13])
    for side in (1, -1):
        for k in range(5, 56):                                         # each limb: swept back toward its tip
            y = side * k
            x0 = 12 + (k / 55.0) ** 2 * 9
            half_h = 3 if k < 30 else 2 if k < 48 else 1                # broad flat limbs, thinner toward the tips
            m.box((int(x0), int(x0) + 3), (y, y), (7 - half_h, 7 + half_h), 'limb')
            m.paint((int(x0), int(x0) + 3), (y, y), (7, 7), 'limb', shade=6) if k % 9 == 0 else None   # glints along the limb
        tip_x = 12 + 9
        m.line((tip_x + 1, side * 55, 7), (44, side * 3, 7), 0.5, 'string')
