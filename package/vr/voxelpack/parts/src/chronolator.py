"""Alien Armageddon Chronolator (HUD 22246 / 22247, pickup 22245): a long orange rifle whose barrel is a row
of dark drums in an open blue cage, with four leaning square orange frames standing round the cage."""

CZ = 4.5                                   # cage axis height (the cage is y -4..4, z 1..8)
BAY = 7                                    # a cage bay: cross bar to cross bar
FRAMES = (5, 14, 23, 32)                   # where the orange frames cross the axis
MATERIALS = {'chr_hot': ([208, 209, 209, 210, 210, 211, 212], (240, 80, 30))}      # the red-orange markings


def cage(m):
    # the drums: a dark shaft of fat discs with grey rims, an axle showing between them
    m.cyl('x', (0, CZ), 1.3, (2, 55), 'gunmetal', shade=2)
    for x0 in range(2, 51, BAY):
        m.cyl('x', (0, CZ), 3.0, (x0, x0 + 4), 'black')
        m.cyl('x', (0, CZ), 3.0, (x0, x0), 'gunmetal', shade=5, hollow=2.0)
        m.cyl('x', (0, CZ), 3.0, (x0 + 4, x0 + 4), 'gunmetal', shade=3, hollow=2.0)
    # floor and the two lower rails
    m.box((0, 55), (-4, 4), (8, 8), 'navy')
    # side walls with two rows of windows per bay (the pickup's dotted blue band)
    for y in (-4, 4):
        m.box((0, 55), (y, y), (2, 7), 'blue')
        for x0 in range(1, 55, BAY):
            m.box((x0 + 1, x0 + 2), (y, y), (3, 3), None)
            m.box((x0 + 4, x0 + 5), (y, y), (3, 3), None)
            m.box((x0 + 1, x0 + 5), (y, y), (5, 6), None)
        m.paint((0, 55), (y, y), (7, 7), 'blue', shade=1)
    # top: two light rails along the edges and a cross bar every bay; open between them
    for y in ((-4, -3), (3, 4)):
        m.box((0, 56), y, (1, 1), 'lblue')
    for x0 in range(0, 57, BAY):
        m.box((x0, x0 + 1), (-4, 4), (1, 1), 'lblue')
        m.paint((x0, x0), (-4, 4), (1, 1), 'lblue', shade=6)
        for y in (-4, 4):
            m.box((x0, x0 + 1), (y, y), (1, 8), 'blue', shade=4)       # the posts under each bar
    # muzzle plate with the bore, a pale lip
    m.box((0, 0), (-4, 4), (1, 8), 'blue', shade=3)
    m.box((0, 0), (-4, 4), (1, 1), 'lblue', shade=6)
    m.cyl('x', (0, CZ), 2.3, (0, 1), 'black', shade=0)
    m.cyl('x', (0, CZ), 2.3, (0, 0), 'steel', shade=3, hollow=1.5)
    # the raised pale plate on each flank (pickup, behind the fourth frame)
    for y in (-5, 5):
        m.box((37, 48), (y, y), (3, 7), 'lblue', shade=5)
        m.box((38, 47), (y, y), (4, 6), 'blue', shade=3)
        m.box((40, 45), (y, y), (5, 5), 'navy', shade=2)


def frames(m):
    # four square frames round the cage, 15 across and 3 thick, leaning back at the top
    for c in FRAMES:
        for z in range(-2, 12):
            x = c + int(round((CZ - z) * 0.36))
            edge = z in (-2, 11)
            for y in range(-7, 8):
                if abs(y) <= 4 and 1 <= z <= 8:
                    continue                                          # the cage passes through
                rim = edge or abs(y) == 7
                inner = (abs(y) == 5 and 1 <= z <= 8) or (z in (0, 9) and abs(y) <= 5)
                m.box((x, x + 1), (y, y), (z, z), 'orange', shade=1 if inner else None)
                m.box((x, x), (y, y), (z, z), 'orange', shade=6 if rim else 5)       # the face toward the muzzle


def receiver(m):
    # upper receiver: a 9-wide box with a faceted roof, as HUD 22246 shows it behind the cage
    m.box((56, 78), (-4, 4), (1, 10), 'orange')
    m.box((57, 76), (-3, 3), (0, 0), 'orange')
    m.box((59, 73), (-2, 2), (-1, -1), 'orange')
    m.wedge((56, 59), (-4, 4), (1, 3), 'orange', ('x', 'z', 2, 0))
    for x in range(60, 73, 2):                                        # the ribbed roof
        m.paint((x, x), (-2, 2), (-1, -1), 'orange', shade=2)
        m.paint((x + 1, x + 1), (-2, 2), (-1, -1), 'orange', shade=6)
    m.paint((57, 76), (-3, -3), (0, 0), 'orange', shade=5)
    m.paint((57, 76), (3, 3), (0, 0), 'orange', shade=5)
    for y in (-5, 5):
        # the blue rail runs on along each flank; a black slot and hot markings under it
        m.box((56, 71), (y, y), (2, 3), 'blue')
        m.paint((56, 71), (y, y), (2, 2), 'lblue', shade=4)
        m.box((72, 73), (y, y), (2, 3), 'lblue', shade=6)
    for y in (-4, 4):
        m.paint((57, 74), (y, y), (5, 5), 'black', shade=1)
        m.paint((60, 63), (y, y), (7, 7), 'chr_hot', shade=4)
        m.paint((66, 67), (y, y), (7, 8), 'chr_hot', shade=5)
        m.paint((74, 76), (y, y), (2, 3), 'chr_hot', shade=4)
        m.paint((75, 75), (y, y), (6, 9), 'orange', shade=1)
    # butt plate with a lamp
    m.box((79, 79), (-3, 3), (1, 11), 'orange', shade=2)
    m.box((79, 79), (-1, 1), (3, 4), 'chr_hot', shade=6)
    m.box((79, 79), (-2, 2), (7, 8), 'black', shade=1)


def frame(m):
    # lower frame: from under the cage back to the grip, 7 wide, its nose cut on a slope
    m.box((20, 68), (-3, 3), (9, 13), 'orange')
    m.wedge((16, 22), (-3, 3), (9, 13), 'orange', ('x', 'z', -4, 0))
    m.box((34, 66), (-3, 3), (14, 15), 'orange')
    m.wedge((30, 34), (-3, 3), (14, 15), 'orange', ('x', 'z', -2, 0))
    for y in (-3, 3):
        m.paint((18, 66), (y, y), (11, 11), 'orange', shade=1)        # the long seam
        m.paint((24, 31), (y, y), (10, 10), 'chr_hot', shade=4)
        m.paint((36, 44), (y, y), (13, 13), 'chr_hot', shade=5)
        m.paint((50, 52), (y, y), (10, 10), 'chr_hot', shade=4)
        m.paint((56, 60), (y, y), (13, 13), 'orange', shade=6)
    m.paint((20, 66), (-1, 1), (15, 15), 'orange', shade=1)           # underside channel
    # the bar slung under the fore-end on a strut, a hot stripe along it
    m.box((21, 34), (-2, 2), (16, 18), 'orange')
    m.box((31, 34), (-2, 2), (14, 16), 'orange', shade=2)
    m.box((21, 21), (-2, 2), (16, 18), 'orange', shade=6)
    for y in (-2, 2):
        m.paint((23, 32), (y, y), (17, 17), 'chr_hot', shade=5)
    # magazine: black, ribbed, raked back
    for i, z in enumerate(range(16, 26)):
        x0 = 41 + int(i * 0.45)
        m.box((x0, x0 + 10), (-2, 2), (z, z), 'black')
        m.paint((x0, x0 + 10), (-2, 2), (z, z), 'navy', shade=2 if i % 2 else 0)
    m.paint((45, 55), (-2, 2), (25, 25), 'black', shade=1)
    # trigger guard and trigger
    m.box((57, 57), (-1, 1), (16, 19), 'orange', shade=1)
    m.box((57, 65), (-1, 1), (20, 20), 'orange', shade=1)
    m.box((61, 62), (0, 0), (16, 17), 'black', shade=3)
    m.box((62, 62), (0, 0), (18, 18), 'black', shade=3)


def stock(m):
    # raked grip, 5 wide, and the strut from the butt down to its heel (the skeleton stock of the pickup)
    for i, z in enumerate(range(14, 26)):
        x0 = 65 + int(i * 0.3)
        m.box((x0 + 1, x0 + 4), (-2, 2), (z, z), 'orange', shade=3)
        m.box((x0, x0 + 5), (-1, 1), (z, z), 'orange', shade=4)
        m.paint((x0 + 5, x0 + 5), (-1, 1), (z, z), 'orange', shade=1)
        if i % 3 == 1:
            m.paint((x0 + 1, x0 + 4), (-2, -2), (z, z), 'orange', shade=1)
            m.paint((x0 + 1, x0 + 4), (2, 2), (z, z), 'orange', shade=1)
    m.box((68, 79), (-2, 2), (26, 27), 'orange', shade=2)
    m.box((78, 79), (-2, 2), (11, 27), 'orange', shade=3)
    m.paint((79, 79), (-2, 2), (12, 27), 'orange', shade=1)
    m.paint((69, 77), (0, 0), (27, 27), 'chr_hot', shade=4)


PARTS = {
    'chronolator_cage': (cage, 'Chronolator barrel: a shaft of dark drums in an open blue cage 9 wide (light top rails and '
                               'cross bars, windowed side walls, muzzle plate with the bore, a raised pale plate on each flank).'),
    'chronolator_frames': (frames, 'Chronolator frames: four square orange frames 15 across standing round the cage, leaning '
                                   'back at the top, bevel shaded.'),
    'chronolator_receiver': (receiver, 'Chronolator upper receiver: orange box with a faceted ribbed roof, the blue rail along '
                                       'each flank, black slot, hot markings, butt plate with a lamp.'),
    'chronolator_frame': (frame, 'Chronolator lower frame: sloped fore-end, the slung bar with a hot stripe, black ribbed raked '
                                 'magazine, trigger guard and trigger.'),
    'chronolator_stock': (stock, 'Chronolator grip and skeleton stock: raked 5-wide grip, heel bar and the strut up to the butt.'),
}
