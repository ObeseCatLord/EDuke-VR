"""Alien Armageddon BMFG (HUD 13011-13022, pickup 13010; AA voxel 13010_bmfg as the measure).

A heavy steel energy gun: the flanged emitter, a lit rod and the big glowing blue cylinder with steel rings and
claws that fills the left of the HUD frames, a shroud, a dark rail and fin; a stepped steel body with bright
side cylinders; on top the scope, the black target display with orange rings and the charge meter with orange
bars (lit), a blue pad; the blue capsule tank slung underneath; the side handle in its black frame on the left
(the HUD hand) and a D-handle at the rear for the trigger hand (AA's voxel has only the arched carry handle
there; the upright bar and the trigger are added so it can be held). All original parts (parts/bmfg_*.vox,
drawn by parts/src/bmfg.py); nothing pasted from AA's voxel or Voxel Duke.
"""

AAVOX = '13010_bmfg'   # AA's own pickup voxel (recipes/aa/_aavox.py); by_hand() without the AA install
from importlib.util import spec_from_file_location as _sffl, module_from_spec as _mfs
from pathlib import Path as _P
_s = _sffl('aa_aavox', _P(__file__).with_name('_aavox.py')); A = _mfs(_s); _s.loader.exec_module(A)


# The automatic trace (build_recipes.auto_trace_aa) took the shoulder stock / a magazine for the grip: the
# trigger hand's grip (and the off hand's support) set by hand, in the traced sprite's pixels
AUTO_MARKS = dict(grip=dict(x=(110, 118), z=(28, 44)))


def by_hand(m):
    m.part('bmfg_front')
    m.part('bmfg_body')
    m.part('bmfg_top')
    m.part('bmfg_tank')
    m.part('bmfg_handles')
    m.glow_material('plasma', 'readout')
    m.mark('grip', x=(71, 75), y=(-2, 2), z=(9, 20))
    m.mark('trigger', x=(67, 68), z=(11, 13))
    m.mark('muzzle', x=(0, 2), z=(13, 21))
    m.mark('support', x=(22, 34), y=(8, 10), z=(19, 21))
    m.option(flash_colours=((235, 245, 255), (70, 120, 255)))


def build(m):
    if not A.aavox(m, AAVOX):
        by_hand(m)
