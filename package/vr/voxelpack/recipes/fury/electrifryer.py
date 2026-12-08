"""Ion Fury's Electrifryer (weapon 0; voxel 209_BATON of fury.grp, 126 x 10 x 35; HUD 6983-6996). A shock tonfa: a
long striped shaft with a side handle standing up from it. Ion Fury's own pickup voxel. Held as HUD 6987 holds it:
the fist round the side handle, the shaft along under the fist, its long end forward (the shocks leave its tip). No
swing animation (the immersive melee is the engine's).
"""
CONTRACT = 'pistol'
RELEASE = True      # done: see the ledger (spritematch, validate, hold checked offline)
from importlib.util import spec_from_file_location, module_from_spec
from pathlib import Path
_s = spec_from_file_location('fury_gun', Path(__file__).with_name('_gun.py')); G = module_from_spec(_s); _s.loader.exec_module(G)


def build(m):
    G.gun(m, '209_BATON', length_m=0.62, hud=[(6986, 6996)],
          grip=dict(x=(84, 92), y=(-3, 3), z=(3, 20)), grip_axis=(0.0, 1.0), hold=dict(fist={}, slide_up=-0.025),   # the fist down on the shaft
          muzzle=dict(x=(0, 2), z=(22, 31)),
          note='a tonfa: the fist round its side handle, the shaft under the fist pointing forward')
    m.option(flash=False)
