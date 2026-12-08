"""Alien Armageddon: the spider mine (HUD 10700-10710 and the character variants 19913, 20675, 22139; pickup 8904).

A flat grey mine held by its rim and set down: an eight-sided chamfered disc with a thick rim, the round
red-brown lens in a beaded ring on top (fullbright, the armed lamp of tiles 10707-10709), the two round ribbed
lugs ahead and the ribbed stem toward the player that make its three-lobed outline, the two posts between
lens and stem, and three small feet. AA's pickup voxel (spidermine) is the top view extruded flat and 62 across
(0.0035 m a voxel); it was only looked at. All original parts (parts/spider_mine_*.vox, drawn by
parts/src/spider_mine.py); nothing from AA's voxel or Voxel Duke.
With the AA install the model is AA's own pickup voxel at full resolution; the drawn mine is by_hand().
"""

RELEASE = True      # done (2026-12-08): own voxel at full resolution, HUD tiles mapped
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
    # AA's own pickup voxel (62 x 61 x 13, full resolution): the flat three-lobed mine with the red lens. Held as
    # before by its rear lobe (the automatic grip); the off hand on the stem opposite (the HUD holds it in both
    # hands by its rim). HUD: Duke 10704, Shelly 10705, Wes 19913, Mando 20675, Dea 22139 (the armed lamp of
    # 10707-10709 is the placed mine's): all at rest.
    if not A.aavox(m, AAVOX, marks=dict(support=dict(x=(20, 36), y=(18, 30), z=(2, 10))), support_hold=dict(kind='peg'),
                   hud=[(10704, 10705), (19913, 19913), (20675, 20675), (22139, 22139)]):
        return by_hand(m)
    m.option(flash=False)
