"""Alien Armageddon D.E.A.'s shotgun (HUD 21946-21951, pickup 21945): a wide slab of a gun: a central body
with a rail, two sight posts and a silver vent grille on top, an armoured pod on each side (orange lights on
the left one, blue on the right), a white muzzle plate, a lower rail with orange slots, a fat ribbed tube with
a blue light bar as the rear, a silver end cap and a blue skeleton stock behind the pistol grip. Original
shapes; AA's voxel and tiles were looked at as reference only."""


def body(m):
    # central body and the two side pods (17 wide over all), outer top edges bevelled
    m.box((3, 52), (-3, 3), (2, 12), 'gunmetal')
    for s in (-1, 1):
        m.box((4, 50), (4 * s, 8 * s) if s > 0 else (-8, -4), (3, 10), 'gunmetal')
        m.box((4, 50), (8 * s, 8 * s), (3, 3), None)
        m.box((4, 50), (8 * s, 8 * s), (10, 10), None)
    for x in (14, 26, 38):                                                # armour plate joints across the pods
        m.paint((x, x), (-8, -4), (3, 10), 'black', shade=1)
        m.paint((x, x), (4, 8), (3, 10), 'black', shade=1)
    m.paint((4, 50), (-8, 8), (3, 3), 'steel', only='gunmetal')           # worn top faces of the pods
    for x in (14, 26, 38):
        m.paint((x, x), (-8, 8), (3, 3), 'black', shade=1, only='steel')
    # rail along the top of the central body, two sight posts, a silver vent grille between them
    m.box((6, 50), (-2, 2), (0, 1), 'black')
    for x0 in (18, 42):
        m.box((x0, x0 + 2), (-2, 2), (-3, -1), 'gunmetal')
        m.box((x0, x0 + 2), (0, 0), (-3, -3), None)
    for x in range(22, 41, 2):
        m.box((x, x), (-1, 1), (-1, -1), 'silver', shade=6)
    m.box((22, 40), (-1, 1), (0, 0), 'black', shade=0)
    # white muzzle plate across the whole front with the bore and the pod mouths
    m.box((0, 3), (-3, 3), (1, 12), 'white')
    m.box((0, 3), (-8, 8), (3, 10), 'white')
    m.box((0, 3), (-8, -8), (3, 3), None)
    m.box((0, 3), (8, 8), (3, 3), None)
    m.box((0, 3), (-8, -8), (10, 10), None)
    m.box((0, 3), (8, 8), (10, 10), None)
    m.cyl('x', (0, 6), 2.0, (0, 1), 'black', shade=0)
    for y in (-6, 6):
        m.box((0, 1), (y - 1, y + 1), (5, 8), 'black', shade=1)
    # lower rail with slots
    m.box((6, 50), (-2, 2), (13, 15), 'gunmetal')
    m.box((6, 50), (-1, 1), (16, 16), 'black')
    # angled fore grip
    for i, z in enumerate(range(16, 22)):
        m.box((16 + i // 2, 21 + i // 2), (-2, 2), (z, z), 'black')


def rear(m):
    # fat ribbed tube out of the back of the body, silver end cap
    m.cyl('x', (0, 7), 4.4, (53, 82), 'navy')
    for x in range(55, 82, 3):
        m.cyl('x', (0, 7), 4.8, (x, x), 'black')
    m.cyl('x', (0, 7), 4.8, (83, 85), 'silver')
    m.cyl('x', (0, 7), 3.6, (86, 86), 'steel')
    m.box((51, 54), (-4, 4), (2, 12), 'gunmetal')                         # collar where it meets the body
    # pistol grip, trigger guard, trigger
    for i, z in enumerate(range(12, 23)):
        x0 = 54 + (i + 1) // 3
        m.box((x0, x0 + 6), (-2, 2), (z, z), 'black')
    m.box((47, 47), (-1, 1), (16, 18), 'black', shade=2)
    m.box((47, 55), (-1, 1), (19, 19), 'black', shade=2)
    m.box((51, 52), (0, 0), (16, 17), 'silver', shade=3)
    # blue skeleton stock: a bar from the grip's foot to a strut under the end cap
    m.box((60, 80), (-2, 2), (21, 22), 'toyblue')
    for i, z in enumerate(range(12, 22)):
        x0 = 77 + i // 5
        m.box((x0, x0 + 3), (-2, 2), (z, z), 'toyblue')
    m.paint((57, 62), (-2, 2), (20, 22), 'toyblue')                       # blue toe on the grip


PARTS = {
    'aa_dea_shotgun_body': (body, 'D.E.A. shotgun body: central block with rail, sight posts and silver vent grille, two '
                                  'armoured side pods, white muzzle plate, lower rail, angled fore grip.'),
    'aa_dea_shotgun_rear': (rear, 'D.E.A. shotgun rear: fat ribbed tube, silver end cap, pistol grip, trigger guard, blue '
                                  'skeleton stock.'),
}
