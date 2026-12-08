"""Demon Throne: the gunslinger's pump shotgun (weapon 1; voxel michaelvoxels/SHOTGUN.KVX, 94 x 6 x 20, pickup 21;
HUD 5453-5464). A straight-stocked pump gun: the trigger hand on the stock's wrist (x 62-71), the off hand on the pump
(x 28-48). HUD (WGR2HUD.CON dukeweapdisplay, currentweapon 1): 5458 idle, 5460-5463 the pump stroke on the reload
(counters 10-21: back, further, fully back, returning), 5453-5455 the slug loaded by hand (nothing on the gun moves).
Frames fire_05..08: the pump 3 / 6 / 9 / 4 voxels back; the hands never move. Casing from the right of the receiver."""
CONTRACT = 'shotgun'
RELEASE = True      # done (2026-12-08): grip, HUD-tile frames, casing checked in the model viewer (ledger)
from importlib.util import spec_from_file_location, module_from_spec
from pathlib import Path
_s = spec_from_file_location('dt_gun', Path(__file__).with_name('_gun.py')); G = module_from_spec(_s); _s.loader.exec_module(G)


def build(m):
    G.gun(m, 'SHOTGUN', length_m=0.95, hud=[(5453, 5464)],
          grip=dict(x=(62, 71), y=(-3, 3), z=(5, 12)), grip_axis=(0.6, 1.0), trigger=dict(x=(58, 61), z=(7, 10)),
          muzzle=dict(x=(0, 2), z=(1, 5)), support=dict(x=(28, 48), z=(4, 9)), support_hold=dict(kind='cradle'),
          casing=dict(x=(52, 58), y=(-3, -2), z=(2, 5)), parts=[('pump', (26, 50), (-3, 3), (4, 10))],
          frames=[(5460, 5460, 5), (5461, 5461, 6), (5462, 5462, 7), (5463, 5463, 8)],
          poses={5: {'pump': dict(move=(3, 0, 0))}, 6: {'pump': dict(move=(6, 0, 0))}, 7: {'pump': dict(move=(9, 0, 0))},
                 8: {'pump': dict(move=(4, 0, 0))}})
