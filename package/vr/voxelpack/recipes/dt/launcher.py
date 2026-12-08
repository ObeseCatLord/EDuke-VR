"""Demon Throne: the gunslinger's rocket launcher (weapon 4; voxel michaelvoxels/RLAUNCER.KVX, 115 x 23 x 33, pickup
23; HUD 2544-2547). A camouflaged tube with a pistol grip under its middle (x 54-63) and a fore grip ahead of it.
HUD (WGR2HUD.CON, currentweapon 4): 2544 idle, 2545-2547 the launch blast: nothing on the tube moves, every tile is
`rest`. No casing."""
CONTRACT = 'rpg'
RELEASE = True      # done (2026-12-08): grip, HUD-tile frames, casing checked in the model viewer (ledger)
from importlib.util import spec_from_file_location, module_from_spec
from pathlib import Path
_s = spec_from_file_location('dt_gun', Path(__file__).with_name('_gun.py')); G = module_from_spec(_s); _s.loader.exec_module(G)


def build(m):
    G.gun(m, 'RLAUNCER', length_m=1.00, hud=[(2544, 2547)],
          grip=dict(x=(54, 63), y=(-4, 4), z=(21, 32)), grip_axis=(0.25, 1.0),
          muzzle=dict(x=(0, 2), z=(2, 20)), support=dict(x=(14, 26), z=(19, 27)), support_hold=dict(kind='cradle'))
