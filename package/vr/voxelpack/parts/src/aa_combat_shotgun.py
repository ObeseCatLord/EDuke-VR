"""Alien Armageddon Duke combat shotgun (HUD 8910-8915, pickup 8909): a dark bullpup shotgun with a fat silver
tube along its top, a rail carried on posts above it, a ribbed pump, a drum magazine behind the pistol grip
and green atomic trefoils on its sides. Original shapes; AA's voxel and tiles were looked at as reference only."""


def gun(m):
    # barrel and magazine tube poking out of the shroud
    m.cyl('x', (0, 5), 1.7, (0, 12), 'steel')
    m.cyl('x', (0, 5), 2.4, (0, 1), 'gunmetal')                           # muzzle ring
    m.cyl('x', (0, 5), 0.9, (0, 1), 'black', shade=0)
    m.cyl('x', (0, 9), 1.4, (3, 12), 'gunmetal')
    m.box((6, 7), (-1, 1), (4, 10), 'gunmetal')                           # barrel clamp
    # body: a 7-wide shell with bevelled lower edges, deeper behind the grip (bullpup receiver)
    m.box((10, 74), (-3, 3), (4, 10), 'gunmetal')
    m.box((10, 74), (-2, 2), (11, 11), 'gunmetal')
    m.wedge((8, 10), (-3, 3), (4, 11), 'gunmetal', ('x', 'z', 3, 0))
    m.box((48, 74), (-3, 3), (11, 12), 'gunmetal')
    m.wedge((66, 74), (-3, 3), (11, 14), 'gunmetal', ('x', 'z', -3, 0))
    # the fat silver tube lying in the top of the body
    m.cyl('x', (0, 3), 3.4, (12, 56), 'silver')
    m.cyl('x', (0, 3), 3.6, (11, 12), 'gunmetal')
    m.cyl('x', (0, 3), 3.6, (33, 34), 'gunmetal')                         # tube clamps (the rail posts stand on them)
    m.cyl('x', (0, 3), 3.6, (55, 57), 'gunmetal')
    for x in range(15, 31, 2):                                            # highlight streak along the tube
        m.paint((x, x + 1), (-1, 0), (0, 0), 'white', shade=6)
    # cheek block and butt
    m.box((57, 76), (-3, 3), (1, 4), 'gunmetal')
    m.box((57, 76), (-2, 2), (0, 0), 'gunmetal')
    m.box((75, 77), (-3, 3), (1, 13), 'black')                            # butt pad
    m.box((75, 77), (-3, 3), (1, 1), None)
    for x in (61, 65, 69):                                                # panel grooves on the stock
        m.paint((x, x), (-3, 3), (2, 9), 'black', shade=2)
    # ribbed pump under the front
    m.box((13, 33), (-3, 3), (9, 13), 'black')
    m.box((13, 33), (-2, 2), (14, 14), 'black')
    for x in range(15, 33, 3):
        m.paint((x, x), (-3, 3), (9, 14), 'gunmetal', shade=4)
    # pistol grip (raked back), trigger guard, trigger
    for i, z in enumerate(range(12, 23)):
        x0 = 39 + (i + 1) // 3
        m.box((x0, x0 + 6), (-2, 2), (z, z), 'black')
    m.box((40, 46), (-2, 2), (11, 11), 'black')
    m.box((34, 34), (-1, 1), (11, 15), 'black', shade=2)
    m.box((34, 40), (-1, 1), (16, 16), 'black', shade=2)
    m.box((37, 38), (0, 0), (12, 13), 'steel', shade=3)
    # drum magazine behind the grip, axis along the gun, ribbed, with a hub
    m.cyl('x', (0, 16), 5.6, (52, 67), 'gunmetal')
    for x in (53, 57, 62, 66):
        m.cyl('x', (0, 16), 6.0, (x, x), 'black')
    m.cyl('x', (0, 16), 2.0, (51, 51), 'steel')
    m.cyl('x', (0, 16), 2.0, (68, 68), 'steel')
    m.box((54, 65), (-2, 2), (10, 12), 'black')                           # magazine well


def rail(m):
    # sight rail on three posts, with gaps under it
    m.box((12, 58), (-1, 1), (-4, -3), 'black')
    for x in range(14, 58, 3):
        m.paint((x, x), (-1, 1), (-4, -4), 'gunmetal', shade=5)           # rail slots
    for x0 in (12, 33, 55):
        m.box((x0, x0 + 2), (-1, 1), (-2, 0), 'black')
        m.box((x0, x0 + 2), (-2, 2), (-1, 0), 'black')
    # rear sight block with a green dot facing the shooter
    m.box((56, 60), (-2, 2), (-7, -3), 'black')
    m.box((56, 60), (0, 0), (-7, -6), None)
    m.box((61, 61), (-1, 1), (-5, -4), 'green', shade=6)
    # front sight: a ring on a post over the muzzle, and the green-finned block behind it
    m.cyl('x', (0, -2), 2.2, (3, 3), 'gunmetal', hollow=1.2)
    m.box((3, 3), (0, 0), (0, 3), 'gunmetal')
    m.box((8, 12), (-2, 2), (-1, 0), 'black')
    for x in (8, 10, 12):
        m.box((x, x), (1, 2), (-2, -1), 'green', shade=6)
        m.box((x, x), (-2, -1), (-2, -1), 'green', shade=6)


PARTS = {
    'aa_combat_shotgun_gun': (gun, 'Combat shotgun: barrel and magazine tube, 7-wide bullpup body with the fat silver tube '
                                   'in its top, ribbed pump, raked pistol grip with guard, ribbed drum magazine, butt.'),
    'aa_combat_shotgun_rail': (rail, 'Combat shotgun sights: slotted rail on three posts, rear sight block with a green dot, '
                                     'ring front sight and the green-finned block.'),
}
