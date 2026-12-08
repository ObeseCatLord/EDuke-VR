"""Demon Throne: the knight's battle axe (weapon 3 of character 1; no voxel; pickup AXESPRITE 36, 46 x 90; HUD
6783-6794). A black spiked axe: the crescent blade below and the back spike above a round socket with a spike on its
face, a long haft bound with leather, a spiked steel knob at the end. The pickup traced (_gun.melee): the blade and
spikes thin slabs round a round socket, the haft round. HUD (currentweapon 3): 6783 / 6784 idle, 6785-6788 the swing,
6789-6794 the same glowing (ammo held): all at rest; the hands never move."""
CONTRACT = 'pistol'
RELEASE = True      # done (2026-12-08): pickup traced with hand-set sections, held point-up, HUD tiles (knight's hands)
from importlib.util import spec_from_file_location, module_from_spec
from pathlib import Path
_s = spec_from_file_location('dt_gun', Path(__file__).with_name('_gun.py')); G = module_from_spec(_s); _s.loader.exec_module(G)


def build(m):
    G.melee(m, 36, [dict(x=(8, 30), z=(15, 26), section='round', half=4.0),
                    dict(x=(0, 40), section='box', half=1.5, chamfer=1),
                    dict(x=(41, 77), section='round'),
                    dict(x=(78, 90), section='round')],
            grip=dict(x=(55, 76), y=(-3, 3), z=(17, 24)), length_m=0.61, hud=[(6783, 6794)])
