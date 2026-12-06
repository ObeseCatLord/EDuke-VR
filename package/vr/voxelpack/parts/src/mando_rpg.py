"""Alien Armageddon Mando's drum launcher (HUD 21206-21211, pickup 21205): a black slotted handguard with a
front sight and a tan vertical foregrip, a big steel drum with orange rims, a steel receiver with a dark port,
and a tan skeleton stock and pistol grip."""

MATERIALS = {
    'mando_tan': ([197, 200, 202, 203, 204, 205, 206], (220, 150, 80)),
}
DR = (0, 14.5)                # drum axis (y, z)


def front(m):
    m.box((1, 18), (-3, 3), (3, 11), 'black')                           # handguard, bevelled
    m.box((1, 18), (-4, 4), (5, 9), 'black')
    for x in range(3, 16, 4):                                           # slots through the sides
        m.box((x, x + 1), (-4, 4), (6, 8), 'gunmetal', shade=0)
        m.paint((x, x + 1), (-4, 4), (5, 5), 'steel', shade=3)
    m.box((1, 18), (-1, 1), (2, 2), 'gunmetal')                         # top rail
    for x in range(2, 18, 2):
        m.box((x, x), (-1, 1), (2, 2), 'black', shade=1)
    m.cyl('x', (0, 7), 2.4, (0, 2), 'gunmetal')                         # muzzle, open
    m.cyl('x', (0, 7), 1.4, (0, 2), None)
    m.cyl('x', (0, 7), 1.4, (3, 3), 'black', shade=0)
    # front sight: two ears and a post
    m.box((4, 6), (-2, 2), (0, 1), 'black')
    m.box((4, 6), (-2, -2), (-2, -1), 'black')
    m.box((4, 6), (2, 2), (-2, -1), 'black')
    m.box((5, 5), (0, 0), (-1, -1), 'steel', shade=4)
    # vertical foregrip
    m.box((6, 10), (-2, 2), (12, 13), 'black')
    m.box((6, 10), (-2, 2), (14, 23), 'mando_tan')
    m.box((6, 10), (-2, -2), (23, 23), None)
    m.box((6, 10), (2, 2), (23, 23), None)
    m.box((6, 6), (-2, 2), (14, 23), 'mando_tan', shade=2)


def drum(m):
    m.cyl('x', DR, 8.6, (19, 36), 'silver')
    for x in (19, 36):                                                  # orange rims
        m.cyl('x', DR, 9.2, (x, x), 'orange', hollow=7.4, shade=4)
    m.cyl('x', DR, 7.4, (19, 19), 'steel', shade=2)
    m.cyl('x', DR, 7.4, (36, 36), 'steel', shade=2)
    import math
    for k in range(6):                                                  # chamber mouths on the front face
        a = math.radians(60 * k + 30)
        m.cyl('x', (5.2 * math.cos(a), DR[1] + 5.2 * math.sin(a)), 1.3, (19, 19), 'black', shade=0)
    m.cyl('x', DR, 1.6, (37, 37), 'gunmetal')                           # axle cap at the rear
    m.cyl('x', DR, 8.6, (27, 27), 'steel', hollow=7.4, shade=2)         # seam round the middle
    for s in (-1, 1):                                                   # recessed panel on each side
        m.box((22, 25), (s * 8, s * 9), (12, 17), 'steel', shade=2)
        m.box((30, 33), (s * 8, s * 9), (12, 17), 'steel', shade=2)
    m.box((19, 20), (-4, 4), (5, 6), 'lblue', shade=5)                  # blue wedge at the front top (HUD)


def receiver(m):
    m.box((18, 52), (-3, 3), (2, 9), 'silver')
    m.box((18, 52), (-3, -3), (2, 2), None)
    m.box((18, 52), (3, 3), (2, 2), None)
    m.box((20, 44), (-2, 2), (1, 1), 'steel')
    m.box((24, 38), (1, 3), (2, 5), 'gunmetal', shade=1)                # the dark port on the top left (HUD 21206)
    m.box((24, 38), (1, 2), (2, 2), 'black', shade=1)
    m.box((40, 41), (-3, 3), (3, 8), 'gunmetal', shade=2)
    m.box((45, 49), (-2, 2), (0, 1), 'black')                           # rear sight block
    m.box((47, 47), (0, 0), (0, 0), None)
    for s in (-1, 1):                                                   # tan strip along the lower edge
        m.box((30, 52), (s * 4, s * 4), (8, 9), 'mando_tan')
    m.box((37, 52), (-2, 2), (10, 10), 'silver')
    # trigger guard and trigger
    m.box((38, 44), (-1, 1), (16, 16), 'mando_tan', shade=2)
    m.box((38, 38), (-1, 1), (11, 15), 'mando_tan', shade=2)
    m.box((41, 42), (0, 0), (11, 12), 'black', shade=3)
    m.box((42, 42), (0, 0), (13, 13), 'black', shade=3)


def stock(m):
    for i, z in enumerate(range(11, 22)):                               # raked pistol grip
        x0 = 44 + (i + 1) // 3
        m.box((x0, x0 + 5), (-2, 2), (z, z), 'mando_tan')
    m.box((46, 54), (-2, 2), (21, 22), 'mando_tan')
    m.box((47, 54), (-2, 2), (22, 22), 'black', shade=2)
    m.box((52, 67), (-2, 2), (2, 5), 'mando_tan')                       # top beam and cheek piece
    m.box((54, 63), (-2, 2), (1, 1), 'mando_tan')
    m.line((52, 0, 9), (64, 0, 14), 1.6, 'mando_tan')                   # lower strut
    m.box((64, 67), (-2, 2), (2, 16), 'mando_tan')
    m.box((67, 67), (-2, 2), (2, 16), 'black', shade=3)                 # butt pad
    m.box((56, 61), (-2, 2), (3, 4), 'black', shade=2)                  # slot in the beam


PARTS = {
    'mando_rpg_front': (front, "Mando's launcher front: black slotted handguard with a rail, open muzzle, front sight and a tan "
                               'vertical foregrip.'),
    'mando_rpg_drum': (drum, "Mando's launcher drum: big steel drum with orange rims, chamber mouths, a seam and side panels."),
    'mando_rpg_receiver': (receiver, "Mando's launcher receiver: steel body with a dark port, rear sight, tan strips, trigger guard."),
    'mando_rpg_stock': (stock, "Mando's launcher stock: tan raked pistol grip with a foot and a tan skeleton stock with a butt pad."),
}
