"""Alien Armageddon Mando's PMP shotgun (HUD 20656-20661, pickup 20655): a sci-fi pump gun: a riveted grey top
shroud over a blue slotted side band, a white muzzle block, a dark lower body with a ribbed pale pump, a blue
rear housing with a red mark, a black butt tube and a skeleton pistol-grip stock. Original shapes; AA's voxel
and tiles were looked at as reference only."""


def upper(m):
    # white muzzle block with the bore
    m.box((0, 3), (-3, 3), (1, 8), 'white')
    m.box((0, 3), (-2, 2), (0, 9), 'white')
    m.cyl('x', (0, 5), 1.6, (0, 1), 'black', shade=0)
    m.paint((2, 2), (-3, 3), (0, 9), 'silver', shade=2)
    # blue band with dark window slots, the barrel behind it
    m.box((4, 57), (-3, 3), (3, 7), 'toyblue')
    for x in range(7, 56, 5):
        m.paint((x, x + 2), (-3, 3), (5, 5), 'navy', shade=1)
        m.paint((x, x + 2), (-3, 3), (4, 4), 'lblue', shade=6)
    # grey riveted shroud over the top, 7 wide with bevelled edges and a raised spine
    m.box((4, 58), (-3, 3), (0, 2), 'steel')
    m.box((4, 58), (-2, 2), (-1, -1), 'steel')
    m.box((4, 58), (-4, 4), (2, 2), 'steel')                              # the shroud's lip overhangs the blue band
    for x in range(9, 56, 8):
        m.paint((x, x), (-2, 2), (-1, -1), 'gunmetal', shade=2)           # plate joints
        m.paint((x + 3, x + 3), (-2, -2), (-1, -1), 'white', shade=6)     # rivets
        m.paint((x + 3, x + 3), (2, 2), (-1, -1), 'white', shade=6)
    m.box((5, 7), (-1, 1), (-3, -2), 'gunmetal')                          # front sight block
    m.box((6, 6), (0, 0), (-3, -3), None)
    # rear housing: blue, humped, with a red mark where it meets the shroud
    m.box((57, 72), (-3, 3), (0, 9), 'toyblue')
    m.box((57, 72), (-2, 2), (-2, -1), 'toyblue')
    m.wedge((57, 62), (-2, 2), (-2, -1), None, ('x', 'z', 0, 2))
    m.box((57, 62), (-2, 2), (0, 0), 'toyblue')
    m.box((54, 58), (-4, 4), (3, 5), 'red')
    m.paint((60, 70), (-3, 3), (4, 4), 'navy', shade=1)                   # housing slot
    m.paint((64, 66), (-3, 3), (6, 7), 'lblue', shade=6)
    # black butt tube out of the back of the housing
    m.cyl('x', (0, 4), 3.9, (70, 78), 'black')
    m.cyl('x', (0, 4), 3.0, (79, 79), 'black')
    m.cyl('x', (0, 4), 4.1, (73, 73), 'gunmetal')


def lower(m):
    # dark lower body with a round tube under it and the ribbed pale pump
    m.box((5, 54), (-3, 3), (8, 10), 'gunmetal')
    m.cyl('x', (0, 11), 2.4, (5, 48), 'black')
    m.cyl('x', (0, 11), 2.8, (5, 6), 'gunmetal')
    m.cyl('x', (0, 11), 3.6, (16, 34), 'silver')
    m.box((16, 34), (-4, 4), (7, 7), None)
    m.box((16, 34), (-3, 3), (7, 7), 'gunmetal')
    for x in range(17, 34, 3):
        m.paint((x, x), (-4, 4), (8, 15), 'gunmetal', shade=2, only='silver')
    m.wedge((46, 54), (-3, 3), (11, 13), 'gunmetal', ('x', 'z', -3, 0))
    # skeleton stock: raked pistol grip, a bar from its foot to the rear strut
    for i, z in enumerate(range(11, 22)):
        x0 = 50 + (i + 1) // 3
        m.box((x0, x0 + 6), (-2, 2), (z, z), 'black')
    m.box((56, 74), (-2, 2), (20, 21), 'black')
    for i, z in enumerate(range(10, 22)):
        x0 = 70 + i // 4
        m.box((x0, x0 + 3), (-2, 2), (z, z), 'black')
    # trigger guard and trigger
    m.box((43, 43), (-1, 1), (11, 15), 'black', shade=2)
    m.box((43, 51), (-1, 1), (16, 16), 'black', shade=2)
    m.box((47, 48), (0, 0), (12, 13), 'silver', shade=3)


PARTS = {
    'aa_pmp_upper': (upper, 'PMP upper: white muzzle block, blue slotted band, riveted grey shroud with a front sight, '
                            'humped blue rear housing with a red mark, black butt tube.'),
    'aa_pmp_lower': (lower, 'PMP lower: dark body, round tube, ribbed pale pump, skeleton pistol-grip stock, trigger guard.'),
}
