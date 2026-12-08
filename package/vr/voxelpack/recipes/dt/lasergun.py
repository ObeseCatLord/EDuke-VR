"""Demon Throne: the gunslinger's laser rifle (weapon 9, FREEZE_WEAPON: the pickup PLASMASPRITE 24 gives it,
WGR2ITEMS.CON; voxel michaelvoxels/LASERGUN.KVX, 94 x 23 x 29; HUD 3547-3553). Blue tubes along the top, the blue cell pack under the middle (x 42-55), the pistol grip
behind it (x 60-70), the stock. HUD (WGR2HUD.CON, currentweapon 9): 3547-3553 the barrel's coils lit by the charge; lights,
nothing moves, every tile is `rest`. No casing (energy)."""
CONTRACT = 'freezer'
RELEASE = True      # done (2026-12-08): grip, HUD-tile frames, casing checked in the model viewer (ledger)
from importlib.util import spec_from_file_location, module_from_spec
from pathlib import Path
_s = spec_from_file_location('dt_gun', Path(__file__).with_name('_gun.py')); G = module_from_spec(_s); _s.loader.exec_module(G)


def build(m):
    G.gun(m, 'LASERGUN', length_m=0.85, hud=[(3547, 3553)],
          grip=dict(x=(60, 70), y=(-4, 4), z=(17, 28)), grip_axis=(0.35, 1.0), trigger=dict(x=(56, 58), z=(16, 20)),
          muzzle=dict(x=(0, 2), z=(2, 14)), support=dict(x=(10, 35), z=(12, 18)), support_hold=dict(kind='cradle'))
