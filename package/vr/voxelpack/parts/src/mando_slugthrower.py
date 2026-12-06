"""Alien Armageddon Mando's slugthrower (HUD 20692-20697, pickup 20690): a blue-and-steel bullpup-looking
repeater with a big reflex sight."""


def shroud(m):
    # front shroud: an octagonal steel tube with the blue section and its two pale bands, the muzzle, a front
    # sight post, and the dark ribbed rail hanging under it
    m.box((1, 20), (-3, 3), (6, 9), 'steel')
    m.box((1, 20), (-2, 2), (5, 10), 'steel')
    m.box((8, 19), (-3, 3), (6, 9), 'blue')
    m.box((8, 19), (-2, 2), (5, 5), 'blue')
    for x0 in (9, 14):                                               # the pale bands lean back toward the top
        for z in range(5, 10):
            x = x0 + (9 - z) // 2
            m.paint((x, x + 1), (-3, 3), (z, z), 'silver', shade=5)
    m.paint((1, 7), (-3, 3), (8, 8), 'gunmetal', shade=3)             # panel line along the bare steel
    m.paint((7, 7), (-3, 3), (5, 10), 'gunmetal', shade=2)
    m.cyl('x', (0, 8), 2.0, (0, 0), 'gunmetal')
    m.cyl('x', (0, 8), 1.0, (0, 1), 'black', shade=0)
    m.box((3, 4), (0, 0), (3, 4), 'gunmetal')
    m.box((3, 19), (-2, 2), (11, 13), 'black')
    m.box((5, 17), (-3, 3), (11, 12), 'navy')
    for x in range(5, 18, 3):
        m.paint((x, x), (-3, 3), (11, 12), 'black', shade=1)
    for x in range(4, 19, 2):
        m.box((x, x), (-2, 2), (14, 14), 'black')


def body(m):
    # receiver: steel upper with the top rail, the round pivot knobs, blue side panels, the dark lower with the
    # magazine housing, the trigger guard ring, and the grip
    m.box((20, 41), (-3, 3), (5, 12), 'gunmetal')
    m.box((20, 41), (-2, 2), (4, 4), 'gunmetal')
    m.box((19, 35), (-2, 2), (3, 3), 'steel')
    for x in range(20, 35, 2):
        m.paint((x, x), (-2, 2), (3, 3), 'gunmetal', shade=3)
    m.cyl('y', (23, 9), 2.4, (-4, 4), 'steel')
    m.cyl('y', (23, 9), 1.0, (-4, 4), 'gunmetal', shade=2)
    for side in (-3, 3):
        m.paint((28, 40), (side, side), (8, 10), 'blue')
        m.paint((28, 40), (side, side), (8, 8), 'blue', shade=6)
        m.paint((27, 41), (side, side), (11, 11), 'black', shade=1)
        m.paint((30, 31), (side, side), (6, 6), 'black', shade=0)     # vents
        m.paint((33, 34), (side, side), (6, 6), 'black', shade=0)
        m.paint((36, 37), (side, side), (6, 6), 'black', shade=0)
    m.box((20, 40), (-2, 2), (13, 14), 'black')
    m.box((22, 30), (-2, 2), (15, 17), 'black')
    m.box((23, 29), (-3, 3), (15, 16), 'gunmetal')
    for x in (24, 26, 28):
        m.paint((x, x), (-3, 3), (15, 16), 'black', shade=1)
    m.box((34, 41), (-1, 1), (15, 18), 'black')
    m.box((35, 40), (-1, 1), (15, 17), None)
    m.box((41, 46), (-2, 2), (13, 14), 'black')
    for z in range(15, 23):
        x0 = 41 + int((z - 15) * 0.3)
        m.box((x0, x0 + 4), (-2, 2), (z, z), 'black')
    for z in (16, 18, 20):
        m.paint((41, 48), (-2, -2), (z, z), 'gunmetal', shade=3)
        m.paint((41, 48), (2, 2), (z, z), 'gunmetal', shade=3)


def sight(m):
    # the reflex sight of HUD 20695: a steel housing with a sloped rear and three holes in each flank, the
    # emitter block in front, and the thin arched hood round the open window at its rear
    m.box((25, 33), (-3, 3), (0, 2), 'steel')
    m.box((25, 29), (-2, 2), (-2, -1), 'steel')
    m.box((25, 25), (-2, 2), (-2, -2), None)
    m.paint((26, 28), (0, 0), (-2, -2), 'black', shade=1)             # the slot on the emitter block
    for side in (-3, 3):
        for x in (27, 29, 31):
            m.paint((x, x), (side, side), (1, 1), 'black', shade=0)
        m.box((31, 32), (side, side), (-4, -1), 'gunmetal')
    m.box((31, 32), (-3, 3), (-5, -5), 'gunmetal')
    m.box((31, 32), (-2, 2), (-6, -6), 'gunmetal')
    m.box((33, 33), (-3, 3), (0, 0), None)                            # sloped rear


def stock(m):
    # stock: a dark tube with a steel cheek piece, the butt with its toe, and the strut that closes the thumbhole
    m.box((42, 51), (-2, 2), (6, 10), 'gunmetal')
    m.box((44, 50), (-2, 2), (5, 5), 'steel')
    m.box((44, 50), (-3, 3), (6, 7), 'steel')
    m.box((51, 55), (-3, 3), (5, 13), 'black')
    m.box((52, 55), (-2, 2), (14, 19), 'black')
    m.line((47, 0, 21), (52, 0, 17), 1.1, 'black')
    m.paint((55, 55), (-3, 3), (5, 19), 'gunmetal', shade=2)
    m.paint((51, 51), (-3, 3), (5, 13), 'gunmetal', shade=3)


PARTS = {
    'mando_slugthrower_shroud': (shroud, "Mando's slugthrower front: octagonal steel shroud with the blue section and two pale "
                                         'bands, muzzle, front sight post, the ribbed rail under it.'),
    'mando_slugthrower_body': (body, "Mando's slugthrower receiver: top rail, round pivot knobs, blue side panels, magazine "
                                     'housing, trigger guard ring, grip.'),
    'mando_slugthrower_sight': (sight, "Mando's slugthrower reflex sight: steel housing with a sloped rear and the thin arched "
                                       'hood round an open window.'),
    'mando_slugthrower_stock': (stock, "Mando's slugthrower stock: tube, steel cheek piece, butt with toe, thumbhole strut."),
}
