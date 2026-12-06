"""Alien Armageddon Duke double-barrel (HUD 18671-18676, pickup 18669): a sawn-off side-by-side shotgun: two
steel barrels, a wooden fore-end, a rounded steel breech with a flat top plate, two hammers and a top lever,
and a sawn-off wooden pistol-grip stock bound with tape. Original shapes; AA's voxel and tiles were looked at
as reference only."""

BY = 2.2                 # barrel axes at y = -BY and +BY
BZ = 3


def barrels(m):
    for y in (-BY, BY):
        m.cyl('x', (y, BZ), 2.5, (0, 40), 'steel')
        m.cyl('x', (y, BZ), 1.5, (0, 1), 'black', shade=0)                # bores
    m.box((0, 40), (0, 0), (1, 1), 'gunmetal')                            # rib in the valley between the barrels
    m.box((2, 40), (0, 0), (5, 5), 'gunmetal')
    m.box((1, 1), (0, 0), (0, 0), 'silver', shade=6)                      # bead
    for x in range(4, 38, 2):                                             # highlight streaks along the tops
        m.paint((x, x), (-3, -2), (0, 1), 'silver', shade=5)
        m.paint((x + 1, x + 1), (2, 3), (0, 1), 'silver', shade=5)
    # wooden fore-end under the barrels, rounded below
    m.cyl('x', (0, 4.5), 3.6, (17, 38), 'wood', squash=0.9)
    m.box((17, 38), (-4, 4), (0, 3), None)
    for y in (-BY, BY):
        m.cyl('x', (y, BZ), 2.5, (17, 38), 'steel')
    m.box((17, 38), (0, 0), (1, 1), 'gunmetal')
    m.box((16, 16), (-2, 2), (5, 7), 'gunmetal')                          # fore-end iron


def breech(m):
    # rounded steel action, 9 wide, with a flat darker top plate
    m.cyl('x', (0, 4), 4.6, (41, 52), 'steel', squash=1.0)
    m.box((41, 52), (-4, 4), (4, 8), 'steel')
    m.box((41, 52), (-3, 3), (9, 9), 'steel')
    m.box((41, 49), (-3, 3), (-1, -1), 'gunmetal')
    m.box((41, 41), (-4, 4), (0, 8), 'gunmetal', shade=2)                 # the joint where the barrels hinge
    m.cyl('x', (0, 4), 4.6, (53, 55), 'steel', r2=3.2)                    # the action narrows into the stock
    # hammers and the top lever
    for y in (-2, 2):
        m.box((50, 51), (y, y), (-2, -1), 'silver', shade=5)
    m.box((51, 58), (0, 0), (-1, -1), 'silver')
    m.box((57, 59), (-1, 1), (0, 0), 'silver')
    # side plates: a darker lower edge and one pin
    m.paint((42, 52), (-5, 5), (8, 9), 'gunmetal')
    m.paint((47, 47), (-5, 5), (4, 4), 'gunmetal', shade=1)
    # trigger guard and the two triggers
    m.box((45, 45), (-1, 1), (10, 12), 'gunmetal', shade=3)
    m.box((45, 54), (-1, 1), (13, 13), 'gunmetal', shade=3)
    m.box((54, 54), (-1, 1), (10, 12), 'gunmetal', shade=3)
    m.box((48, 48), (-1, -1), (10, 11), 'silver', shade=4)
    m.box((50, 50), (1, 1), (10, 11), 'silver', shade=4)


def stock(m):
    # sawn-off pistol-grip stock: 5 wide, swept down, rounded top and belly, cut square at the end
    for x in range(54, 75):
        zc = int(round(4.0 + (x - 54) * 0.42))
        h = 3 if x < 70 else 4
        m.box((x, x), (-2, 2), (zc - 3, zc + h), 'wood')
        m.box((x, x), (-1, 1), (zc - 4, zc + h + 1), 'wood')
    # tape bound round the wrist
    for x in (63, 64, 65, 67, 68, 69):
        m.paint((x, x), (-2, 2), (0, 30), 'steel')
    m.paint((66, 66), (-2, 2), (0, 30), 'steel', shade=1)


PARTS = {
    'aa_atomic_double_barrels': (barrels, 'Double-barrel: two round steel barrels side by side with bores, ribs, bead '
                                          'and the wooden fore-end.'),
    'aa_atomic_double_breech': (breech, 'Double-barrel action: rounded steel breech, top plate, hammers, top lever, '
                                        'trigger guard and two triggers.'),
    'aa_atomic_double_stock': (stock, 'Double-barrel sawn-off wooden pistol-grip stock with a tape binding.'),
}
