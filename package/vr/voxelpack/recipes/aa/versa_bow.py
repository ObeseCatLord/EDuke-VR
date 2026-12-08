"""Alien Armageddon Versa's bow (HUD 8930-8935 and 19280-19285, pickup 8938).

A black recurve bow held upright in the fist, as the HUD frames show it: a dark skeleton riser with the arrow
shelf and sight window above a wrapped grip, dark red marks on the riser, flat black limbs sweeping back to
recurved tips, and the thin pale string behind them with a red nocking point (where the off hand draws).
All original parts (parts/versa_bow_bow.vox, drawn by parts/src/versa_bow.py) at Voxel Duke density: AA's own
pickup voxel (8938_bow) is twice as fine and its thin limbs and one-voxel string do not survive halving, so it
was only looked at for the proportions. Nothing from AA's voxels or Voxel Duke is in the model.
The bow's length is its height: the v6 height is matched (scale_axis=2).
"""

AAVOX = '8938_bow'   # AA's own pickup voxel (recipes/aa/_aavox.py); by_hand() without the AA install
from importlib.util import spec_from_file_location as _sffl, module_from_spec as _mfs
from pathlib import Path as _P
_s = _sffl('aa_aavox', _P(__file__).with_name('_aavox.py')); A = _mfs(_s); _s.loader.exec_module(A)



def by_hand(m):
    m.part('versa_bow_bow')
    m.mark('grip', x=(3, 6), y=(-2, 2), z=(33, 41))
    m.mark('muzzle', x=(0, 7), y=(-2, 2), z=(30, 32))
    m.mark('support', x=(20, 20), y=(0, 0), z=(36, 38))
    m.option(scale_axis=2, flash=False)


def build(m):
    if not A.aavox(m, AAVOX):
        by_hand(m)
