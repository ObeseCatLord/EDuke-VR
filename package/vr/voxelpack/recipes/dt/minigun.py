"""Demon Throne: the gunslinger's minigun (weapon 3; voxel michaelvoxels/MACHINEGUN.KVX, 112 x 30 x 50, pickup 22;
HUD 2536-2540). Six barrels at the front (x 0-45 round y 0 / z 21), the copper housing, the ammo belt hanging from
it, the rear spade handle (the trigger hand on its rear bar, x 100-110) and the lower handle under the barrels for the
off hand. HUD (WGR2HUD.CON, currentweapon 3): 2536 idle, 2537-2540 the barrels spinning. Frames fire_05..08: the
cluster turned 15 / 30 / 45 / 60 degrees (six barrels); the hands never move. Cases from the right of the housing."""
CONTRACT = 'chaingun'
RELEASE = True      # done (2026-12-08): grip, HUD-tile frames, casing checked in the model viewer (ledger)
from importlib.util import spec_from_file_location, module_from_spec
from pathlib import Path
_s = spec_from_file_location('dt_gun', Path(__file__).with_name('_gun.py')); G = module_from_spec(_s); _s.loader.exec_module(G)


def build(m):
    spin = lambda k: {'barrels': dict(rot=('x', 15.0 * k, (0.0, 0.0, 21.0)))}
    G.gun(m, 'MACHINEGUN', length_m=1.00, hud=[(2536, 2540)],
          grip=dict(x=(100, 110), y=(-4, 4), z=(6, 20)), grip_axis=(0.15, 1.0),
          muzzle=dict(x=(0, 2), z=(12, 30)), support=dict(x=(25, 55), z=(34, 42)), support_hold=dict(kind='cradle'),
          casing=dict(x=(60, 70), y=(-15, -14), z=(14, 20)), parts=[('barrels', (0, 45), (-12, 12), (10, 32))],
          frames=[(2537 + k, 2537 + k, 5 + k) for k in range(4)], poses={5 + k: spin(k + 1) for k in range(4)})
