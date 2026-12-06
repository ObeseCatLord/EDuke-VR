"""Alien Armageddon: the alien blaster (HUD 5861-5864, pickup 5860): a faceted silver alien pistol with a
knuckle-bow grip and a glowing crescent on its black back cap."""

HULL = ((1, 2), (2, 3), (3, 3), (4, 3), (5, 3), (6, 3), (7, 3), (8, 2))   # z, half width: a fat octagon


def body(m):
    for z, hw in HULL:
        m.box((3, 38), (-hw, hw), (z, z), 'silver')
    # nose: closes in over three voxels to the emitter face
    for x, z0, z1, cut in ((2, 2, 10, 0), (1, 3, 10, 1), (0, 4, 9, 1)):
        for z, hw in HULL + ((9, 2), (10, 2)):
            if z0 <= z <= z1:
                m.box((x, x), (-(hw - cut), hw - cut), (z, z), 'silver')
    # jaw under the front half, belly back to the grips
    m.box((2, 38), (-2, 2), (9, 9), 'steel')
    m.box((2, 24), (-2, 2), (10, 10), 'steel')
    m.box((3, 24), (-1, 1), (11, 11), 'steel')
    m.box((8, 25), (-1, 1), (12, 12), 'steel', shade=2)
    # hump along the top of the front half
    m.box((5, 18), (-1, 1), (0, 0), 'silver')
    m.paint((5, 18), (-1, 1), (0, 0), 'silver', shade=6)
    m.paint((7, 12), (0, 0), (0, 0), 'steel', shade=2)
    # the dark sloped panel on the rear deck with a raised ridge either side (HUD 5861)
    m.box((21, 35), (-1, 1), (1, 1), 'black', shade=1)
    m.box((21, 23), (-1, 1), (0, 0), 'black', shade=3)
    m.paint((24, 35), (0, 0), (1, 1), 'black', shade=3)
    m.box((26, 31), (-2, -2), (0, 0), 'silver', shade=6)
    m.box((26, 31), (2, 2), (0, 0), 'silver', shade=6)
    m.box((36, 38), (-2, 2), (1, 1), None)                                 # the deck steps down to the back cap
    # emitters in the nose: two amber lights one above the other
    m.paint((0, 0), (-1, 1), (5, 5), 'black', shade=1)
    m.paint((0, 0), (0, 0), (5, 5), 'amber', shade=5)
    m.paint((0, 0), (-1, 1), (8, 8), 'black', shade=1)
    m.paint((0, 0), (0, 0), (8, 8), 'amber', shade=5)
    for side in (-3, 3):
        # facets: darker plates, panel seams, the amber strip and stud of the pickup sprite
        m.paint((3, 9), (side, side), (5, 7), 'steel', shade=3)
        m.paint((10, 10), (side, side), (2, 7), 'steel', shade=1)
        m.paint((19, 19), (side, side), (2, 7), 'steel', shade=1)
        m.paint((28, 37), (side, side), (6, 7), 'steel', shade=3)
        m.paint((31, 31), (side, side), (2, 7), 'steel', shade=1)
        m.paint((11, 18), (side, side), (3, 3), 'silver', shade=6)
        m.paint((20, 27), (side, side), (4, 4), 'amber', shade=4)
        m.paint((21, 26), (side, side), (4, 4), 'amber', shade=6)
        m.paint((5, 6), (side, side), (4, 4), 'amber', shade=5)
        m.paint((13, 16), (side, side), (6, 6), 'black', shade=2)          # vents
    m.paint((3, 38), (-2, 2), (1, 1), 'silver', shade=5, only='silver')
    # back: a black cap, round, with the glowing crescent (HUD 5861-5864)
    m.cyl('x', (0, 5), 3.3, (39, 40), 'black')
    m.cyl('x', (0, 5), 2.6, (41, 41), 'black', shade=1)
    m.cyl('x', (0, 5), 3.3, (39, 39), 'steel', shade=2)
    for y, z in ((1, 3), (2, 4), (2, 5), (1, 6), (0, 7), (-1, 7), (1, 5), (0, 6)):
        m.paint((41, 41), (y, y), (z, z), 'yellow', shade=5 if (y, z) not in ((1, 5), (0, 6)) else 3)


def grip(m):
    # knuckle bow: the strut sweeping down and back under the body
    for z in range(12, 22):
        x0 = 19 + int(round((z - 12) * 0.55))
        m.box((x0, x0 + 5), (-1, 1), (z, z), 'steel')
        m.box((x0 + 1, x0 + 4), (-2, 2), (z, z), 'steel')
        m.paint((x0 + 1, x0 + 2), (-2, 2), (z, z), 'silver', shade=5)
    # the handle behind it, 5 wide, leaning back, with a back strap
    for z in range(9, 22):
        t = z - 9
        xf = 31 + (0 if t < 4 else 2 if t < 6 else 3)
        xb = 38 + int(round(t * 0.28))
        m.box((xf, xb), (-1, 1), (z, z), 'gunmetal')
        m.box((xf + 1, xb - 1), (-2, 2), (z, z), 'gunmetal')
        m.paint((xb, xb), (-1, 1), (z, z), 'silver', shade=4)
        if z in (13, 15, 17, 19):
            m.paint((xf + 2, xb - 2), (-2, -2), (z, z), 'gunmetal', shade=1)
            m.paint((xf + 2, xb - 2), (2, 2), (z, z), 'gunmetal', shade=1)
    # the two meet in a foot under the fingers
    m.box((24, 39), (-2, 2), (21, 22), 'steel')
    m.box((24, 24), (-2, 2), (21, 21), None)
    m.box((39, 39), (-2, 2), (22, 22), None)
    m.box((27, 33), (-1, 1), (23, 24), 'steel', shade=2)
    m.box((27, 27), (-1, 1), (24, 24), None)
    m.box((33, 33), (-1, 1), (24, 24), None)
    m.paint((25, 38), (-2, 2), (21, 21), 'silver', shade=4)
    # trigger stud in the opening
    m.box((30, 31), (0, 0), (10, 12), 'black', shade=3)


PARTS = {
    'alien_blaster_body': (body, 'Alien blaster: fat faceted silver hull, tapered nose with two amber emitters, top hump, '
                                 'dark rear deck panel, amber side strips, black round back cap with a yellow crescent.'),
    'alien_blaster_grip': (grip, 'Alien blaster: knuckle-bow strut and the 5-wide handle behind it joined by a foot, '
                                 'trigger stud in the opening.'),
}
