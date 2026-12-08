"""Alien Armageddon: Shelly's pistol (family shelly_pistol; HUD 7680-7685, pickup 7678).

A chrome Desert Eagle: the fixed barrel with its triangular section and top rib, the wider slide behind the
chamber step with serrations, the black safety lever and the black rear sight (two white dots), a large bore,
the black frame with the deep dust cover block ahead of the trigger guard, hammer, beavertail and a fat black
rubber grip. All original parts (parts/shelly_pistol_gun.vox, drawn by parts/src/shelly_pistol.py);
proportions follow AA's pickup voxel 7678_pistolS at half its resolution, none of its voxels are used.
"""

AAVOX = '7678_pistolS'   # AA's own pickup voxel (recipes/aa/_aavox.py); by_hand() without the AA install
RELEASE = True      # done (2026-12-08): grip, HUD-tile frames, casing, handle checked in the model viewer (ledger)
from importlib.util import spec_from_file_location as _sffl, module_from_spec as _mfs
from pathlib import Path as _P
_s = _sffl('aa_aavox', _P(__file__).with_name('_aavox.py')); A = _mfs(_s); _s.loader.exec_module(A)



def by_hand(m):
    m.part('shelly_pistol_gun')
    m.mark('grip', x=(27, 39), y=(-2, 2), z=(9, 23))
    m.mark('trigger', x=(24, 25), z=(8, 10))
    m.mark('muzzle', x=(0, 2), z=(1, 5))


def build(m):
    # AA's own pickup voxel (80 x 12 x 46), a Desert Eagle: slide x 0-78 / z 0-12, grip x 54-75 / z 22-45 behind
    # the trigger guard, the magazine's base at the grip's foot.
    # HUD (weapons_hud.CON draw_shelly_weapons, PISTOL_WEAPON): 7680 idle, 7681 shot (counters 2-3), 7682-7684 the
    # recovery (4, 5, 6), 7685 the reload (10-34, the gun swung off and back by the free hand). Frames: fire_05 the
    # slide back (7681), fire_06 half back (7682), fire_07 the magazine out (7685); the hands never move.
    if not A.aavox(m, AAVOX,
                   marks=dict(grip=dict(x=(55, 74), y=(-4, 4), z=(23, 44)), support=None, trigger=dict(x=(44, 47), z=(19, 25)),
                              muzzle=dict(x=(0, 2), z=(1, 9)), casing=dict(x=(48, 58), y=(-6, -5), z=(2, 7))),
                   grip_axis=(0.3, 1.0),
                   parts=[('slide', (0, 79), (-6, 6), (0, 12)), ('mag', (55, 74), (-6, 6), (38, 45))],
                   hud=[(7680, 7685)], frames=[(7681, 7681, 5), (7682, 7682, 6), (7685, 7685, 7)],
                   poses={5: {'slide': dict(move=(5, 0, 0))}, 6: {'slide': dict(move=(2, 0, 0))}, 7: {'mag': dict(hide=True)}}):
        by_hand(m)
