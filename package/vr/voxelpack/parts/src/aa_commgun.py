"""Alien Armageddon commando gun (HUD 17495-17498, pickup 17494): the alien commander's cannon carried as a
gun: a fat armoured grey housing with a stepped nose and a lens, a raised stepped deck and a recessed button
panel on top, a cell window on the right, a black strap round the rear with a carrying loop, a mounting block
underneath and a handle. Original shapes; AA's voxel and tiles were looked at as reference only."""

CZ = 9                   # the housing's axis (z)


def housing(m):
    # stepped round nose
    m.lathe('x', (0, CZ), [(0, 3.0), (2, 3.4), (3, 4.6), (6, 5.0), (7, 6.4), (10, 7.0)], 'steel')
    m.cyl('x', (0, CZ), 3.2, (2, 2), 'gunmetal')
    m.cyl('x', (0, CZ), 5.0, (6, 6), 'gunmetal')
    m.cyl('x', (0, CZ), 2.0, (0, 0), 'black', shade=0)
    # main housing: an eight-sided shell, 15 wide and 13 high, tapering at the rear
    m.box((9, 44), (-7, 7), (CZ - 4, CZ + 4), 'steel')
    m.box((9, 44), (-6, 6), (CZ - 5, CZ + 5), 'steel')
    m.box((9, 44), (-5, 5), (CZ - 6, CZ + 6), 'steel')
    m.box((45, 46), (-6, 6), (CZ - 4, CZ + 4), 'gunmetal')
    m.box((45, 46), (-5, 5), (CZ - 5, CZ + 5), 'gunmetal')
    m.box((47, 47), (-4, 4), (CZ - 3, CZ + 3), 'gunmetal')
    m.paint((47, 47), (-2, 2), (CZ - 1, CZ + 1), 'black', shade=1)        # rear plate
    # raised stepped deck along the left of the top, a ridge down its edge
    m.box((13, 40), (0, 5), (1, 2), 'steel')
    m.box((18, 34), (1, 4), (0, 0), 'steel')
    m.wedge((10, 13), (0, 5), (1, 2), 'steel', ('x', 'z', 2, 0))
    m.paint((13, 40), (0, 0), (1, 2), 'gunmetal', shade=2)
    m.paint((14, 39), (5, 5), (1, 1), 'silver', shade=6)
    # recessed panel on the right of the top with two buttons
    m.box((22, 33), (-5, -1), (3, 3), 'gunmetal', shade=1)
    m.box((22, 33), (-5, -1), (2, 2), None)
    m.box((25, 26), (-4, -3), (2, 2), 'green', shade=5)
    m.box((29, 30), (-4, -3), (2, 2), 'green', shade=5)
    m.paint((21, 21), (-5, -1), (3, 3), 'silver', shade=5)
    m.paint((34, 34), (-5, -1), (3, 3), 'silver', shade=5)
    # panel lines round the shell, a seam along each side
    for x in (12, 20, 41):
        m.paint((x, x), (-7, 7), (CZ - 6, CZ + 6), 'gunmetal', shade=2, only='steel')
    m.paint((12, 41), (7, 7), (CZ + 1, CZ + 1), 'gunmetal', shade=1)
    m.paint((12, 41), (-7, -7), (CZ + 3, CZ + 3), 'gunmetal', shade=1)
    # cell window on the right side: three dark cells in a frame; a dial ahead of it
    m.paint((23, 33), (-7, -7), (CZ - 3, CZ), 'silver', shade=5)
    for x0 in (24, 27, 30):
        m.paint((x0, x0 + 1), (-7, -7), (CZ - 2, CZ - 1), 'black', shade=0)
    m.cyl('y', (16, CZ - 1), 1.6, (-8, -8), 'gunmetal')
    # knob on the right
    m.cyl('y', (36, CZ + 2), 1.4, (-9, -8), 'gunmetal')


def carry(m):
    # black strap round the rear of the housing and the carrying loop on top
    m.box((36, 38), (-8, 8), (CZ - 4, CZ + 4), 'black')
    m.box((36, 38), (-7, 7), (CZ - 5, CZ + 5), 'black')
    m.box((36, 38), (-6, 6), (CZ - 6, CZ + 6), 'black')
    m.box((36, 38), (-5, 5), (CZ - 7, CZ + 7), 'black')
    m.box((36, 38), (-7, 7), (CZ - 4, CZ + 4), None)
    m.box((36, 38), (-6, 6), (CZ - 5, CZ + 5), None)
    m.box((36, 38), (-5, 5), (CZ - 6, CZ + 6), None)
    m.cyl('y', (43, 1), 3.4, (-1, 1), 'black', hollow=2.1)
    m.box((37, 40), (-1, 1), (1, 2), 'black')
    # mounting block under the front half
    m.box((14, 29), (-4, 4), (CZ + 6, CZ + 9), 'steel')
    m.box((16, 27), (-3, 3), (CZ + 10, CZ + 11), 'gunmetal')
    m.paint((14, 29), (-4, 4), (CZ + 9, CZ + 9), 'gunmetal', shade=2)
    # handle (raked), guard bar from the block, trigger
    for i, z in enumerate(range(CZ + 6, CZ + 17)):
        x0 = 35 + (i + 1) // 3
        m.box((x0, x0 + 6), (-2, 2), (z, z), 'black')
    m.box((30, 36), (-1, 1), (CZ + 11, CZ + 11), 'gunmetal', shade=2)
    m.box((32, 33), (0, 0), (CZ + 7, CZ + 8), 'silver', shade=3)


PARTS = {
    'aa_commgun_housing': (housing, 'Commando gun housing: stepped round nose, eight-sided shell, raised stepped deck, '
                                    'recessed button panel, cell window, dial and knob.'),
    'aa_commgun_carry': (carry, 'Commando gun strap round the rear, carrying loop, mounting block, handle, guard bar, trigger.'),
}
