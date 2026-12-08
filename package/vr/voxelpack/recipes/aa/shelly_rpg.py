"""Alien Armageddon Shelly's RPG (HUD 7715-7721, pickup 7714; AA voxel 7714_N64_RPG as the measure, stood
upright and turned so its flared bell is the muzzle, as the HUD frames show it).

A camouflaged green tube with steel bands and an open flared steel bell (the rocket's nose down the bore), the
grey top rail with the boxy sight unit and its red lens, the black box at the rear, and on the left the side
tube, the yellow radiation label and the blue and red indicator lights of HUD 7715/7716 (lit); a fat bright
green drum with the grip and red trigger under it. All original parts (parts/shelly_rpg_*.vox, drawn by
parts/src/shelly_rpg.py); nothing pasted from AA's voxel or Voxel Duke.
"""

AAVOX = '7714_N64_RPG'   # AA's own pickup voxel (recipes/aa/_aavox.py); by_hand() without the AA install
RELEASE = True      # done (2026-12-08): grip, HUD-tile frames, casing, handle checked in the model viewer (ledger)
from importlib.util import spec_from_file_location as _sffl, module_from_spec as _mfs
from pathlib import Path as _P
_s = _sffl('aa_aavox', _P(__file__).with_name('_aavox.py')); A = _mfs(_s); _s.loader.exec_module(A)


# The automatic trace (build_recipes.auto_trace_aa) took the shoulder stock / a magazine for the grip: the
# trigger hand's grip (and the off hand's support) set by hand, in the traced sprite's pixels
AUTO_MARKS = dict(grip=dict(x=(55, 61), z=(17, 29)))


def by_hand(m):
    m.part('shelly_rpg_tube')
    m.part('shelly_rpg_drum')
    m.part('shelly_rpg_top')
    m.glow_material('led_red', 'led_blue')
    m.mark('grip', x=(55, 62), y=(-2, 2), z=(22, 30))
    m.mark('trigger', x=(53, 54), z=(22, 24))
    m.mark('muzzle', x=(0, 2), z=(6, 20))
    m.mark('support', x=(27, 45), z=(16, 19))
    m.option(flash_colours=((255, 240, 200), (255, 140, 40)))


def build(m):
    # AA's own pickup voxel lies on its side and back to front: rolled a quarter turn about the bore so its grip
    # hangs down as the pickup sprite 7714 shows it, and turned end for end so the bulbous warhead is at the front as
    # in HUD 7715. Then: the warhead (x 0-8), the tube, the trigger unit under it (x 27-39, z 22-29), the long rear
    # of the tube over the shoulder; the off hand under the front of the tube.
    # HUD (weapons_hud.CON draw_shelly_weapons, RPG_WEAPON): 7715 / 7716 / 7717 the launcher with its read-out lit for
    # the rocket type or empty, 7718 the rocket slid in on the reload (drawn apart from the launcher): nothing on the
    # launcher moves, every tile is `rest`. No casing.
    if not A.aavox(m, AAVOX, orient='xzy', flip=(0, 2),
                   marks=dict(grip=dict(x=(27, 39), y=(3, 8), z=(22, 29)),
                              support=dict(x=(9, 24), y=(-5, 5), z=(16, 21)), muzzle=dict(x=(0, 2), z=(9, 20))),
                   grip_axis=(0.25, 1.0), support_hold=dict(kind='cradle'), hud=[(7715, 7718)]):
        by_hand(m)
