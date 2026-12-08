"""Alien Armageddon Shelly's SMG (an M4-style carbine; HUD 7692-7697, pickup 7709).
Built from AA's own pickup voxel whole, at full resolution (build(), the user's rule); half_res() is the earlier
model described below (AA's receiver at half resolution plus kit primitives).

A short black carbine as the HUD frames show it from behind: a slotted muzzle device on a thin barrel, a
quad-rail handguard with pale vented top and side rails, a laser box on its top rail, a ribbed vertical
foregrip, the flat-top receiver with the big pale holographic sight (hood with an open window, dark base
with its battery box), a grey curved magazine, raked pistol grip, bright buffer tube and a grey wedge stock.
The receiver (magazine well, ejection port, trigger group) is AA's own pickup voxel 7709_M4 at half
resolution (2x2x2 blocks -> one voxel: AA's voxel is twice as fine as Voxel Duke's). Everything the
downsample broke or the pickup voxel lacks is redrawn with kit primitives in this recipe: barrel and muzzle
device (round), handguard and rails, laser box, foregrip, magazine, trigger and guard, grip, sight, buffer
tube and stock. Nothing from Voxel Duke, no part files.
"""

AAVOX = '7709_M4'   # AA's own pickup voxel, pasted whole at full resolution (recipes/aa/_aavox.py)
RELEASE = True      # done (2026-12-08): grip, HUD-tile frames, casing, handle checked in the model viewer (ledger)
from importlib.util import spec_from_file_location as _sffl, module_from_spec as _mfs
from pathlib import Path as _P
_s = _sffl('aa_aavox', _P(__file__).with_name('_aavox.py')); A = _mfs(_s); _s.loader.exec_module(A)


CY = -0.5                                             # the gun is 6 voxels wide: y -3 .. 2


def half_res(m):
    """The earlier model: AA's receiver at half resolution plus kit primitives (kept for reference)."""
    m.material('pale', [7, 10, 14, 17, 20, 23, 26])   # the pale grey of the sight hood, rails and stock
    # receiver: AA's voxel, half resolution
    m.aa('7709_M4', box=[(54, 93), (0, 12), (8, 21)], at=(27, -3, 4), downsample=2)
    m.box((27, 46), (-3, 2), (4, 5), 'gunmetal')                       # upper receiver, squared up
    m.box((27, 46), (-2, 1), (3, 3), 'black')                          # flat-top rail
    for x in range(28, 46, 2):
        m.paint((x, x), (-2, 1), (3, 3), 'gunmetal', shade=4)
    m.paint((27, 46), (-3, 2), (6, 6), 'black', shade=1)               # the split line of the two receivers
    m.paint((36, 40), (-3, -3), (4, 5), 'black', shade=0)              # ejection port (right side)
    m.paint((43, 44), (-3, 2), (4, 4), 'pale', shade=4)                # charging handle latch / forward assist
    # barrel, muzzle device
    m.cyl('x', (CY, 5.5), 1.1, (6, 14), 'gunmetal')
    m.cyl('x', (CY, 5.5), 2.1, (0, 6), 'black')
    m.cyl('x', (CY, 5.5), 1.0, (0, 0), 'black', shade=0)
    for x in (2, 4):
        m.paint((x, x), (-3, 2), (4, 7), 'gunmetal', shade=5)
    # quad-rail handguard: octagonal, pale top and side rails with dark vents, a dark ring at each end
    m.box((13, 26), (-2, 1), (3, 8), 'black')
    m.box((13, 26), (-3, 2), (4, 7), 'black')
    m.paint((14, 25), (-2, 1), (3, 3), 'pale')
    m.paint((14, 25), (-3, 2), (5, 5), 'pale', shade=4)
    for x in range(15, 25, 3):
        m.paint((x, x), (-3, 2), (5, 5), 'black', shade=0)
        m.paint((x, x), (-2, 1), (3, 3), 'black', shade=1)
    m.box((26, 26), (-3, 2), (3, 8), 'gunmetal', shade=2)              # barrel nut ring
    # laser box on the top rail
    m.box((15, 22), (-2, 1), (1, 2), 'black')
    m.box((16, 21), (-2, 1), (0, 0), 'black')
    m.paint((15, 15), (-1, -1), (1, 1), 'red', shade=5)
    m.paint((15, 15), (0, 0), (1, 1), 'pale', shade=6)
    m.glow((15, 15), (-1, -1), (1, 1))
    # vertical foregrip, ribbed
    m.box((19, 23), (-2, 1), (9, 16), 'black')
    m.box((20, 22), (-2, 1), (17, 17), 'black')
    for z in (11, 13, 15):
        m.paint((19, 23), (-2, 1), (z, z), 'gunmetal', shade=3)
    # magazine: curved forward, pale
    for z in range(10, 20):
        x0 = 30 - (z - 10) // 4
        m.box((x0, x0 + 4), (-2, 1), (z, z), 'steel')
    m.paint((27, 35), (-2, 1), (13, 13), 'steel', shade=1)
    m.paint((27, 35), (-2, 1), (17, 17), 'steel', shade=1)
    # trigger guard and trigger
    m.box((36, 41), (-1, 0), (10, 12), None)
    m.box((36, 41), (-1, 0), (12, 12), 'black')
    m.box((36, 36), (-1, 0), (10, 12), 'black')
    m.box((39, 39), (-1, 0), (10, 11), 'gunmetal', shade=5)
    # pistol grip, raked back
    m.box((41, 47), (-2, 1), (7, 9), 'black')
    for z in range(10, 20):
        x0 = 42 + int((z - 10) * 0.35)
        m.box((x0, x0 + 4), (-2, 1), (z, z), 'black')
    for z in (12, 14, 16):
        m.paint((40, 50), (-2, -2), (z, z), 'gunmetal', shade=3)
        m.paint((40, 50), (1, 1), (z, z), 'gunmetal', shade=3)
    # holographic sight: dark base and battery box, pale hood with an open window (HUD 7694-7697)
    m.box((35, 44), (-3, 2), (1, 2), 'black')
    m.box((40, 44), (-2, 1), (-1, 0), 'gunmetal')
    for y in (-3, 2):
        m.box((36, 39), (y, y), (-4, 0), 'pale')
        m.box((35, 35), (y, y), (-2, 0), 'pale')
    m.box((36, 39), (-3, 2), (-5, -5), 'pale')
    m.box((37, 38), (-2, 1), (0, 0), 'pale', shade=2)
    m.paint((37, 38), (-3, 2), (-2, -2), 'pale', shade=2)              # the hood's side screws
    # buffer tube and wedge stock
    m.cyl('x', (CY, 4.5), 2.1, (47, 62), 'silver')
    m.box((47, 48), (-3, 2), (3, 8), 'gunmetal')                       # receiver end plate
    m.box((62, 65), (-2, 1), (3, 13), 'steel')
    for x in range(53, 62):
        z1 = 7 + int((x - 53) * 0.7)
        m.box((x, x), (-2, 1), (6, z1), 'steel')
    m.box((56, 60), (-2, 1), (8, 9), None)                             # the stock's cut-out
    m.paint((65, 65), (-2, 1), (3, 13), 'black', shade=2)              # rubber butt pad
    m.mark('grip', x=(42, 49), y=(-2, 1), z=(10, 19))
    m.mark('trigger', x=(39, 39), z=(10, 11))
    m.mark('muzzle', x=(0, 2), y=(-3, 2), z=(3, 8))
    m.mark('support', x=(19, 23), y=(-2, 1), z=(9, 16))


def build(m):
    # AA's own pickup voxel 7709_M4 whole, at full resolution (134 x 13 x 41): vertical foregrip x 37-46 (the off
    # hand), curved magazine x 58-68 / z 20-40, raked pistol grip x 79-92, ejection port on the right above the
    # magazine well.
    # HUD (weapons_hud.CON draw_shelly_weapons, CHAINGUN_WEAPON): 7692 idle, 7693 shot, 7694-7697 the reload (7697 at
    # counters 13-28, the magazine changed), 7686 / 7687 and 7698 / 7699 the sight (zoom). Frames: fire_06 the
    # magazine lowered (7696), fire_07 the magazine out (7697); the hands never move.
    if not A.aavox(m, AAVOX,
                   marks=dict(grip=dict(x=(80, 91), y=(-4, 4), z=(21, 37)), trigger=dict(x=(73, 76), z=(19, 24)),
                              support=dict(x=(38, 46), y=(-4, 4), z=(19, 33)), muzzle=dict(x=(0, 2), z=(6, 12)),
                              casing=dict(x=(70, 80), y=(-6, -5), z=(8, 12))),
                   grip_axis=(0.35, 1.0), support_hold=dict(kind='peg'),
                   parts=[('mag', (57, 69), (-6, 6), (20, 40))],
                   hud=[(7686, 7687), (7692, 7699)], frames=[(7696, 7696, 6), (7697, 7697, 7)],
                   poses={6: {'mag': dict(move=(0, 0, 6))}, 7: {'mag': dict(hide=True)}}):
        half_res(m)
