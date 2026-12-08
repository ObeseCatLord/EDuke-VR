"""Alien Armageddon: the circular saw (HUD 8859-8861, pickup 36).

A spiked saw disc lying flat ahead of a dark engine, as the HUD frames show it from behind: the grey disc with
long white teeth, the yellow / black hazard-striped guard round its rear, a dark arm and engine block with
bright bolts down the top, a carrying handle over it, the brown drive cog and two steel exhaust tubes low on
the left, yellow flank bands and a red lamp as on the pickup, and a raked rear grip for the trigger hand.
AA's pickup voxel (0036_chainsaw) was only looked at for the layout: its disc is small and toothless and the
HUD's striped guard, cog and tubes are missing, so the model is all original parts (parts/circular_saw_*.vox,
drawn by parts/src/circular_saw.py); nothing from AA's voxel or Voxel Duke.
"""

AAVOX = '0036_chainsaw'   # AA's own pickup voxel (recipes/aa/_aavox.py); by_hand() without the AA install
from importlib.util import spec_from_file_location as _sffl, module_from_spec as _mfs
from pathlib import Path as _P
_s = _sffl('aa_aavox', _P(__file__).with_name('_aavox.py')); A = _mfs(_s); _s.loader.exec_module(A)



def by_hand(m):
    m.part('circular_saw_blade')
    m.part('circular_saw_body')
    m.part('circular_saw_guard')
    m.part('circular_saw_grip')
    m.mark('grip', x=(37, 44), y=(-2, 2), z=(15, 23))
    m.mark('trigger', x=(35, 36), z=(13, 15))
    m.mark('muzzle', x=(-3, 2))
    m.mark('support', x=(29, 37), z=(-4, -3))
    m.option(flash=False)


def build(m):
    if not A.aavox(m, AAVOX):
        by_hand(m)
