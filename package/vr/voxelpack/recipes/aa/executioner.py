"""Alien Armageddon Executioner (HUD 15482-15487, pickup 15480; AA voxel 15480_executioner as the measure).

Three silver barrels in a triangle with lit blue cages and orange tips (the HUD frames show the top and the
left one from behind), a dark drum disc with the orange rim and copper-lugged hub, a narrow black receiver with
a rail, the hose housing, a small raked trigger grip, a skeleton stock with three lit cells and the red hose
of the pickup sprite looping under the gun. All original parts (parts/executioner_*.vox, drawn by
parts/src/executioner.py) at Voxel Duke's density; nothing pasted from AA's voxel or from Voxel Duke.
"""

AAVOX = '15480_executioner'   # AA's own pickup voxel (recipes/aa/_aavox.py); by_hand() without the AA install
from importlib.util import spec_from_file_location as _sffl, module_from_spec as _mfs
from pathlib import Path as _P
_s = _sffl('aa_aavox', _P(__file__).with_name('_aavox.py')); A = _mfs(_s); _s.loader.exec_module(A)


# The automatic trace (build_recipes.auto_trace_aa) took the shoulder stock / a magazine for the grip: the
# trigger hand's grip (and the off hand's support) set by hand, in the traced sprite's pixels
AUTO_MARKS = dict(grip=dict(x=(66, 73), z=(19, 30)))


def by_hand(m):
    m.part('executioner_barrels')
    m.part('executioner_drum')
    m.part('executioner_receiver')
    m.part('executioner_stock')
    m.glow_material('lblue')
    m.glow((53, 57), (-2, 2), (5, 9))                                   # the stock's cells
    m.mark('grip', x=(38, 47), y=(-2, 2), z=(11, 19))
    m.mark('trigger', x=(35, 36), z=(11, 13))
    m.mark('muzzle', x=(0, 2), z=(0, 12))
    m.mark('support', x=(25, 31), z=(11, 18))
    m.option(flash_colours=((235, 245, 255), (120, 170, 235)))


def build(m):
    if not A.aavox(m, AAVOX, marks={'grip': {'x': (64, 76), 'z': (20, 31)}}):
        by_hand(m)
