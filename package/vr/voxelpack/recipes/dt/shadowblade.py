"""Demon Throne: the knight's shadow blade (weapon 1 of character 1; no voxel; pickup NECROSWORD 18, 25 x 100; HUD
6737-6743). A black serrated sword: the curved blade notched along its back, a bone-and-leather guard (the skull with
curling horns of HUD 6738-6740), a dark wrapped handle with gold rings. The pickup traced (_gun.melee: the sprite
turned blade forward, its red pickup glow peeled): the blade a flat slab 3 voxels thick, the guard round and wider,
the handle round. HUD (barbweapdisplay, currentweapon 1): 6737 / 6743 idle, 6738-6742 the swing (the whole sword
moves; the hands never move): all at rest."""
CONTRACT = 'pistol'
RELEASE = True      # done (2026-12-08): pickup traced with hand-set sections, held point-up, HUD tiles (knight's hands)
from importlib.util import spec_from_file_location, module_from_spec
from pathlib import Path
_s = spec_from_file_location('dt_gun', Path(__file__).with_name('_gun.py')); G = module_from_spec(_s); _s.loader.exec_module(G)


def build(m):
    G.melee(m, 18, [dict(x=(0, 57), section='box', half=1.0),
                    dict(x=(58, 73), section='round', half=3.0),
                    dict(x=(74, 98), section='round')],
            grip=dict(x=(75, 92), y=(-2, 2), z=(8, 14)), length_m=0.56, hud=[(6737, 6743)])
