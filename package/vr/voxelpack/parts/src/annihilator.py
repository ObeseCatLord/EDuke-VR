"""Alien Armageddon: Mando's Annihilator (HUD 21244-21246): a boxy orange-yellow launcher with a cluster of white
muzzle tips, grey housings on a red rear deck and an orange drum low on the left."""

MATERIALS = {'annihilator_hull': ([199, 210, 212, 214, 216, 218, 220], (232, 150, 50))}
H = 'annihilator_hull'


def body(m):
    # hull: 42 long, 14 wide, 11 high, the long edges chamfered
    for z, (a, b) in ((1, (-6, 5)), (2, (-7, 6)), (3, (-7, 6)), (4, (-7, 6)), (5, (-7, 6)), (6, (-7, 6)), (7, (-7, 6)),
                      (8, (-7, 6)), (9, (-7, 6)), (10, (-6, 5)), (11, (-5, 4))):
        m.box((10, 51), (a, b), (z, z), H)
    m.box((52, 52), (-6, 5), (2, 9), 'gunmetal', shade=3)                 # back plate
    m.box((10, 51), (-5, 4), (11, 11), 'gunmetal', shade=2)               # belly strip
    # nose: a pale collar, a dark band, then the cluster of three white tips (HUD 21244, top left)
    m.box((8, 9), (-6, 5), (2, 10), 'pale')
    m.box((5, 7), (-5, 4), (3, 9), 'black', shade=2)
    m.box((5, 7), (-6, 5), (4, 8), 'black', shade=3)
    for y, z in ((-3.5, 4.0), (2.5, 4.0), (-0.5, 8.0)):
        m.cyl('x', (y, z), 2.5, (1, 5), 'white')
        m.cyl('x', (y, z), 1.8, (0, 0), 'white', shade=6)
        m.paint((0, 0), (round(y), round(y)), (round(z), round(z)), 'steel', shade=2)
    # left half of the top deck: two dark vent grilles, a silver bracket, a green line, three ringed ports
    for x0 in (13, 22):
        m.box((x0, x0 + 4), (2, 5), (1, 1), 'black', shade=1)
        for x in (x0 + 1, x0 + 3):
            m.paint((x, x), (2, 5), (1, 1), 'gunmetal', shade=4)
    m.paint((18, 34), (0, 0), (1, 1), 'silver', shade=6)
    m.paint((18, 18), (0, 3), (1, 1), 'silver', shade=6)
    m.paint((19, 20), (3, 3), (1, 1), 'silver', shade=5)
    m.paint((27, 35), (3, 3), (1, 1), 'green', shade=2)
    for x in (37, 41, 45):
        m.box((x, x + 2), (3, 5), (0, 0), 'silver', shade=6)
        m.paint((x + 1, x + 1), (4, 4), (0, 0), 'black', shade=1)
    # left flank: a dark rail under the deck edge and a panel line; right flank: a lit stripe
    m.paint((10, 51), (6, 6), (3, 4), 'gunmetal', shade=3)
    m.paint((10, 51), (6, 6), (5, 5), 'steel', shade=5)
    m.paint((10, 51), (-7, -7), (6, 6), 'gunmetal', shade=3)
    m.paint((30, 30), (-7, -7), (2, 9), 'gunmetal', shade=3)
    # orange drum slung low on the left front, banded
    m.cyl('x', (8, 10), 4.2, (11, 23), 'orange')
    m.cyl('x', (8, 10), 4.7, (13, 14), 'orange', shade=6)
    m.cyl('x', (8, 10), 4.7, (20, 21), 'orange', shade=6)
    m.cyl('x', (8, 10), 3.0, (10, 10), 'darkred', shade=3)
    m.cyl('x', (8, 10), 3.0, (24, 24), 'darkred', shade=2)


def housings(m):
    # red rear deck
    m.box((27, 51), (-6, 5), (0, 0), 'red', shade=5)
    m.box((27, 27), (-6, 5), (0, 0), 'red', shade=3)
    # right housing: long grey box with a lighter lid, a lifting bar on top and two rivets on its back
    m.box((20, 50), (-7, -3), (-3, 0), 'steel')
    m.box((21, 49), (-6, -3), (-4, -4), 'silver', shade=4)
    m.paint((20, 50), (-7, -3), (-1, -1), 'gunmetal', shade=3)
    m.box((26, 27), (-6, -4), (-7, -5), 'gunmetal')
    m.box((36, 37), (-6, -4), (-7, -5), 'gunmetal')
    m.box((26, 37), (-6, -4), (-8, -7), 'steel', shade=5)
    m.paint((50, 50), (-6, -6), (-2, -2), 'black', shade=1)
    m.paint((50, 50), (-4, -4), (-2, -2), 'black', shade=1)
    # left rear housing: darker, bevelled front, two straps over it
    m.box((37, 51), (1, 6), (-2, 0), 'gunmetal')
    m.box((36, 36), (1, 6), (-1, 0), 'steel', shade=5)
    m.box((39, 50), (2, 5), (-3, -3), 'gunmetal', shade=4)
    for x in (42, 47):
        m.box((x, x), (1, 6), (-3, -1), 'black', shade=1)
    m.paint((37, 51), (1, 1), (-2, -2), 'steel', shade=5)


def grip(m):
    # raked pistol grip, 5 wide, trigger guard and trigger
    for i, z in enumerate(range(12, 24)):
        x0 = 41 + i // 4
        m.box((x0 + 1, x0 + 5), (-3, 1), (z, z), 'rubber')
        m.box((x0, x0 + 6), (-2, 0), (z, z), 'rubber')
        if i % 2 == 1 and i > 2:
            m.paint((x0 + 1, x0 + 5), (-3, -3), (z, z), 'rubber', shade=6)
            m.paint((x0 + 1, x0 + 5), (1, 1), (z, z), 'rubber', shade=6)
    m.box((34, 34), (-2, 0), (12, 16), 'black', shade=2)
    m.box((34, 41), (-2, 0), (17, 17), 'black', shade=2)
    m.box((38, 39), (-1, -1), (12, 14), 'steel', shade=4)


PARTS = {
    'annihilator_body': (body, 'Annihilator hull: chamfered orange-yellow box, pale collar, dark band and three white muzzle tips, '
                               'top-deck vents, bracket and ports, flank rails, banded orange drum low on the left front.'),
    'annihilator_housings': (housings, 'Annihilator top: red rear deck, the long grey right housing with its lifting bar, the darker '
                                       'strapped left rear housing.'),
    'annihilator_grip': (grip, 'Annihilator grip: raked 5-wide pistol grip, trigger guard and trigger.'),
}
