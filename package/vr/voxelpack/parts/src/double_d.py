"""Alien Armageddon Double D grenade launcher (HUD 7780-7785, pickup 7790): a boxy black launcher with a pale
barrel showing through a window in its top, a vented nose with a red hooked sight, a side saddle of fat
grenade shells on its left and a knurled grey pistol grip."""


def launcher(m):
    # barrel: a pale round tube inside the frame, bore at the nose
    m.cyl('x', (0, 4), 2.4, (1, 24), 'silver')
    # frame: a long black box, bevelled top edges
    m.box((7, 24), (-3, 3), (1, 9), 'gunmetal')
    m.box((7, 24), (-3, -3), (1, 1), None)
    m.box((7, 24), (3, 3), (1, 1), None)
    # window in the top of the frame: the barrel shows between two rails
    m.box((9, 21), (-2, 2), (0, 3), None)
    m.cyl('x', (0, 4), 2.4, (8, 22), 'silver')
    m.paint((9, 21), (0, 0), (1, 2), 'white', shade=6)                   # highlight along the tube
    m.paint((14, 15), (-3, 3), (1, 2), 'gunmetal', shade=5)               # a clamp across the window
    m.box((14, 15), (-2, 2), (1, 1), 'gunmetal')
    # nose block: taller, three vent slits per side, a ring round the bore
    m.box((0, 7), (-3, 3), (0, 9), 'gunmetal')
    m.box((0, 7), (-3, -3), (0, 0), None)
    m.box((0, 7), (3, 3), (0, 0), None)
    m.cyl('x', (0, 4), 2.6, (0, 0), 'steel')
    m.cyl('x', (0, 4), 1.7, (0, 1), 'black', shade=0)
    for x in (2, 4, 6):
        for side in (-3, 3):
            m.paint((x, x), (side, side), (2, 5), 'black', shade=0)
        m.paint((x, x), (-1, 1), (0, 0), 'black', shade=1)
    # red hooked sight on the nose
    m.box((3, 4), (0, 0), (-3, -1), 'red', shade=5)
    m.box((5, 5), (0, 0), (-3, -2), 'red', shade=4)
    m.box((2, 2), (-1, 1), (-1, -1), 'gunmetal')
    m.box((5, 5), (-1, 1), (-1, -1), 'gunmetal')
    # receiver: a step up behind the window, then the heavier rear block
    m.box((24, 40), (-3, 3), (-1, 9), 'gunmetal')
    m.box((24, 40), (-3, -3), (-1, -1), None)
    m.box((24, 40), (3, 3), (-1, -1), None)
    m.wedge((22, 24), (-3, 3), (-1, 1), 'gunmetal', ('x', 'z', 2, 0))
    m.box((38, 50), (-4, 4), (0, 8), 'gunmetal')
    m.box((38, 50), (-4, -4), (0, 0), None)
    m.box((38, 50), (4, 4), (0, 0), None)
    m.wedge((46, 50), (-4, 4), (6, 8), 'gunmetal', ('x', 'z', 0, -3))
    m.box((50, 51), (-3, 3), (1, 6), 'black')                             # butt plate
    m.paint((38, 38), (-4, 4), (0, 8), 'black', shade=1)                  # seam between the two blocks
    m.paint((26, 36), (-2, 2), (-1, -1), 'gunmetal', shade=5)             # lit top deck
    m.box((30, 33), (-1, 1), (-2, -2), 'black')                           # rear sight block
    m.box((31, 32), (0, 0), (-2, -2), None)
    # panel lines and two small lamps on the right flank
    m.paint((26, 36), (-3, -3), (4, 4), 'black', shade=1)
    m.paint((41, 48), (-4, -4), (3, 3), 'black', shade=1)
    m.paint((41, 48), (4, 4), (3, 3), 'black', shade=1)
    m.paint((12, 12), (-3, -3), (6, 6), 'red', shade=5)
    # fore-end under the frame: a rounded, ribbed hand guard
    m.cyl('x', (0, 9), 2.8, (8, 26), 'black')
    for x in range(10, 26, 3):
        m.cyl('x', (0, 9), 2.8, (x, x), 'gunmetal', hollow=1.8, shade=4)
    # trigger guard and trigger
    m.box((29, 29), (-1, 1), (10, 13), 'black', shade=3)
    m.box((29, 38), (-1, 1), (14, 14), 'black', shade=3)
    m.box((34, 35), (0, 0), (10, 11), 'steel')
    m.box((35, 35), (0, 0), (12, 12), 'steel')
    # pistol grip: a knurled grey cylinder, raked back, with a dark cap
    for i, z in enumerate(range(10, 22)):
        x0 = 37.5 + (i + 1) / 3.0
        m.cyl('z', (x0 + 3, 0), 3.1, (z, z), 'steel', squash=0.8)
        if i % 2 == 1 and z < 21:
            m.cyl('z', (x0 + 3, 0), 3.1, (z, z), 'gunmetal', squash=0.8, hollow=2.0, shade=4)
    m.cyl('z', (37.5 + 13 / 3.0 + 3, 0), 3.1, (22, 22), 'black', squash=0.8)


def shells(m):
    # the saddle: a black bracket on the launcher's left flank
    m.box((21, 27), (3, 5), (0, 11), 'black')
    m.box((20, 28), (3, 4), (4, 6), 'black')
    # three grenade shells parallel to the barrel, stepping down and out: tan nose forward, pale case,
    # dark base with a brass ring and a primer hole toward the player
    for y, z in ((6.5, 1.5), (7.5, 6.0), (6.5, 10.5)):
        m.lathe('x', (y, z), [(15, 1.0), (16, 1.9), (17, 2.4), (19, 2.4)], 'tan')
        m.cyl('x', (y, z), 2.4, (19, 28), 'silver')
        m.cyl('x', (y, z), 2.4, (20, 20), 'steel', shade=2)
        m.cyl('x', (y, z), 2.7, (28, 29), 'gunmetal')
        m.cyl('x', (y, z), 2.7, (29, 29), 'wood', hollow=1.6, shade=5)
        m.cyl('x', (y, z), 1.0, (29, 29), 'black', shade=0)


PARTS = {
    'double_d_launcher': (launcher, 'Double D launcher: pale barrel in a windowed black frame, vented nose with a red hooked '
                                    'sight, stepped receiver and rear block, ribbed fore-end, trigger guard, knurled grey grip.'),
    'double_d_shells': (shells, 'Double D side saddle: a bracket and three grenade shells (tan nose, pale case, brass-ringed base).'),
}
