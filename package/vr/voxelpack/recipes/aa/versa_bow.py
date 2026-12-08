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
import math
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
    # AA's own pickup voxel 8938_bow at full resolution (43 x 7 x 149, stood upright and centred on z 0): the riser
    # with its narrow grip at the front (x 0-6, z -6..6), the limbs sweeping back to the tips (x 40, z -63 / 65), the
    # pale string between them (x 37-42). Held by the grip in the fist; the off hand draws the string at the nocking
    # point, BEHIND the grip: a bow is held that way round (hold_note).
    # HUD (weapons_hud.CON draw_bow; Shelly 8930-8937, Wes 19280-19287): +0..+2 the string at rest while the arrow is
    # nocked, +3 / +4 / +5 drawn back further, +6 held at full draw, +7 released. Frames fire_05..07: the two halves of
    # the string turn about the limb tips so the nocking point is 8 / 16 / 24 voxels back; the hands never move.
    def draw(d):
        a = math.degrees(math.atan2(d, 63.5))
        return {'string_u': dict(rot=('y', a, (40.0, 0.0, -63.0))), 'string_l': dict(rot=('y', -a, (40.0, 0.0, 64.0)))}
    if not A.aavox(m, AAVOX, at=(0, 0, -74),
                   marks=dict(grip=dict(x=(0, 6), y=(-3, 3), z=(-7, 7)), support=dict(x=(37, 41), y=(-2, 2), z=(-3, 3)),
                              muzzle=dict(x=(0, 2), z=(-3, 3))),
                   grip_axis=(0.0, 1.0), support_hold=dict(kind='peg'),
                   note='a bow: the fist on the riser grip, the off hand on the string behind it (HUD 8930-8937)',
                   parts=[('string_u', (36, 42), (-3, 3), (-64, 0)), ('string_l', (36, 42), (-3, 3), (1, 66))],
                   hud=[(8930, 8937), (19280, 19287)],
                   frames=[(8933, 8933, 5), (8934, 8934, 6), (8935, 8936, 7), (19283, 19283, 5), (19284, 19284, 6),
                           (19285, 19286, 7)],
                   poses={5: draw(8), 6: draw(16), 7: draw(24)}):
        return by_hand(m)
    m.option(scale_axis=2, flash=False)              # the bow's length is its height (v6's); no muzzle flash
