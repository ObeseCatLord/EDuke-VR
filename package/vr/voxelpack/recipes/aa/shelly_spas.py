"""Alien Armageddon: Shelly's SPAS-12 (HUD 7700-7705, pickup 7707).

The stockless SPAS-12 of the HUD frames: a round barrel over a round magazine tube, the long weathered heat
shield with its two rows of oval slots over the barrel, a ribbed pump under it, a slab receiver with the
ejection port on the right and a black pistol grip at the very rear. All original parts (parts/aa_spas_*.vox,
drawn by parts/src/aa_spas.py); AA's pickup voxel 7707_Spas-12 (a 12-voxel slab) was used as reference only;
nothing from Voxel Duke.
"""

AAVOX = '7707_Spas-12'   # AA's own pickup voxel (recipes/aa/_aavox.py); by_hand() without the AA install
from importlib.util import spec_from_file_location as _sffl, module_from_spec as _mfs
from pathlib import Path as _P
_s = _sffl('aa_aavox', _P(__file__).with_name('_aavox.py')); A = _mfs(_s); _s.loader.exec_module(A)



def by_hand(m):
    m.part('aa_spas_front')
    m.part('aa_spas_receiver')
    m.mark('grip', x=(71, 80), y=(-2, 2), z=(11, 22))
    m.mark('trigger', x=(67, 68), z=(12, 13))
    m.mark('muzzle', x=(0, 2), z=(1, 5))
    m.mark('support', x=(23, 49), z=(6, 11))


def build(m):
    if not A.aavox(m, AAVOX):
        by_hand(m)
