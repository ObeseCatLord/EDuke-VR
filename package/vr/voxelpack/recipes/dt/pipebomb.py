"""Demon Throne: the spiked pipe bomb (weapon 5; voxel michaelvoxels/PIPEBOMB.KVX, 77 x 27 x 27, pickup 26; HUD
2573-2575, Duke's tile numbers). Held round its middle like Duke's pipe bomb (upright); nothing moves, it is thrown."""
CONTRACT = 'pipebomb'
RELEASE = True      # done (2026-12-08): grip, HUD-tile frames, casing checked in the model viewer (ledger)
from importlib.util import spec_from_file_location, module_from_spec
from pathlib import Path
_s = spec_from_file_location('dt_gun', Path(__file__).with_name('_gun.py')); G = module_from_spec(_s); _s.loader.exec_module(G)


def build(m):
    G.gun(m, 'PIPEBOMB', length_m=0.22, hud=[(2573, 2575)],
          grip=dict(x=(26, 50)), muzzle=dict(x=(0, 2)), extra=dict(upright=True, flash=False))
