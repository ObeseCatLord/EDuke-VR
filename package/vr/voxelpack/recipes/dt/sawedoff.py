"""Demon Throne: the gunslinger's sawed-off double barrel (weapon 2; voxel michaelvoxels/SAWED-OFF.KVX, 71 x 9 x 21,
pickup 28; HUD 352-368). The cut-down wooden stock curves into a pistol grip (x 52-64) the trigger hand closes on;
the off hand under the fore-end. HUD (WGR2HUD.CON, currentweapon 2, gunframe 352-368): 352 idle, 353 shot (351, the shared
muzzle flash of weapons 1-3, is left unmapped), 354-367 broken open while the shells go in, 368 the barrels close up. Frame fire_06: the barrels dropped
open 25 degrees about the hinge (x 41); the hands never move. No casing (pulled by hand)."""
CONTRACT = 'shotgun'
RELEASE = True      # done (2026-12-08): grip, HUD-tile frames, casing checked in the model viewer (ledger)
from importlib.util import spec_from_file_location, module_from_spec
from pathlib import Path
_s = spec_from_file_location('dt_gun', Path(__file__).with_name('_gun.py')); G = module_from_spec(_s); _s.loader.exec_module(G)


def build(m):
    G.gun(m, 'SAWED-OFF', length_m=0.60, hud=[(352, 368)],
          grip=dict(x=(52, 64), y=(-4, 4), z=(9, 19)), grip_axis=(0.5, 1.0), trigger=dict(x=(46, 49), z=(9, 12)),
          muzzle=dict(x=(0, 2), z=(1, 7)), support=dict(x=(22, 38), z=(6, 10)), support_hold=dict(kind='cradle'),
          parts=[('barrels', (0, 40), (-4, 4), (0, 9))],
          frames=[(354, 367, 6)], poses={6: {'barrels': dict(rot=('y', 25.0, (41.0, 0.0, 8.0)))}})
