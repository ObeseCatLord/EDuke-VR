"""Alien Armageddon: Dea's pistol (HUD 21970-21975, reload 21976-21981; no pickup sprite): a grey alloy energy
pistol with a slotted barrel, a glowing green cell in a window, two round drums at the back and blue hoses."""


def barrel(m):
    # square heavy barrel, 18 long, 5 wide, chamfered top edges, a deeper chin under the front
    m.box((0, 17), (-2, 2), (3, 8), 'steel')
    m.box((0, 17), (-1, 1), (2, 2), 'steel')
    m.box((2, 15), (-1, 1), (9, 10), 'steel')
    m.box((2, 3), (-1, 1), (10, 10), None)
    m.paint((0, 17), (-1, 1), (2, 2), 'silver', shade=5)
    # five deep cooling slots across the top (HUD 21974)
    for x in (4, 6, 8, 10, 12):
        m.box((x, x), (-2, 2), (2, 3), None)
        m.box((x, x), (-1, 1), (4, 4), 'black', shade=1)
        m.paint((x + 1, x + 1), (-2, 2), (3, 3), 'silver', shade=6)
    # front sight with a pale bead, sight well behind it
    m.box((1, 2), (0, 0), (1, 1), 'gunmetal', shade=3)
    m.paint((2, 2), (0, 0), (1, 1), 'white', shade=6)
    # muzzle face
    m.paint((0, 0), (-2, 2), (2, 8), 'steel', shade=4)
    m.paint((0, 0), (-1, 1), (4, 6), 'black', shade=0)
    m.paint((0, 0), (0, 0), (5, 5), 'green', shade=3)
    for side in (-2, 2):
        m.paint((1, 16), (side, side), (6, 6), 'gunmetal', shade=2)        # groove along the flank
        m.paint((1, 16), (side, side), (7, 7), 'silver', shade=4)
        m.paint((14, 17), (side, side), (3, 5), 'steel', shade=2)


def receiver(m):
    # receiver: wider than the barrel (7), shoulders chamfered, the raised rail along the top
    m.box((18, 34), (-3, 3), (3, 9), 'steel')
    m.box((18, 34), (-2, 2), (2, 2), 'steel')
    m.box((19, 34), (-1, 1), (1, 1), 'steel')
    m.paint((19, 34), (-1, 1), (1, 1), 'silver', shade=6)
    m.paint((20, 33), (0, 0), (1, 1), 'gunmetal', shade=2)                 # channel in the rail
    m.paint((18, 18), (-3, 3), (2, 9), 'silver', shade=5)                  # front shoulder
    m.paint((18, 34), (-3, 3), (9, 9), 'gunmetal', shade=3)
    # the cell window in the left shoulder: a glowing green cylinder lying in it (HUD 21970, 21974)
    m.box((21, 30), (1, 3), (2, 6), None)
    m.box((21, 30), (0, 0), (2, 6), 'black', shade=0)
    m.box((21, 30), (1, 3), (7, 7), 'black', shade=1)
    m.box((22, 29), (1, 3), (4, 6), 'green', shade=4)
    m.box((22, 29), (1, 2), (3, 3), 'green', shade=5)
    m.paint((22, 29), (2, 3), (4, 4), 'green', shade=6)
    m.paint((23, 28), (2, 2), (3, 3), 'yellow', shade=6)
    m.paint((23, 28), (3, 3), (5, 5), 'yellow', shade=5)
    m.paint((22, 29), (3, 3), (6, 6), 'green', shade=2)
    m.paint((22, 22), (1, 3), (3, 6), 'gunmetal', shade=3)                 # cell end caps
    m.paint((29, 29), (1, 3), (3, 6), 'gunmetal', shade=3)
    # right flank: plain plate with a panel line and two bolts
    m.paint((20, 32), (-3, -3), (6, 6), 'gunmetal', shade=2)
    m.paint((22, 22), (-3, -3), (4, 4), 'silver', shade=6)
    m.paint((30, 30), (-3, -3), (4, 4), 'silver', shade=6)
    # two round drums at the back, one each side, and the strap over the back between them (HUD 21970)
    for side in (-1, 1):
        m.ellipsoid((36, side * 3.0, 5.5), (4.6, 3.0, 4.6), 'gunmetal')
        m.paint((36, 37), (side * 5, side * 6), (5, 6), 'steel', shade=5)   # glint on the dome
        m.paint((32, 32), (side * 3, side * 3), (3, 8), 'silver', shade=5)
    m.box((34, 40), (-1, 1), (1, 1), 'steel', shade=5)
    m.box((40, 40), (-1, 1), (2, 10), 'steel', shade=4)
    m.box((39, 39), (-1, 1), (2, 10), 'steel', shade=2)
    m.paint((34, 40), (-1, -1), (1, 1), 'silver', shade=6)
    m.paint((34, 40), (1, 1), (1, 1), 'silver', shade=6)
    m.paint((40, 40), (-1, -1), (2, 10), 'silver', shade=5)
    m.paint((40, 40), (1, 1), (2, 10), 'silver', shade=5)
    # blue hose loops where the barrel meets the receiver, one each side
    for side in (-1, 1):
        m.line((15, side * 3, 4), (16, side * 5, 6), 0.6, 'blue')
        m.line((16, side * 5, 6), (17, side * 5, 9), 0.6, 'blue')
        m.line((17, side * 5, 9), (19, side * 3, 10), 0.6, 'blue')
        m.paint((14, 20), (side * 5, side * 5), (5, 7), 'blue', shade=6, only='blue')


def grip(m):
    # frame under the receiver, trigger guard, trigger
    m.box((15, 36), (-2, 2), (10, 11), 'gunmetal')
    m.box((15, 16), (-2, 2), (11, 11), None)
    m.box((19, 20), (-1, 1), (12, 15), 'gunmetal', shade=3)
    m.box((20, 28), (-1, 1), (16, 16), 'gunmetal', shade=2)
    m.box((25, 25), (0, 0), (12, 14), 'black', shade=4)
    m.box((26, 26), (0, 0), (12, 13), 'black', shade=3)
    # dark raked grip, 5 wide with rounded straps, ribbed back
    for z in range(12, 26):
        t = (z - 12) / 13.0
        xf, xb = 28 + int(round(3 * t)), 37 + int(round(3 * t))
        m.box((xf, xb), (-1, 1), (z, z), 'rubber')
        m.box((xf + 1, xb - 1), (-2, 2), (z, z), 'rubber', shade=4 if z % 3 else 2)
    m.box((30, 40), (-2, 2), (25, 25), 'gunmetal', shade=2)
    for side in (-2, 2):
        m.paint((31, 35), (side, side), (13, 13), 'rubber', shade=6)


PARTS = {
    'dea_pistol_barrel': (barrel, 'Dea pistol: square heavy barrel with five cooling slots across the top, front sight bead, '
                                  'flank grooves, chin.'),
    'dea_pistol_receiver': (receiver, 'Dea pistol: wider receiver with a top rail, green cell in a window in the left '
                                      'shoulder, two round drums at the back with a strap between them, blue hose loops.'),
    'dea_pistol_grip': (grip, 'Dea pistol: frame, trigger guard, trigger and a dark raked 5-wide grip.'),
}
