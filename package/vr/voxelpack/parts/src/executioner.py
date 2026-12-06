"""Alien Armageddon Executioner (HUD 15482-15487, pickup 15480): three silver barrels in a triangle with lit
blue cages and orange tips on a dark drum disc with an orange rim, a narrow black receiver, a hose housing,
a small trigger grip, a skeleton stock with three lit cells and a hose looping under the gun."""

AX = 6.5                      # z of the barrel cluster's axis
BARRELS = ((0, 2.5), (-3.5, 9), (3.5, 9))        # (y, z) of the three barrels


def barrels(m):
    m.cyl('x', (0, AX), 1.6, (1, 20), 'black')                          # spindle between the barrels
    for i, (y, z) in enumerate(BARRELS):
        m.cyl('x', (y, z), 2.4, (0, 20), 'silver')
        m.cyl('x', (y, z), 2.4, (0, 2), 'steel', hollow=1.3)            # open mouth, darker lip
        m.cyl('x', (y, z), 1.3, (0, 2), None)
        m.cyl('x', (y, z), 1.3, (3, 3), 'black', shade=0)
        m.cyl('x', (y, z), 2.9, (9, 10), 'gunmetal')                    # mid collar
    # lit blue cages along the outer side of each barrel and the orange tips (HUD 15482)
    m.box((3, 16), (-1, 1), (-1, -1), 'lblue')
    m.box((4, 15), (0, 0), (-1, -1), None)
    m.box((3, 16), (0, 0), (0, 0), 'lblue', shade=6)
    m.box((0, 2), (-1, 1), (-1, -1), 'orange', shade=5)
    for s in (-1, 1):
        m.box((3, 16), (s * 6, s * 6), (8, 10), 'lblue')
        m.box((4, 15), (s * 6, s * 6), (9, 9), None)
        m.box((3, 16), (s * 5, s * 5), (9, 9), 'lblue', shade=6)
        m.box((0, 2), (s * 6, s * 6), (8, 10), 'orange', shade=5)
        m.box((3, 16), (s * 2, s * 2), (11, 11), 'amber', shade=3)      # copper strip on the underside


def drum(m):
    m.cyl('x', (0, AX), 7.6, (20, 24), 'gunmetal')
    m.cyl('x', (0, AX), 7.6, (20, 20), 'black', hollow=5.0)
    m.cyl('x', (0, AX), 7.6, (24, 24), 'orange', hollow=6.6, shade=4)   # the orange rim facing the player
    m.cyl('x', (0, AX), 6.6, (24, 24), 'black', shade=2, hollow=4.2)
    m.cyl('x', (0, AX), 4.2, (25, 26), 'black')                         # hub behind the disc
    for y, z in ((-3, AX - 3), (3, AX - 3), (-3, AX + 3), (3, AX + 3)):  # copper lugs round the hub
        m.box((25, 26), (y, y), (int(z), int(z) + 1), 'amber', shade=4)
    for a in ((0, -1), (-7, 6), (7, 6)):                                # notches in the rim
        m.box((21, 23), (a[0], a[0]), (a[1], a[1] + 1), 'black', shade=1)


def receiver(m):
    m.box((25, 46), (-2, 2), (3, 10), 'black')
    m.box((25, 46), (-2, -2), (3, 3), None)
    m.box((25, 46), (2, 2), (3, 3), None)
    m.box((27, 44), (-1, 1), (2, 2), 'gunmetal')                        # top rail
    for x in range(28, 44, 2):
        m.box((x, x), (-1, 1), (2, 2), 'black', shade=1)
    m.box((27, 44), (0, 0), (2, 2), 'steel', shade=5)                   # the light line down the rail (HUD)
    m.box((25, 27), (-1, 1), (0, 1), 'gunmetal')                        # front sight block
    m.box((31, 41), (-3, 3), (5, 8), 'gunmetal')                        # side plates
    m.box((33, 39), (-3, 3), (6, 7), 'black', shade=2)
    m.box((40, 40), (-3, 3), (6, 6), 'lblue', shade=6)                  # status light
    m.box((30, 30), (3, 3), (4, 5), 'steel')                            # charging handle (left)
    m.box((29, 30), (4, 4), (4, 4), 'steel')
    # hose housing under the front of the receiver
    m.box((25, 31), (-2, 2), (11, 15), 'gunmetal')
    m.cyl('z', (28, 0), 2.6, (15, 20), 'black')
    m.cyl('z', (28, 0), 3.1, (17, 17), 'gunmetal')
    # trigger guard and trigger
    m.box((32, 37), (-1, 1), (15, 15), 'black', shade=2)
    m.box((32, 32), (-1, 1), (11, 14), 'black', shade=2)
    m.box((35, 36), (0, 0), (11, 12), 'steel', shade=3)
    m.box((36, 36), (0, 0), (13, 13), 'steel', shade=3)
    # raked trigger grip
    for i, z in enumerate(range(11, 20)):
        x0 = 38 + (i + 1) // 3
        m.box((x0, x0 + 5), (-2, 2), (z, z), 'black')
        m.box((x0 - 1, x0 + 6), (-1, 1), (z, z), 'black')
    for z in (13, 15, 17):
        m.paint((38, 48), (-2, 2), (z, z), 'gunmetal', shade=3)


def stock(m):
    m.box((46, 63), (-1, 1), (3, 5), 'black')                           # top beam
    m.box((52, 58), (-2, 2), (4, 10), 'gunmetal')                       # cell block
    for x in (53, 55, 57):
        m.box((x, x), (-2, 2), (5, 9), 'red', shade=5)
    m.line((47, 0, 8), (61, 0, 12), 1.2, 'black')                       # lower strut, above the wrist
    m.box((61, 63), (-2, 2), (3, 22), 'black')                          # butt
    m.box((63, 63), (-2, 2), (4, 21), 'rubber', shade=3)
    # the hose: from the housing, under the grip and the forearm, into the foot of the butt
    pts = [(28, 0, 20), (30, 0, 23), (36, 0, 25), (56, 0, 25), (61, 0, 21)]
    for a, b in zip(pts[:-1], pts[1:]):
        m.line(a, b, 1.0, 'darkred')


PARTS = {
    'executioner_barrels': (barrels, 'Executioner barrels: three open silver tubes in a triangle round a spindle, lit blue '
                                     'cages and orange tips on their outer sides.'),
    'executioner_drum': (drum, 'Executioner drum disc: dark disc with an orange rear rim, hub and copper lugs.'),
    'executioner_receiver': (receiver, 'Executioner receiver: narrow black body with a top rail, side plates, hose housing, '
                                       'trigger guard and a raked trigger grip.'),
    'executioner_stock': (stock, 'Executioner stock: top beam, cell block with three lit cells, strut, butt and the hose.'),
}
