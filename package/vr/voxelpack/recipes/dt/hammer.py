"""Demon Throne: the knight's war hammer (weapon 2 of character 1; no voxel; pickup HAMMERSPRITE 19, 47 x 88; HUD
6731-6735). A black iron hammer: a square head with a spike on its face and banded ends, a long iron haft with a
leather wrap and a steel pommel collar. The pickup traced (_gun.melee): the head a square-sectioned block as deep as
it is wide, the haft round. HUD (currentweapon 2): 6732 idle, 6731-6735 the swing (8919 the glow of the charged blow,
not the hammer): all at rest; the hands never move."""
CONTRACT = 'pistol'
RELEASE = True      # done (2026-12-08): pickup traced with hand-set sections, held point-up, HUD tiles (knight's hands)
from importlib.util import spec_from_file_location, module_from_spec
from pathlib import Path
_s = spec_from_file_location('dt_gun', Path(__file__).with_name('_gun.py')); G = module_from_spec(_s); _s.loader.exec_module(G)


def build(m):
    G.melee(m, 19, [dict(x=(0, 7), section='round'),
                    dict(x=(8, 27), section='box', half=9.0, chamfer=3),
                    dict(x=(28, 86), section='round')],
            grip=dict(x=(52, 74), y=(-3, 3), z=(18, 26)), length_m=0.62, hud=[(6731, 6735)])
