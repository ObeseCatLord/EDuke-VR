"""Alien Armageddon Shelly's upgraded SMG (the twin-barrel carbine; HUD 10359-10364, pickup 8957).
Built from AA's own pickup voxel whole, at full resolution (build(), the user's rule); half_res() is the earlier
model described below (AA's receiver at half resolution plus kit primitives).

The SMG's bigger sister: two barrels side by side with their own muzzle devices, a wide quad-rail handguard
with a pale slotted top rail and a lit blue strip along each side, the laser box on top, a ribbed foregrip,
a wide dark receiver, the pale holographic sight with its open window (HUD 10361 looks through it), a fat
magazine with a blue band, raked pistol grip and a dark skeleton stock (tube, strut, butt plate).
The receiver is AA's own pickup voxel 8957_dualM4 at half resolution (AA's voxel is twice as fine as Voxel
Duke's). Everything the downsample broke or the pickup voxel lacks is redrawn with kit primitives in this
recipe: barrels, handguard and rails, laser box, foregrip, magazine, trigger and guard, grip, sight, stock.
Nothing from Voxel Duke, no part files.
"""

AAVOX = '8957_dualM4'   # AA's own pickup voxel, pasted whole at full resolution (recipes/aa/_aavox.py)
RELEASE = True      # done (2026-12-08): grip, HUD-tile frames, casing, handle checked in the model viewer (ledger)
from importlib.util import spec_from_file_location as _sffl, module_from_spec as _mfs
from pathlib import Path as _P
_s = _sffl('aa_aavox', _P(__file__).with_name('_aavox.py')); A = _mfs(_s); _s.loader.exec_module(A)



def half_res(m):
    """The earlier model: AA's receiver at half resolution plus kit primitives (kept for reference)."""
    m.material('pale', [7, 10, 14, 17, 20, 23, 26])   # the pale grey of the sight hood and rails
    m.material('strip', [92, 95, 65, 67, 69, 71, 73]) # the lit blue strips
    # receiver: AA's voxel, half resolution
    m.aa('8957_dualM4', box=[(60, 97), (0, 16), (6, 21)], at=(30, -4, 3), downsample=2)
    m.box((30, 49), (-4, 4), (3, 5), 'gunmetal')                       # upper receiver, squared up
    m.box((30, 49), (-2, 2), (2, 2), 'black')                          # flat-top rail
    for x in range(31, 49, 2):
        m.paint((x, x), (-2, 2), (2, 2), 'gunmetal', shade=4)
    m.paint((30, 49), (-4, 4), (6, 6), 'black', shade=1)               # split line of the two receivers
    m.paint((38, 43), (-4, -4), (4, 5), 'black', shade=0)              # ejection port (right side)
    m.paint((46, 47), (-4, 4), (4, 4), 'pale', shade=3)
    # two barrels with muzzle devices
    for y in (-2, 2):
        m.cyl('x', (y, 5), 1.0, (5, 13), 'gunmetal')
        m.cyl('x', (y, 5), 1.5, (0, 5), 'black')
        m.box((0, 0), (y, y), (5, 5), 'black', shade=0)
        for x in (2, 4):
            m.paint((x, x), (y - 1, y + 1), (4, 6), 'gunmetal', shade=5)
    # quad-rail handguard: octagonal; pale slotted top rail, a lit blue strip along each side
    m.box((12, 29), (-3, 3), (2, 8), 'black')
    m.box((12, 29), (-4, 4), (3, 7), 'black')
    m.paint((13, 28), (-2, 2), (2, 2), 'pale')
    for x in range(14, 28, 2):
        m.paint((x, x), (-2, 2), (2, 2), 'black', shade=1)
    m.paint((14, 27), (-4, 4), (4, 4), 'pale', shade=3)
    for x in range(15, 27, 3):
        m.paint((x, x), (-4, 4), (4, 4), 'black', shade=0)
    m.box((16, 26), (-4, -4), (6, 6), 'strip', shade=5)
    m.box((16, 26), (4, 4), (6, 6), 'strip', shade=5)
    m.glow_material('strip')
    m.box((29, 29), (-4, 4), (2, 8), 'gunmetal', shade=2)
    # laser box on the top rail
    m.box((17, 25), (-2, 2), (0, 1), 'black')
    m.box((18, 24), (-2, 2), (-1, -1), 'black')
    m.paint((17, 17), (-1, -1), (0, 0), 'red', shade=5)
    m.paint((17, 17), (1, 1), (0, 0), 'pale', shade=6)
    m.glow((17, 17), (-1, -1), (0, 0))
    # vertical foregrip, ribbed
    m.box((21, 25), (-2, 2), (9, 16), 'black')
    m.box((22, 24), (-2, 2), (17, 17), 'black')
    for z in (11, 13, 15):
        m.paint((21, 25), (-2, 2), (z, z), 'gunmetal', shade=3)
    # fat magazine with the blue band
    for z in range(10, 21):
        x0 = 31 - (z - 10) // 5
        m.box((x0, x0 + 6), (-3, 3), (z, z), 'gunmetal')
    m.paint((28, 38), (-3, 3), (13, 17), 'blue')
    m.paint((28, 38), (-3, 3), (15, 15), 'blue', shade=5)
    m.paint((28, 38), (-3, 3), (20, 20), 'black', shade=1)
    # trigger guard and trigger
    m.box((39, 44), (-1, 1), (10, 12), None)
    m.box((39, 44), (-1, 1), (12, 12), 'black')
    m.box((39, 39), (-1, 1), (10, 12), 'black')
    m.box((42, 42), (0, 0), (10, 11), 'gunmetal', shade=5)
    # pistol grip, raked back
    m.box((44, 50), (-2, 2), (7, 9), 'black')
    for z in range(10, 20):
        x0 = 45 + int((z - 10) * 0.35)
        m.box((x0, x0 + 4), (-2, 2), (z, z), 'black')
    for z in (12, 14, 16):
        m.paint((43, 53), (-2, -2), (z, z), 'gunmetal', shade=3)
        m.paint((43, 53), (2, 2), (z, z), 'gunmetal', shade=3)
    # holographic sight: dark base and battery box, pale hood with an open window (HUD 10361)
    m.box((38, 47), (-3, 3), (0, 1), 'black')
    m.box((43, 47), (-2, 2), (-2, -1), 'gunmetal')
    for y in (-3, 3):
        m.box((39, 42), (y, y), (-5, -1), 'pale')
        m.box((38, 38), (y, y), (-3, -1), 'pale')
    m.box((39, 42), (-3, 3), (-6, -6), 'pale')
    m.box((39, 42), (-2, 2), (-1, -1), 'pale', shade=2)
    m.paint((40, 41), (-3, 3), (-3, -3), 'pale', shade=2)
    # skeleton stock: tube, cheek rest, strut, butt plate
    m.cyl('x', (0, 5), 1.5, (50, 72), 'gunmetal')
    m.box((50, 51), (-3, 3), (3, 8), 'gunmetal')
    m.box((60, 71), (-2, 2), (3, 3), 'black')
    m.line((55, 0, 7), (72, 0, 15), 1.2, 'black')
    m.box((72, 74), (-2, 2), (3, 16), 'black')
    m.paint((74, 74), (-2, 2), (3, 16), 'gunmetal', shade=2)
    m.mark('grip', x=(45, 52), y=(-2, 2), z=(10, 19))
    m.mark('trigger', x=(42, 42), z=(10, 11))
    m.mark('muzzle', x=(0, 2), y=(-3, 3), z=(3, 7))
    m.mark('support', x=(21, 25), y=(-2, 2), z=(9, 16))


def build(m):
    # AA's own pickup voxel 8957_dualM4 whole (149 x 17 x 41): the M4 with the blue magazine, foregrip x 40-50, raked
    # pistol grip x 83-95, the long stock.
    # HUD (weapons_hud.CON draw_shelly_weapons, CHAINGUN_WEAPON upgraded): 10359 idle, 10360 shot, 10363-10366 the
    # reload (10366 at counters 13-28), 10361 / 10362 and 10328 / 10329 the sight. Frames: fire_06 the magazine
    # lowered (10365), fire_07 the magazine out (10366); the hands never move.
    if not A.aavox(m, AAVOX,
                   marks=dict(grip=dict(x=(83, 95), y=(-4, 4), z=(21, 37)), trigger=dict(x=(77, 80), z=(19, 24)),
                              support=dict(x=(41, 49), y=(-4, 4), z=(21, 36)), muzzle=dict(x=(0, 2), z=(6, 12)),
                              casing=dict(x=(72, 82), y=(-8, -7), z=(8, 13))),
                   grip_axis=(0.35, 1.0), support_hold=dict(kind='peg'),
                   parts=[('mag', (57, 71), (-8, 8), (20, 40))],
                   hud=[(10328, 10329), (10359, 10366)], frames=[(10365, 10365, 6), (10366, 10366, 7)],
                   poses={6: {'mag': dict(move=(0, 0, 6))}, 7: {'mag': dict(hide=True)}}):
        half_res(m)
