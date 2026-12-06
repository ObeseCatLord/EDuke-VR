"""Alien Armageddon: Mando's wrist blaster (HUD 20649-20650): a blue forearm gauntlet with a raised shroud plate
over a red-lensed launcher. A worn item: the hand is ahead of its front end, the forearm inside."""

MATERIALS = {'mandoblue': ([224, 87, 89, 91, 93, 95, 65], (50, 70, 150))}   # the armour's deep blue
L = 36                                              # sleeve length (wrist at x = 0, elbow end at x = 35)


def _r(x):
    return 5.6 + 2.6 * max(0, min(L - 1, x)) / (L - 1)


def sleeve(m):
    # the armoured sleeve: a tube widening from the wrist to the elbow end, slightly flattened on top
    for x in range(L):
        m.cyl('x', (0, 0), _r(x), (x, x), 'mandoblue', squash=0.94)
    # black ribbed cuff at the wrist
    for x in range(0, 4):
        m.cyl('x', (0, 0), _r(x) - (0.2 if x % 2 else 0.9), (x, x), 'black', squash=0.94, shade=3 if x % 2 else 1)
    # plate ridges round the sleeve behind the shroud, each with a dark seam behind it
    for x in (17, 24, 31):
        m.cyl('x', (0, 0), _r(x) + 1.0, (x, x), 'mandoblue', squash=0.94, hollow=_r(x) - 0.5, shade=5)
        m.cyl('x', (0, 0), _r(x + 1), (x + 1, x + 1), 'navy', squash=0.94, hollow=_r(x + 1) - 1.2, shade=2)
    # open elbow end: hollow three voxels deep with a dark inner wall
    for x in range(L - 3, L):
        m.cyl('x', (0, 0), _r(x) - 1.6, (x, x), None, squash=0.94)
    m.cyl('x', (0, 0), _r(L - 4) - 1.2, (L - 4, L - 4), 'black', squash=0.94, shade=0)
    m.cyl('x', (0, 0), _r(L - 1), (L - 1, L - 1), 'mandoblue', squash=0.94, hollow=_r(L - 1) - 1.7, shade=6)
    # the round boss on the outer flank (HUD 20649): two rings and a stud
    rows = ('..ooo..', '.o...o.', 'o..l..o', 'o.lsl.o', 'o..l..o', '.o...o.', '..ooo..')
    m.decal('right', (21, -1), rows, {'o': ['navy', 2], 'l': ['mandoblue', 6], 's': ['navy', 1]})
    # light edge along the top
    m.paint((4, 16), (-1, 1), (-9, -5), 'mandoblue', shade=5, only='mandoblue')


def shroud(m):
    # the hood: a plate three voxels thick lying on the sleeve at its back edge (x = 15) and rising to the
    # front and to the outer (-y) side, overhanging the wrist; front edge cut at an angle
    xb, ov = 15, 7
    plate = {}
    for y in range(-8, 8):
        o = (7 - y) / 15.0                          # 0 inner edge, 1 outer edge
        xf = -int(round(ov * (0.35 + 0.65 * o)))
        for x in range(xf, xb + 1):
            t = (xb - x) / float(xb + ov)
            plate[(x, y)] = int(round(-_r(x) * 0.94 - 1 - (3.5 * t + 5.0 * o * t)))
    for (x, y), z in plate.items():
        edge = any((x + dx, y + dy) not in plate for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1)))
        m.box((x, x), (y, y), (z, z), 'mandoblue', shade=6 if edge else 5)
        m.box((x, x), (y, y), (z + 1, z + 1), 'mandoblue', shade=3)
        m.box((x, x), (y, y), (z + 2, z + 2), 'navy', shade=2)
    for x in range(-2, xb):                         # crease line down the plate (HUD 20649)
        if (x, -2) in plate:
            m.paint((x, x), (-2, -2), (plate[(x, -2)], plate[(x, -2)]), 'mandoblue', shade=3)
    # closed on the inner side: a wall from the plate down to the sleeve
    for x in range(-2, xb + 1):
        for y in (6, 7):
            if (x, y) in plate:
                m.box((x, x), (y, y), (plate[(x, y)] + 3, -3), 'mandoblue', shade=2)
    # launcher in the gap, set back from the outer edge: dark block, red lens with a bright centre facing out,
    # a grey mount and two copper prongs behind it
    for x in range(-1, 12):
        for y in range(-5, 6):
            if (x, y) in plate:
                z0 = plate[(x, y)] + 3
                if z0 <= -4:
                    m.box((x, x), (y, y), (z0, -4), 'black', shade=1)
    zc = (plate[(3, -5)] + 3 - 5) // 2
    m.cyl('y', (3, zc), 2.3, (-7, -6), 'black', shade=3)
    m.cyl('y', (3, zc), 1.6, (-7, -7), 'red', shade=4)
    m.box((3, 3), (-7, -7), (zc, zc), 'red', shade=6)
    m.box((6, 7), (-6, -6), (zc, zc + 1), 'steel', shade=3)
    m.box((8, 9), (-6, -6), (zc, zc), 'orange', shade=3)
    m.box((8, 10), (-6, -6), (zc + 2, zc + 2), 'orange', shade=3)


PARTS = {
    'mando_wrist_sleeve': (sleeve, 'Mando wrist blaster: blue armoured forearm sleeve widening to the elbow, black ribbed '
                                   'cuff, three plate ridges, hollow elbow end, round boss on the outer flank.'),
    'mando_wrist_shroud': (shroud, 'Mando wrist blaster: raised hood plate over the front half with the launcher under it '
                                   '(dark block, red lens, grey mount, copper prongs), closed on the inner side.'),
}
