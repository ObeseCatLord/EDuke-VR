"""Alien Armageddon: the spider mine (HUD 10700-10710 and the character variants 19913, 20675, 22139; pickup 8904).

A flat grey mine held by its rim and set down: an eight-sided chamfered disc with a thick rim, the round
red-brown lens in a beaded ring on top (fullbright, the armed lamp of tiles 10707-10709), the two round ribbed
lugs ahead and the ribbed stem toward the player that make its three-lobed outline, the two posts between
lens and stem, and three small feet. AA's pickup voxel (spidermine) is the top view extruded flat and 62 across
(0.0035 m a voxel); it was only looked at. All original parts (parts/spider_mine_*.vox, drawn by
parts/src/spider_mine.py); nothing from AA's voxel or Voxel Duke.
"""

AAVOX = 'spidermine'   # AA's own pickup voxel (recipes/aa/_aavox.py); by_hand() without the AA install
from importlib.util import spec_from_file_location as _sffl, module_from_spec as _mfs
from pathlib import Path as _P
_s = _sffl('aa_aavox', _P(__file__).with_name('_aavox.py')); A = _mfs(_s); _s.loader.exec_module(A)



def by_hand(m):
    m.part('spider_mine_body')
    m.part('spider_mine_lens')
    m.glow_material('red')
    m.mark('grip', x=(-5, 5), z=(3, 8))
    m.mark('muzzle', x=(-16, -14), y=(-4, 4))
    m.option(flash=False, grip_axis=(1.0, 0.0))


def build(m):
    if not A.aavox(m, AAVOX):
        by_hand(m)
