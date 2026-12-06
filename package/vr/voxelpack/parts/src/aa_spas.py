"""Alien Armageddon Shelly's SPAS-12 (HUD 7700-7705, pickup 7707), stock removed: a barrel over a magazine
tube, a long weathered heat shield with two rows of oval slots, a ribbed pump, a slab receiver and a pistol
grip at the very rear. Original shapes; AA's voxel and tiles were looked at as reference only."""


def front(m):
    # barrel over the magazine tube, both round, joined by a clamp; blade front sight
    m.cyl('x', (0, 3), 1.9, (0, 58), 'gunmetal')
    m.cyl('x', (0, 3), 1.0, (0, 1), 'black', shade=0)
    m.cyl('x', (0, 8), 1.9, (3, 58), 'gunmetal')
    m.cyl('x', (0, 8), 2.3, (3, 4), 'steel')                              # magazine cap
    m.box((8, 10), (-2, 2), (1, 10), 'gunmetal')
    m.box((8, 10), (-1, 1), (0, 11), 'gunmetal')
    m.box((4, 6), (0, 0), (-1, 0), 'steel')
    m.box((6, 6), (0, 0), (-2, -2), 'steel')
    # heat shield: a half tube over the barrel, wider than it, with two rows of slots
    m.cyl('x', (0, 3.5), 3.9, (17, 56), 'warmgrey')
    m.box((17, 56), (-4, 4), (5, 9), None)
    m.cyl('x', (0, 3), 1.9, (17, 56), 'gunmetal')
    m.cyl('x', (0, 8), 1.9, (17, 56), 'gunmetal')
    m.wedge((14, 17), (-3, 3), (0, 4), 'warmgrey', ('x', 'z', 4, 0))      # the shield's sloped nose
    # ribbed pump round the magazine tube
    m.cyl('x', (0, 7.5), 3.7, (22, 50), 'steel')
    m.box((22, 50), (-4, 4), (0, 4), None)
    m.cyl('x', (0, 3.5), 3.9, (22, 50), 'warmgrey', hollow=2.6)
    m.box((22, 50), (-2, 2), (5, 9), 'steel')
    m.cyl('x', (0, 3), 1.9, (22, 50), 'gunmetal')
    for x in range(23, 50, 3):
        m.paint((x, x), (-4, 4), (6, 12), 'gunmetal', shade=1, only='steel')
    # the shield's slots: two rows along the top, one along each side
    for x in range(19, 54, 5):
        for y in ((-2, -1), (1, 2)):
            m.paint((x, x + 2), y, (-1, 1), 'black', shade=1, only='warmgrey')
        m.paint((x + 2, x + 4), (-4, 4), (3, 3), 'black', shade=1, only='warmgrey')


def receiver(m):
    # slab receiver, 7 wide, top edges bevelled, loading port underneath
    m.box((57, 80), (-3, 3), (0, 10), 'gunmetal')
    m.box((57, 80), (-3, -3), (0, 0), None)
    m.box((57, 80), (3, 3), (0, 0), None)
    m.box((79, 80), (-3, 3), (7, 10), None)
    m.box((58, 68), (-2, 2), (11, 11), 'black')
    m.paint((61, 68), (-3, -3), (3, 5), 'black', shade=1)                 # ejection port (right side)
    m.paint((57, 57), (-3, 3), (0, 10), 'black', shade=2)
    m.paint((70, 70), (-3, 3), (1, 10), 'black', shade=2)
    m.paint((58, 79), (-3, 3), (1, 1), 'steel', shade=4)                  # worn top edge              # panel line
    m.box((74, 76), (-2, 2), (-1, -1), 'black')                        # rear sight
    m.box((74, 76), (0, 0), (-1, -1), None)
    m.box((78, 81), (-2, 2), (2, 6), 'gunmetal')                          # stock hinge lug
    # pistol grip (raked), trigger guard, trigger
    for i, z in enumerate(range(11, 23)):
        x0 = 70 + (i + 1) // 3
        m.box((x0, x0 + 6), (-2, 2), (z, z), 'black')
    m.box((63, 63), (-1, 1), (11, 15), 'gunmetal', shade=2)
    m.box((63, 71), (-1, 1), (16, 16), 'gunmetal', shade=2)
    m.box((67, 68), (0, 0), (12, 13), 'silver', shade=3)


PARTS = {
    'aa_spas_front': (front, 'SPAS-12 front: round barrel over the magazine tube, clamp, blade sight, slotted heat '
                             'shield and the ribbed pump.'),
    'aa_spas_receiver': (receiver, 'SPAS-12 receiver: 7-wide slab with ejection port, rear sight, stock hinge lug, '
                                   'raked pistol grip, trigger guard.'),
}
