"""Demon Throne: the knight's Armageddon sword (weapon 6 of character 1; no voxel; pickup SWORDSPRITE 14, 32 x 110; HUD
6751-6759). A long dark sword: a broad blade with a gold-runed fuller, a gold crossguard with a leather-bound centre,
a wrapped grip and a ringed eye pommel (the green flames of the HUD frames are the spell, not the sword). The pickup
traced (_gun.melee: the sprite is drawn point-down, turned tip forward; its green pickup glow peeled): the blade a flat
slab, the guard and pommel round, the grip round. HUD (currentweapon 6): 6751 / 6757 idle, 6752-6756 the swing,
6758 / 6759 the blade alone: all at rest; the hands never move."""
CONTRACT = 'pistol'
RELEASE = True      # done (2026-12-08): pickup traced with hand-set sections, held point-up, HUD tiles (knight's hands)
from importlib.util import spec_from_file_location, module_from_spec
from pathlib import Path
_s = spec_from_file_location('dt_gun', Path(__file__).with_name('_gun.py')); G = module_from_spec(_s); _s.loader.exec_module(G)


def build(m):
    G.melee(m, 14, [dict(x=(0, 80), section='box', half=1.5, chamfer=1),
                    dict(x=(81, 91), section='round', half=3.0),
                    dict(x=(92, 108), section='round')],
            grip=dict(x=(91, 100), y=(-2, 2), z=(11, 18)), length_m=0.75, hud=[(6751, 6759)], rot=-1)
