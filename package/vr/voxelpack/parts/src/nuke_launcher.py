"""Alien Armageddon nuke launcher (HUD 10353-10358, pickup 10357): a fat camouflaged olive tube with a dark
muzzle collar, a big steel scope with a green lens on a square bracket on the top left, a yellow radiation
disc, a grey plate and a row of red lights on the sides, a lower receiver with two grips, a pale rear cap."""

MATERIALS = {
    'led_red': ([246, 246, 247, 247, 248, 248, 248], (255, 30, 30)),
    'camo_dark': ([99, 100, 101, 102, 103, 104, 106], (60, 66, 40)),
    'led_green': ([249, 249, 250, 250, 251, 251, 251], (40, 255, 60)),
}
AX = 8                        # z of the tube axis


def tube(m):
    m.cyl('x', (0, AX), 6.2, (8, 79), 'olive')
    import math
    for i in range(26):                                                 # camouflage blotches round the tube
        x = 10 + (i * 37) % 66
        a = math.radians((i * 97) % 360)
        y, z = 6.0 * math.cos(a), AX + 6.0 * math.sin(a)
        mat = 'leaf' if i % 3 else 'camo_dark'
        m.paint((x, x + 4 + i % 3), (y - 1, y + 1), (z - 1, z + 1), mat, only='olive')
        m.paint((x + 1, x + 2 + i % 3), (y - 3, y + 3), (z - 3, z + 3), mat, only='olive')
    m.cyl('x', (0, AX), 5.4, (0, 8), 'gunmetal')                        # muzzle collar, open
    m.cyl('x', (0, AX), 6.0, (0, 1), 'black')
    m.cyl('x', (0, AX), 4.0, (0, 4), None)
    m.cyl('x', (0, AX), 4.0, (5, 5), 'black', shade=0)
    m.cyl('x', (0, AX), 2.4, (4, 5), 'yellow', shade=3)                 # the warhead's nose down the bore
    m.cyl('x', (0, AX), 6.6, (9, 10), 'black')
    m.cyl('x', (0, AX), 5.2, (80, 80), 'white')                         # pale rear cap
    m.cyl('x', (0, AX), 6.2, (79, 80), 'gunmetal', hollow=5.2)
    m.box((34, 78), (5, 5), (3, 3), 'steel', shade=5)                   # the bright seam along the top left
    m.box((11, 16), (-2, 2), (1, 1), 'gunmetal')


def marks(m):
    for s in (-1, 1):
        # red light panel on each side
        m.box((48, 59), (s * 6, s * 6), (7, 9), 'black', shade=1)
        for x in (49, 51, 53):
            m.box((x, x), (s * 6, s * 6), (8, 8), 'darkred', shade=3)
        m.box((55, 58), (s * 6, s * 6), (8, 8), 'led_red')
    # left side: radiation disc and the grey plate behind it (HUD 10353)
    m.cyl('y', (69, AX), 4.5, (6, 6), 'black', shade=1)
    m.cyl('y', (69, AX), 3.6, (6, 7), 'yellow', shade=5)
    m.decal('left', (66, 5), ['.......', '.kk.kk.', 'ykk.kky', '...k...', '..kkk..', '..kkk..', '.......'], {'k': ['black', 1], 'y': ['yellow', 5]})
    m.box((76, 78), (5, 6), (6, 10), 'steel')
    m.box((76, 78), (6, 6), (6, 10), 'silver', shade=5)
    # right side: a plain grey disc (the pickup voxel's)
    m.cyl('y', (69, AX), 3.6, (-7, -6), 'steel', shade=4)


def scope(m):
    c = (6, 1)
    m.box((12, 14), (2, 10), (-3, 5), 'steel')                          # square bracket with bolts
    for y, z in ((3, -2), (9, -2), (3, 4), (9, 4)):
        m.box((14, 14), (y, y), (z, z), 'gunmetal', shade=1)
        m.box((12, 12), (y, y), (z, z), 'gunmetal', shade=1)
    m.cyl('x', c, 2.6, (10, 13), 'black')
    m.cyl('x', c, 1.6, (10, 10), 'led_red', shade=2)
    m.cyl('x', c, 3.2, (15, 30), 'silver')
    for x in (16, 18):
        m.cyl('x', c, 3.6, (x, x), 'steel')                             # notched ring
    m.cyl('x', c, 3.6, (28, 30), 'black')                               # eyepiece
    m.cyl('x', c, 2.6, (30, 30), 'green', shade=2)                      # the green lens
    m.box((30, 30), (5, 6), (0, 0), 'green', shade=5)
    m.box((18, 27), (2, 5), (2, 4), 'black')                            # mount to the tube


def lower(m):
    m.box((15, 48), (-2, 2), (14, 19), 'olive')
    m.box((15, 48), (-3, 3), (14, 16), 'olive')
    m.wedge((10, 15), (-2, 2), (14, 17), 'olive', ('x', 'z', -4, 0))
    m.box((18, 26), (-3, 3), (15, 15), 'black', shade=1)                # vents
    m.box((36, 38), (-3, 3), (17, 18), 'orange', shade=4)               # the orange button
    # front grip: upright, with a foot
    m.box((29, 34), (-2, 2), (20, 27), 'olive')
    m.box((29, 36), (-2, 2), (27, 28), 'black')
    for z in (21, 23, 25):
        m.paint((29, 34), (-2, 2), (z, z), 'leaf', shade=1)
    # trigger grip: raked, trigger in front of it
    for i, z in enumerate(range(20, 29)):
        x0 = 44 + (i + 1) // 3
        m.box((x0, x0 + 5), (-2, 2), (z, z), 'olive')
    for z in (22, 24, 26):
        m.paint((43, 54), (-2, 2), (z, z), 'leaf', shade=1)
    m.box((46, 54), (-2, 2), (28, 29), 'black')
    m.box((40, 41), (0, 0), (20, 21), 'black', shade=3)
    m.box((41, 41), (0, 0), (22, 22), 'black', shade=3)


PARTS = {
    'nuke_launcher_tube': (tube, 'Nuke launcher tube: fat camouflaged olive tube, open dark muzzle collar with the warhead nose, '
                                 'pale rear cap, top seam.'),
    'nuke_launcher_marks': (marks, 'Nuke launcher markings: red light panels, yellow radiation disc and grey plate on the left, '
                                   'grey disc on the right.'),
    'nuke_launcher_scope': (scope, 'Nuke launcher scope: steel tube with a notched ring and a green lens on a square bolted bracket.'),
    'nuke_launcher_lower': (lower, 'Nuke launcher lower receiver: vents, orange button, upright front grip with a foot, raked '
                                   'trigger grip and trigger.'),
}
