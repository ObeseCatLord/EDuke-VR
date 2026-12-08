"""Alien Armageddon: Shelly's pistol (family shelly_pistol; HUD 7680-7685, pickup 7678).

A chrome Desert Eagle: the fixed barrel with its triangular section and top rib, the wider slide behind the
chamber step with serrations, the black safety lever and the black rear sight (two white dots), a large bore,
the black frame with the deep dust cover block ahead of the trigger guard, hammer, beavertail and a fat black
rubber grip. All original parts (parts/shelly_pistol_gun.vox, drawn by parts/src/shelly_pistol.py);
proportions follow AA's pickup voxel 7678_pistolS at half its resolution, none of its voxels are used.
"""

AAVOX = '7678_pistolS'   # AA's own pickup voxel (recipes/aa/_aavox.py); by_hand() without the AA install
from importlib.util import spec_from_file_location as _sffl, module_from_spec as _mfs
from pathlib import Path as _P
_s = _sffl('aa_aavox', _P(__file__).with_name('_aavox.py')); A = _mfs(_s); _s.loader.exec_module(A)



def by_hand(m):
    m.part('shelly_pistol_gun')
    m.mark('grip', x=(27, 39), y=(-2, 2), z=(9, 23))
    m.mark('trigger', x=(24, 25), z=(8, 10))
    m.mark('muzzle', x=(0, 2), z=(1, 5))


def build(m):
    if not A.aavox(m, AAVOX):
        by_hand(m)
