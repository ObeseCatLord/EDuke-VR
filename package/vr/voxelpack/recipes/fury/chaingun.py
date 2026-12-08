"""Ion Fury's Chaingun (weapon 4; voxel 221_MINIGUN of fury.grp, 145 x 50 x 40; HUD 6034 with its barrel and belt
overlays 6035-6048). A heavy rotary gun. Ion Fury's own pickup voxel, which has no grip (HUD 6034 puts the free hand
on the top handle and the trigger hand low at the rear, out of the picture): the rear grip is hand-modelled, a raked
handle under the receiver's rear in the pickup's own dark metal (palette indices sampled from pickup 221). Casings
leave the right flank behind the belt. The off hand stays at its controller for now (the top handle runs along the
gun, which the support poses do not cover yet). No moving parts (the HUD's spinning barrels are overlays).
"""
CONTRACT = 'chaingun'
RELEASE = True      # done: see the ledger (spritematch, validate, hold checked offline)
from importlib.util import spec_from_file_location, module_from_spec
from pathlib import Path
_s = spec_from_file_location('fury_gun', Path(__file__).with_name('_gun.py')); G = module_from_spec(_s); _s.loader.exec_module(G)


def build(m):
    # the barrels' axis is at y 28.5 of the 50 wide voxel (the belt and the cables stick out to the sides)
    G.gun(m, '221_MINIGUN', length_m=1.0, hud=[(6034, 6048)], voxel_y=28,
          grip=dict(x=(122, 136), y=(-2, 2), z=(40, 54)), grip_axis=(0.3, 1.0),
          muzzle=dict(x=(0, 2), z=(11, 36)), casing=dict(x=(116, 126), y=(-16, -11), z=(18, 30)))
    m.material('cgmetal', [1, 3, 5, 6, 8, 10, 13])                     # pickup 221's metal, dark to light
    for z in range(33, 57):                                            # the rear grip under the receiver, raked back
        m.cyl('z', (126 + (z - 36) * 0.3, 0), 3.4, (z, z), 'cgmetal')
    for z in range(41, 56, 3):
        m.paint((125 + int((z - 36) * 0.3), 131 + int((z - 36) * 0.3)), (-4, 4), (z, z), 'cgmetal', shade=1)   # finger grooves
    m.option(support_hold=False)
