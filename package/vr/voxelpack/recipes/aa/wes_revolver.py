"""Alien Armageddon: Wes's revolver (family wes_revolver; HUD 19684-19688, pickup 19681).

A huge silver hand cannon: a slab barrel (the bore tube on top, a deeper and wider underlug with vent slots, a
keel), the long serrated rib of HUD 19687 along the top, a fat fluted cylinder nine voxels across with the
orange cartridge rims showing at its back, a top strap with the black rear sight block, the recoil shield and
hammer the HUD shows from behind, a trigger guard, and a raked dark walnut grip with a silver butt cap.
All original parts (parts/wes_revolver_*.vox, drawn by parts/src/wes_revolver.py). AA's pickup voxel
19681_Wes_gun (71 long: 0.0049 m per voxel as it is, 0.0097 at half resolution) fits the pack's density at
neither scale, so it was redrawn 48 long after it; none of its voxels are used.
"""

AAVOX = '19681_Wes_gun'   # AA's own pickup voxel (recipes/aa/_aavox.py); by_hand() without the AA install
from importlib.util import spec_from_file_location as _sffl, module_from_spec as _mfs
from pathlib import Path as _P
_s = _sffl('aa_aavox', _P(__file__).with_name('_aavox.py')); A = _mfs(_s); _s.loader.exec_module(A)



def by_hand(m):
    m.part('wes_revolver_barrel')
    m.part('wes_revolver_frame')
    m.part('wes_revolver_grip')
    m.mark('grip', x=(34, 47), y=(-2, 2), z=(16, 30))
    m.mark('trigger', x=(29, 30), z=(16, 18))
    m.mark('muzzle', x=(0, 2), z=(2, 8))


def build(m):
    if not A.aavox(m, AAVOX):
        by_hand(m)
