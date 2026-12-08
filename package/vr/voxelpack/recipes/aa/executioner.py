"""Alien Armageddon Executioner (HUD 15482-15487, pickup 15480; AA voxel 15480_executioner as the measure).

Three silver barrels in a triangle with lit blue cages and orange tips (the HUD frames show the top and the
left one from behind), a dark drum disc with the orange rim and copper-lugged hub, a narrow black receiver with
a rail, the hose housing, a small raked trigger grip, a skeleton stock with three lit cells and the red hose
of the pickup sprite looping under the gun. All original parts (parts/executioner_*.vox, drawn by
parts/src/executioner.py) at Voxel Duke's density; nothing pasted from AA's voxel or from Voxel Duke.
"""

AAVOX = '15480_executioner'   # AA's own pickup voxel (recipes/aa/_aavox.py); by_hand() without the AA install
RELEASE = True      # done (2026-12-08): grip, HUD-tile frames, casing, handle checked in the model viewer (ledger)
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
    # AA's own pickup voxel (115 x 27 x 42), the shock rifle: the three-barrel cluster at the front (x 0-33 round
    # y -2 / z 9.5), the raked pistol grip x 42-55 under the body behind them, the stock (not a grip); the off
    # hand under the barrels.
    # HUD (weapons_hud.CON displayshockrifle, SHOCKHUD 15482): the barrels turn through 15482-15490 (a ninth of a
    # turn of the cluster's look a tile, 13.3 degrees: three barrels), 15494-15502 the same while firing. Frames
    # fire_05..12: the cluster turned k x 13.3 degrees; the hands never move. No casing.
    spin = lambda k: {'barrels': dict(rot=('x', 13.333 * k, (0.0, -2.0, 9.5)))}
    if not A.aavox(m, AAVOX,
                   marks=dict(grip=dict(x=(42, 55), y=(-5, 5), z=(20, 37)), trigger=dict(x=(38, 41), z=(20, 24)),
                              support=dict(x=(12, 30), y=(-6, 4), z=(15, 19)), muzzle=dict(x=(0, 2), z=(1, 18))),
                   grip_axis=(0.4, 1.0), support_hold=dict(kind='cradle'),
                   parts=[('barrels', (0, 33), (-13, 9), (0, 20))],
                   hud=[(15482, 15490), (15494, 15502)],
                   frames=[(15482 + k, 15482 + k, 4 + k) for k in range(1, 9)] + [(15494 + k, 15494 + k, 4 + k) for k in range(1, 9)],
                   poses={4 + k: spin(k) for k in range(1, 9)}):
        by_hand(m)
