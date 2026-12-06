"""Alien Armageddon: Shelly's heavy pistol (HUD 10378-10383): the Desert Eagle in black with the long hunting
barrel."""

MATERIALS = {'blacksteel': ([1, 2, 3, 4, 5, 7, 9], (44, 44, 52))}   # the blacked slide: darker than gunmetal
O = 8                                               # the long barrel adds 8 voxels ahead of the standard gun
BARREL = ((1, 1), (2, 2), (3, 2), (4, 3), (5, 3))   # z, half width: the triangular Desert Eagle section
SLIDE = ((1, 2), (2, 3), (3, 3), (4, 3), (5, 3))


def gun(m):
    # long barrel: a slim ribbed tube standing 12 voxels out of the barrel block
    m.box((0, O + 3), (-1, 1), (1, 1), 'steel')
    m.box((0, O + 3), (-2, 2), (2, 3), 'steel')
    m.box((0, O + 3), (-1, 1), (4, 4), 'steel')
    for z, hw in BARREL:
        m.box((O + 4, O + 16), (-hw, hw), (z, z), 'blacksteel')
    for z, hw in SLIDE:
        m.box((O + 17, O + 35), (-hw, hw), (z, z), 'blacksteel')
    # the bright top rib running the whole barrel, with its groove and cross cuts
    m.paint((0, O + 16), (-1, 1), (1, 1), 'steel', shade=6)
    m.paint((0, O + 16), (0, 0), (1, 1), 'blacksteel', shade=2)
    for x in range(3, O + 15, 3):
        m.paint((x, x), (-1, 1), (1, 1), 'blacksteel', shade=3)
    m.paint((O + 17, O + 35), (-2, 2), (1, 1), 'blacksteel', shade=5)
    m.paint((O + 16, O + 17), (-3, 3), (1, 5), 'black', shade=1)           # chamber step
    m.paint((O + 4, O + 4), (-3, 3), (2, 5), 'blacksteel', shade=5)          # shoulder of the barrel block
    # muzzle: big bore
    m.paint((0, 0), (-2, 2), (1, 4), 'steel', shade=5)
    m.paint((0, 0), (-1, 1), (2, 3), 'black', shade=0)
    # ejection port, top right
    m.box((O + 20, O + 23), (-2, -1), (1, 1), None)
    m.box((O + 20, O + 23), (-3, -3), (2, 2), None)
    m.box((O + 20, O + 23), (-2, -1), (2, 2), 'black', shade=0)
    # sights: green bead at the muzzle, black rear block with two red dots
    m.box((1, 2), (0, 0), (0, 0), 'black', shade=2)
    m.paint((2, 2), (0, 0), (0, 0), 'green', shade=6)
    m.box((O + 30, O + 34), (-2, 2), (0, 0), 'black', shade=3)
    m.box((O + 30, O + 34), (0, 0), (0, 0), None)
    m.paint((O + 34, O + 34), (-1, -1), (0, 0), 'red', shade=6)
    m.paint((O + 34, O + 34), (1, 1), (0, 0), 'red', shade=6)
    for side in (-3, 3):
        for x in (25, 27, 29, 31, 33):                                     # serrations
            m.paint((O + x, O + x), (side, side), (2, 5), 'steel', shade=1)
        m.paint((O + 29, O + 30), (side, side), (2, 3), 'steel', shade=3)  # safety lever
        m.paint((O + 29, O + 29), (side, side), (2, 2), 'steel', shade=5)
        m.paint((O + 5, O + 22), (side, side), (4, 4), 'navy', shade=3)    # the blued flat along the flank
        m.paint((O + 5, O + 22), (side, side), (5, 5), 'navy', shade=1)
    # slide back: plate, hammer
    m.paint((O + 35, O + 35), (-3, 3), (1, 5), 'blacksteel', shade=3)
    m.paint((O + 35, O + 35), (0, 0), (2, 3), 'black', shade=0)
    m.box((O + 36, O + 37), (0, 0), (3, 5), 'steel', shade=4)
    # frame: black rails, steel dust cover block and trigger guard (pale in HUD 10383), trigger
    m.box((O + 5, O + 36), (-2, 2), (6, 7), 'black')
    m.paint((O + 5, O + 36), (-2, 2), (6, 6), 'black', shade=4)
    m.box((O + 10, O + 19), (-2, 2), (8, 10), 'steel')
    m.box((O + 10, O + 11), (-2, 2), (9, 10), None)
    m.box((O + 12, O + 12), (-2, 2), (10, 10), None)
    for x in (13, 15, 17):
        m.paint((O + x, O + x), (-2, 2), (8, 9), 'blacksteel', shade=2)
    m.box((O + 19, O + 20), (-1, 1), (8, 12), 'steel', shade=4)
    m.box((O + 20, O + 27), (-1, 1), (13, 13), 'steel', shade=3)
    m.box((O + 24, O + 24), (0, 0), (8, 10), 'black', shade=3)
    m.box((O + 25, O + 25), (0, 0), (8, 9), 'black', shade=2)
    m.box((O + 36, O + 39), (-1, 1), (7, 8), 'steel', shade=4)             # beavertail
    m.box((O + 38, O + 39), (-1, 1), (7, 7), None)
    # fat rubber grip, 5 wide, slightly raked, finger swell on the front strap
    for z in range(8, 24):
        t = (z - 8) / 15.0
        xf, xb = O + 27 + int(round(1.5 * t)), O + 37 + int(round(1.5 * t))
        if z in (15, 16, 17):
            xf -= 1
        m.box((xf, xb), (-1, 1), (z, z), 'rubber')
        m.box((xf + 1, xb - 1), (-2, 2), (z, z), 'rubber', shade=4 if z % 2 else 3)
    m.box((O + 28, O + 39), (-2, 2), (23, 23), 'black', shade=1)
    for side in (-2, 2):
        m.paint((O + 31, O + 35), (side, side), (10, 10), 'rubber', shade=6)
        m.paint((O + 33, O + 33), (side, side), (13, 13), 'red', shade=4)  # medallion


PARTS = {
    'shelly_heavy_pistol_gun': (gun, 'Shelly heavy pistol: black Desert Eagle with the long ribbed steel barrel, green front '
                                     'bead, red rear dots, blued flank, steel dust cover and guard, black rubber grip.'),
}
