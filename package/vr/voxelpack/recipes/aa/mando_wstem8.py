"""Alien Armageddon: Mando's WSTE-M8 scattergun (HUD 20681-20686, pickup 20680).

A short twin-barrel gun: two pale perforated barrels side by side with a glowing orange strip between them, a
block of cooling fins and an orange tab, a rounded grey receiver with an orange vent plate on its left side,
a bolt knob, a pale blue switch on top, a lever loop, and a black sawn-off pistol-grip stock, which is the
handle. All original parts (parts/aa_wstem8_*.vox, drawn by parts/src/aa_wstem8.py); AA's pickup voxel
mando_secondgun (a 12-voxel slab) was used as reference only; nothing from Voxel Duke.
"""

AAVOX = 'mando_secondgun'   # AA's own pickup voxel (recipes/aa/_aavox.py); by_hand() without the AA install
from importlib.util import spec_from_file_location as _sffl, module_from_spec as _mfs
from pathlib import Path as _P
_s = _sffl('aa_aavox', _P(__file__).with_name('_aavox.py')); A = _mfs(_s); _s.loader.exec_module(A)


# The automatic trace (build_recipes.auto_trace_aa) took the shoulder stock / a magazine for the grip: the
# trigger hand's grip (and the off hand's support) set by hand, in the traced sprite's pixels
AUTO_MARKS = dict(grip=dict(x=(72, 80), z=(9, 18)), grip_axis=(0.6, 1.0))

VENT = ['ooooo',
        'okoko',
        'okoko',
        'okoko',
        'ooooo']


def by_hand(m):
    m.part('aa_wstem8_barrels')
    m.part('aa_wstem8_stock')
    m.part('aa_wstem8_receiver')
    m.decal('left', (38, 2), VENT, {'o': ['orange', 4], 'k': ['black', 1]})
    m.glow((2, 28), (0, 0), (0, 1))
    m.mark('grip', x=(52, 62), y=(-2, 2), z=(1, 15))
    m.mark('trigger', x=(43, 44), z=(10, 11))
    m.mark('muzzle', x=(0, 2), z=(0, 6))
    m.mark('support', x=(8, 26), z=(4, 8))
    m.option(flash_colours=((255, 240, 200), (255, 150, 40)))


def build(m):
    if not A.aavox(m, AAVOX, marks={'grip': {'x': (64, 74), 'z': (14, 21)}}):
        by_hand(m)
