"""Demon Throne: the eye trip mine (weapon 8; voxel michaelvoxels/TRIPMINE.KVX, 47 x 25 x 24, pickup 27; HUD
2563-2565, the hand that places it). Held round its middle; nothing moves (it is placed)."""
CONTRACT = 'tripbomb'
RELEASE = True      # done (2026-12-08): grip, HUD-tile frames, casing checked in the model viewer (ledger)
from importlib.util import spec_from_file_location, module_from_spec
from pathlib import Path
_s = spec_from_file_location('dt_gun', Path(__file__).with_name('_gun.py')); G = module_from_spec(_s); _s.loader.exec_module(G)


def build(m):
    G.gun(m, 'TRIPMINE', length_m=0.16, hud=[(2563, 2565)],
          grip=dict(x=(14, 32)), muzzle=dict(x=(0, 2)), extra=dict(upright=True, flash=False))
