"""Ion Fury's Chaingun (weapon 4; pickup 221, 145 x 54; HUD 6034 with its barrel and belt overlays 6035-6048).
A heavy rotary gun: a cluster of barrels in front, the big receiver with the ammunition belt running into it
(the orange cartridges), a sight block and carry handle on top. Traced from the pickup; widths: barrel cluster 25,
receiver 23, top block 7 (as the game's own pickup voxel).

The pickup shows no grip (HUD 6034 puts the free hand on the top handle and the trigger hand low at the rear,
out of the picture), so the rear grip is hand-modelled: a raked handle under the receiver's rear in the pickup's
own dark metal (palette indices sampled from pickup 221). The off hand is left at its controller for now: the
top handle runs along the gun, which the support poses (bar / cradle / peg) do not cover yet.
No moving parts: the HUD's spinning barrels and belt are overlays, not shown in the model.
"""
CONTRACT = 'chaingun'
RELEASE = True      # done: spritematch 0.98 / 1.00 (the hand-modelled grip below the sprite), validate ok, hold yaw 0 pitch 0.3, thumb wrapped (offline); no off-hand pose yet
from importlib.util import spec_from_file_location, module_from_spec
from pathlib import Path
_s = spec_from_file_location('fury_gun', Path(__file__).with_name('_gun.py')); G = module_from_spec(_s); _s.loader.exec_module(G)


def build(m):
    G.gun(m, 221, [dict(x=(84, 106), z=(0, 16), section='box', half=3.5, chamfer=1),                   # sight block, top handle
                   dict(x=(0, 64), z=(14, 54), section='round', half=12),                              # barrel cluster
                   dict(x=(60, 144), section='box', half=11.5, chamfer=3, small=6)],                   # receiver, belt
          length_m=1.0, hud=[(6034, 6048)],
          grip=dict(x=(122, 136), y=(-2, 2), z=(56, 68)), grip_axis=(0.3, 1.0),
          muzzle=dict(x=(0, 2), z=(18, 50)))
    m.material('cgmetal', [1, 3, 5, 6, 8, 10, 13])                     # pickup 221's metal, dark to light
    for z in range(50, 71):                                            # the rear grip, raked back
        m.cyl('z', (126 + (z - 50) * 0.3, 0), 3.4, (z, z), 'cgmetal', squash=1.0)
    for z in range(56, 70, 3):
        m.paint((125 + int((z - 50) * 0.3), 131 + int((z - 50) * 0.3)), (-4, 4), (z, z), 'cgmetal', shade=1)   # finger grooves
    m.option(support_hold=False)
