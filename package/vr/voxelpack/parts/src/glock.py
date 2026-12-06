"""Alien Armageddon: the Glock machine pistol (HUD 8177-8185, pickup 8176): black polymer pistol with a long
magazine and a wire shoulder stock."""

MATERIALS = {'polymer': ([1, 2, 3, 4, 6, 8, 10], (40, 40, 44))}     # matt black plastic, a touch lighter than rubber


def gun(m):
    # boxy slide, 27 long, 5 wide, 4 high, the top edges bevelled
    m.box((0, 26), (-2, 2), (1, 4), 'gunmetal')
    m.paint((0, 26), (-1, 1), (1, 1), 'gunmetal', shade=4)
    m.paint((0, 26), (-2, -2), (1, 1), 'gunmetal', shade=6)
    m.paint((0, 26), (2, 2), (1, 1), 'gunmetal', shade=6)
    m.paint((0, 26), (-2, 2), (4, 4), 'gunmetal', shade=1)
    # muzzle face: barrel over the recoil rod
    m.paint((0, 0), (-2, 2), (1, 4), 'gunmetal', shade=3)
    m.paint((0, 0), (-1, 1), (1, 3), 'steel', shade=3)
    m.paint((0, 0), (0, 0), (2, 2), 'black', shade=0)
    m.paint((0, 0), (0, 0), (4, 4), 'black', shade=1)
    # ejection port: right side and half the top, the bright barrel hood in it (HUD 8178)
    m.box((12, 16), (-2, 0), (1, 1), None)
    m.box((12, 16), (-2, -2), (2, 2), None)
    m.box((12, 16), (-1, 0), (2, 2), 'steel', shade=4)
    m.box((12, 16), (-2, -2), (3, 3), 'gunmetal', shade=5)
    # sights: white front dot, the white U of the rear sight (HUD 8177)
    m.box((1, 2), (0, 0), (0, 0), 'black', shade=2)
    m.paint((2, 2), (0, 0), (0, 0), 'white', shade=6)
    m.box((24, 25), (-2, 2), (0, 0), 'black', shade=2)
    m.box((24, 25), (0, 0), (0, 0), None)
    m.paint((25, 25), (-1, -1), (0, 0), 'white', shade=6)
    m.paint((25, 25), (1, 1), (0, 0), 'white', shade=6)
    m.paint((25, 26), (0, 0), (1, 1), 'white', shade=5)
    for side in (-2, 2):
        for x in (19, 21, 23, 25):                                         # rear serrations
            m.paint((x, x), (side, side), (2, 3), 'black', shade=1)
        m.paint((5, 9), (side, side), (3, 3), 'gunmetal', shade=5)         # the long flat of the slide
    m.paint((20, 21), (2, 2), (2, 2), 'steel', shade=4)                    # fire selector on the left
    # back plate
    m.paint((26, 26), (-2, 2), (1, 4), 'gunmetal', shade=2)
    m.paint((26, 26), (-1, 1), (2, 3), 'black', shade=2)
    # polymer frame: dust cover with the rail notch, beavertail
    m.box((1, 27), (-2, 2), (5, 6), 'polymer')
    m.box((1, 1), (-2, 2), (6, 6), None)
    m.box((4, 5), (-2, 2), (6, 6), None)
    m.paint((1, 27), (-2, 2), (5, 5), 'polymer', shade=5)
    m.paint((16, 18), (2, 2), (5, 5), 'black', shade=1)                    # slide stop
    m.paint((16, 18), (-2, -2), (5, 5), 'black', shade=1)
    # squared trigger guard, trigger
    m.box((9, 10), (-1, 1), (7, 10), 'polymer')
    m.box((9, 18), (-1, 1), (10, 10), 'polymer', shade=2)
    m.box((9, 9), (-1, 1), (10, 10), None)
    m.box((14, 14), (0, 0), (7, 8), 'black', shade=3)
    m.box((15, 15), (0, 0), (7, 9), 'black', shade=2)
    # raked grip, 5 wide with rounded straps, stippled sides
    for z in range(7, 24):
        xf = 17 + int(round((z - 7) * 0.42))
        xb = xf + (8 if z > 8 else 9)
        m.box((xf, xb), (-1, 1), (z, z), 'polymer')
        m.box((xf + 1, xb - 1), (-2, 2), (z, z), 'polymer')
        if 9 <= z <= 21:
            for x in range(xf + 2, xb - 1):
                if (x + z) % 2 == 0:
                    for side in (-2, 2):
                        m.paint((x, x), (side, side), (z, z), 'polymer', shade=1)
    m.paint((23, 33), (-2, 2), (23, 23), 'polymer', shade=5)               # magazine well lip
    # long magazine standing out of the grip
    for z in range(24, 30):
        xf = 18 + int(round((z - 7) * 0.42))
        m.box((xf + 1, xf + 5), (-1, 1), (z, z), 'gunmetal', shade=3 if z % 2 else 2)
    m.box((26, 33), (-2, 2), (29, 29), 'black', shade=2)
    m.box((32, 33), (-2, 2), (29, 29), None)


def stock(m):
    # wire shoulder stock (HUD 8179 / pickup 8176): a cross bar from the heel of the grip out to the right, a rod
    # back to an open rectangular frame beside the forearm, and a butt pad
    m.box((31, 33), (-8, -2), (21, 22), 'gunmetal', shade=2)               # cross bar under the little finger
    m.box((30, 33), (-3, -2), (20, 22), 'gunmetal', shade=3)               # clamp on the heel
    m.box((33, 37), (-8, -8), (21, 22), 'gunmetal')
    m.line((37, -8, 21), (41, -8, 17), 0.8, 'gunmetal')
    m.box((40, 52), (-8, -8), (16, 17), 'gunmetal')                        # lower rail
    m.box((41, 50), (-8, -8), (8, 8), 'gunmetal')                          # upper wire
    m.line((41, -8, 8), (40, -8, 16), 0.6, 'gunmetal')
    m.line((50, -8, 8), (51, -8, 16), 0.6, 'gunmetal')
    m.paint((40, 52), (-8, -8), (16, 16), 'gunmetal', shade=5)
    m.paint((41, 50), (-8, -8), (8, 8), 'gunmetal', shade=5)
    m.box((52, 54), (-10, -6), (9, 24), 'polymer')                         # butt pad
    m.box((52, 52), (-10, -6), (9, 10), None)
    m.box((52, 52), (-10, -6), (23, 24), None)
    for z in range(11, 23, 2):
        m.paint((54, 54), (-10, -6), (z, z), 'polymer', shade=1)
    m.paint((52, 54), (-10, -6), (9, 9), 'polymer', shade=5)


PARTS = {
    'glock_gun': (gun, 'Glock machine pistol: boxy dark slide with white U rear sight and front dot, ejection port, '
                       'polymer frame, squared guard, stippled raked grip, long magazine.'),
    'glock_stock': (stock, 'Glock wire shoulder stock: clamp on the grip heel, rod, open rectangular wire frame and '
                           'butt pad, carried out on the right, beside the forearm.'),
}
