"""Alien Armageddon: Duke's combat shotgun (HUD 8910-8915, pickup 8909).

A dark bullpup pump shotgun: a fat silver tube along the top of the body under a slotted rail on posts, green
fins and a ring sight at the front, a rear sight block, a ribbed pump, a drum magazine behind the pistol grip
and a glowing green atomic trefoil on each side. All original parts (parts/aa_combat_shotgun_*.vox, drawn by
parts/src/aa_combat_shotgun.py); AA's pickup voxel 8909_Atom_sht was used as reference only (downsampled it
turns to noise next to the stock shotgun), nothing from Voxel Duke.
"""

AAVOX = '8909_Atom_sht'   # AA's own pickup voxel (recipes/aa/_aavox.py); by_hand() without the AA install
from importlib.util import spec_from_file_location as _sffl, module_from_spec as _mfs
from pathlib import Path as _P
_s = _sffl('aa_aavox', _P(__file__).with_name('_aavox.py')); A = _mfs(_s); _s.loader.exec_module(A)


# The automatic trace (build_recipes.auto_trace_aa) took the shoulder stock / a magazine for the grip: the
# trigger hand's grip (and the off hand's support) set by hand, in the traced sprite's pixels
AUTO_MARKS = dict(grip=dict(x=(48, 58), z=(20, 34)), support=None)

TREFOIL = ['..ggg..',
           '.kkgkk.',
           'gkkgkkg',
           'gggkggg',
           'ggkkkgg',
           '.gkkkg.',
           '..ggg..']


def by_hand(m):
    m.part('aa_combat_shotgun_gun')
    m.part('aa_combat_shotgun_rail', at=(0, 0, 1))        # sunk one voxel into the tube clamps
    m.decal('both', (45, 4), TREFOIL, {'g': ['green', 6], 'k': ['black', 1]})
    m.glow_material('green')
    m.mark('grip', x=(40, 48), y=(-2, 2), z=(12, 22))
    m.mark('trigger', x=(37, 38), z=(12, 13))
    m.mark('muzzle', x=(0, 2), z=(3, 7))
    m.mark('support', x=(14, 32), z=(9, 14))
    m.option(flash_colours=((255, 245, 200), (255, 150, 40)))


def build(m):
    if not A.aavox(m, AAVOX):
        by_hand(m)
