"""Demon Throne: the gunslinger's two revolvers (weapon 11; voxel michaelvoxels/PISTOLS.KVX, 66 x 25 x 36, pickup 32;
HUD 2680-2686 and 5434 / 5435). The pickup is the pair side by side (y +9 / -9): the trigger hand takes the right
revolver's grip, the off hand the left one's, level with it (hold_note), as the HUD draws one in each hand. HUD
(WGR2HUD.CON, currentweapon 11): 2680 idle, 2681 hammer back, 2682-2686 the shot and recovery: the cylinders are
not separate in the voxel at this size; every tile is `rest`. No casing (revolvers)."""
CONTRACT = 'pistol'
RELEASE = True      # done (2026-12-08): grip, HUD-tile frames, casing checked in the model viewer (ledger)
from importlib.util import spec_from_file_location, module_from_spec
from pathlib import Path
_s = spec_from_file_location('dt_gun', Path(__file__).with_name('_gun.py')); G = module_from_spec(_s); _s.loader.exec_module(G)


def build(m):
    G.gun(m, 'PISTOLS', length_m=0.32, hud=[(2680, 2686), (5434, 5435)],
          grip=dict(x=(46, 60), y=(-12, -5), z=(16, 34)), grip_axis=(0.4, 1.0),
          muzzle=dict(x=(0, 2), z=(3, 12)), support=dict(x=(46, 60), y=(5, 12), z=(16, 34)), support_hold=dict(kind='peg'),
          note='two revolvers side by side: each hand on its own grip, level with the other (HUD 2680-2686)')
