"""Alien Armageddon: Shelly's pistol (HUD 7680-7685, pickup 7678): a chrome Desert Eagle on a black frame."""

BARREL = ((1, 1), (2, 2), (3, 2), (4, 3), (5, 3))  # z, half width: the triangular Desert Eagle section
SLIDE = ((1, 2), (2, 3), (3, 3), (4, 3), (5, 3))


def gun(m):
    # fixed barrel with its top rib, then the wider slide behind the chamber step
    for z, hw in BARREL:
        m.box((0, 16), (-hw, hw), (z, z), 'silver')
    for z, hw in SLIDE:
        m.box((17, 35), (-hw, hw), (z, z), 'silver')
    m.paint((0, 16), (-1, 1), (1, 1), 'silver', shade=6)
    m.paint((0, 16), (0, 0), (1, 1), 'steel', shade=3)                     # rib groove
    m.paint((17, 35), (-2, 2), (1, 1), 'silver', shade=5)
    m.paint((0, 35), (-3, 3), (5, 5), 'steel', shade=4)                    # the darker lower flat
    m.paint((16, 17), (-3, 3), (1, 5), 'steel', shade=2)                   # chamber step
    # muzzle: big bore
    m.paint((0, 0), (-3, 3), (2, 5), 'steel', shade=5)
    m.paint((0, 0), (-1, 1), (2, 4), 'black', shade=0)
    m.paint((0, 0), (0, 0), (1, 1), 'steel', shade=6)
    # ejection port, top right
    m.box((20, 23), (-2, -1), (1, 1), None)
    m.box((20, 23), (-3, -3), (2, 2), None)
    m.box((20, 23), (-2, -1), (2, 2), 'gunmetal', shade=1)
    # sights
    m.box((1, 2), (0, 0), (0, 0), 'black', shade=2)
    m.box((31, 34), (-2, 2), (0, 0), 'black', shade=3)
    m.box((31, 34), (0, 0), (0, 0), None)
    m.paint((34, 34), (-1, -1), (0, 0), 'white', shade=5)
    m.paint((34, 34), (1, 1), (0, 0), 'white', shade=5)
    for side in (-3, 3):
        for x in (25, 27, 29, 31, 33):                                     # serrations
            m.paint((x, x), (side, side), (2, 5), 'steel', shade=2)
        m.paint((29, 30), (side, side), (2, 3), 'black', shade=2)          # safety lever
        m.paint((29, 29), (side, side), (2, 2), 'black', shade=4)
        m.paint((4, 13), (side, side), (4, 4), 'steel', shade=2)           # barrel flute line
    # slide back: dark plate, hammer
    m.paint((35, 35), (-3, 3), (1, 5), 'steel', shade=2)
    m.paint((35, 35), (0, 0), (2, 3), 'black', shade=1)
    m.box((36, 37), (0, 0), (3, 5), 'black', shade=3)
    # black frame: rails, the dust cover block, trigger guard, trigger
    m.box((1, 36), (-2, 2), (6, 7), 'black')
    m.paint((1, 36), (-2, 2), (6, 6), 'black', shade=4)
    m.box((10, 19), (-2, 2), (8, 10), 'black')
    m.box((10, 11), (-2, 2), (9, 10), None)
    m.box((12, 12), (-2, 2), (10, 10), None)
    for x in (13, 15, 17):
        m.paint((x, x), (-2, 2), (8, 9), 'black', shade=5)
    m.box((19, 20), (-1, 1), (8, 12), 'black', shade=3)
    m.box((20, 27), (-1, 1), (13, 13), 'black', shade=2)
    m.box((24, 24), (0, 0), (8, 10), 'steel', shade=4)
    m.box((25, 25), (0, 0), (8, 9), 'steel', shade=3)
    m.box((36, 39), (-1, 1), (7, 8), 'black', shade=3)                     # beavertail
    m.box((38, 39), (-1, 1), (7, 7), None)
    # fat rubber grip, 5 wide, slightly raked, finger swell on the front strap
    for z in range(8, 24):
        t = (z - 8) / 15.0
        xf, xb = 27 + int(round(1.5 * t)), 37 + int(round(1.5 * t))
        if z in (15, 16, 17):
            xf -= 1
        m.box((xf, xb), (-1, 1), (z, z), 'rubber')
        m.box((xf + 1, xb - 1), (-2, 2), (z, z), 'rubber', shade=4 if z % 2 else 3)
    m.box((28, 39), (-2, 2), (23, 23), 'black', shade=1)
    for side in (-2, 2):
        m.paint((31, 35), (side, side), (10, 10), 'rubber', shade=6)
        m.paint((33, 33), (side, side), (13, 13), 'steel', shade=4)        # medallion


PARTS = {
    'shelly_pistol_gun': (gun, 'Shelly pistol: chrome Desert Eagle, triangular ribbed barrel, wider slide with serrations '
                               'and safety, black frame with the deep dust cover, fat black rubber grip.'),
}
