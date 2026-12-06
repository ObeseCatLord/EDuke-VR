"""Alien Armageddon: Duke's upgraded heavy pistol (HUD 10384-10388, pickup 10377): a long-slide silver .45 with
a tactical light under the barrel."""


def gun(m):
    # slide: 36 long, 5 wide, rounded top deck; the bright steel of the HUD frames
    m.box((1, 36), (-2, 2), (2, 5), 'silver')
    m.box((1, 36), (-1, 1), (1, 1), 'silver')
    m.paint((1, 36), (-1, 1), (1, 1), 'silver', shade=6)                   # top flat catches the light
    m.paint((1, 36), (-2, 2), (5, 5), 'silver', shade=2)                   # slide rail line
    # muzzle: the white barrel bushing standing out of the slide (HUD 10387), dark bore
    m.cyl('x', (0, 3), 1.6, (0, 0), 'white', shade=6)
    m.paint((0, 0), (0, 0), (3, 3), 'black', shade=0)
    m.paint((1, 1), (-2, 2), (2, 5), 'silver', shade=3)
    # ejection port on the right, cut into the top deck
    m.box((22, 26), (-2, -1), (1, 2), None)
    m.box((22, 26), (-1, -1), (2, 2), 'gunmetal', shade=1)
    m.box((22, 26), (-2, -2), (3, 3), 'silver', shade=5)
    # black sight deck over the rear third (HUD 10384), notch, two green dots facing the shooter
    m.box((27, 36), (-2, 2), (1, 1), 'black', shade=2)
    m.box((31, 36), (-2, 2), (0, 0), 'black', shade=3)
    m.box((31, 36), (0, 0), (0, 0), None)
    m.paint((36, 36), (-1, -1), (0, 0), 'green', shade=6)
    m.paint((36, 36), (1, 1), (0, 0), 'green', shade=6)
    # front sight with its red bead
    m.box((2, 3), (0, 0), (0, 0), 'black', shade=2)
    m.paint((3, 3), (0, 0), (0, 0), 'red', shade=5)
    for side in (-2, 2):
        # cocking serrations
        for x in (30, 32, 34):
            m.paint((x, x), (side, side), (2, 4), 'gunmetal', shade=3)
        # the radiation badge
        for dz, row in enumerate(('kyk', 'yyy', 'yky')):
            for dx, ch in enumerate(row):
                m.paint((24 + dx, 24 + dx), (side, side), (2 + dz, 2 + dz), 'yellow' if ch == 'y' else 'black',
                        shade=5 if ch == 'y' else 1)
    m.paint((22, 26), (-2, -2), (2, 4), 'silver')                         # no badge under the port
    m.box((22, 26), (-2, -2), (2, 2), None)
    # back of the slide: dark plate, firing pin, hammer
    m.paint((36, 36), (-2, 2), (2, 5), 'silver', shade=2)
    m.paint((36, 36), (0, 0), (3, 3), 'black', shade=1)
    m.box((37, 38), (0, 0), (3, 4), 'silver', shade=4)
    m.box((38, 39), (0, 0), (2, 2), 'silver', shade=5)
    # frame: steel, with the dust cover under the slide
    m.box((6, 37), (-2, 2), (6, 6), 'steel')
    m.box((26, 37), (-2, 2), (7, 8), 'steel')
    m.box((37, 40), (-1, 1), (6, 6), 'silver', shade=5)                    # beavertail
    m.box((37, 39), (-1, 1), (7, 7), 'silver', shade=3)
    m.paint((27, 29), (2, 2), (6, 6), 'gunmetal', shade=2)                 # slide stop
    m.paint((33, 34), (2, 2), (6, 6), 'gunmetal', shade=2)                 # safety
    # trigger guard and trigger
    m.box((21, 21), (-1, 1), (7, 10), 'silver', shade=4)
    m.box((21, 28), (-1, 1), (11, 11), 'silver', shade=3)
    m.box((21, 21), (-1, 1), (11, 11), None)
    m.box((25, 25), (0, 0), (7, 9), 'black', shade=3)
    m.box((26, 26), (0, 0), (7, 8), 'black', shade=2)
    # raked grip: steel frame 3 wide, wooden panels on both sides, black magazine base
    for z in range(9, 23):
        t = (z - 9) / 13.0
        xf, xb = 28 + int(round(3.5 * t)), 37 + int(round(3.0 * t))
        if z <= 20:
            m.box((xf, xb), (-1, 1), (z, z), 'silver')
            m.paint((xf, xf), (-1, 1), (z, z), 'silver', shade=5)
            m.paint((xb, xb), (-1, 1), (z, z), 'silver', shade=3)
            m.box((xf + 1, xb - 2), (-2, 2), (z, z), 'wood', shade=5 if z % 3 else 4)
            m.box((xf + 1, xb - 2), (-1, 1), (z, z), 'silver', shade=2)
        else:
            m.box((xf - (2 if z == 22 else 1), xb - 1), (-2, 2), (z, z), 'black', shade=3 if z == 21 else 1)
    for side in (-2, 2):                                                   # grip screws
        m.paint((33, 33), (side, side), (11, 11), 'silver', shade=6)
        m.paint((35, 35), (side, side), (18, 18), 'silver', shade=6)
        m.paint((31, 37), (side, side), (9, 9), 'wood', shade=6)
        m.paint((34, 39), (side, side), (20, 20), 'wood', shade=2)


def light(m):
    # the black tactical light clamped under the dust cover (HUD frames only; the pickup shows the bare gun)
    m.box((2, 20), (-2, 2), (6, 7), 'black')
    m.paint((2, 20), (-2, 2), (6, 6), 'black', shade=3)
    m.cyl('x', (0, 10), 2.7, (3, 18), 'black')
    m.cyl('x', (0, 10), 2.2, (19, 20), 'black', shade=1)
    m.cyl('x', (0, 10), 2.7, (2, 2), 'gunmetal', shade=4)                  # bezel
    m.cyl('x', (0, 10), 1.7, (2, 2), 'lblue', shade=6)                     # lens
    m.paint((2, 2), (0, 0), (10, 10), 'white', shade=6)
    for side in (-2, 2):                                                   # the two pale studs on each flank
        m.paint((7, 7), (side, side), (9, 9), 'lblue', shade=6)
        m.paint((11, 11), (side, side), (10, 10), 'lblue', shade=6)
        m.paint((15, 18), (side, side), (8, 8), 'gunmetal', shade=4)
    m.paint((2, 20), (0, 0), (12, 12), 'black', shade=0)


PARTS = {
    'duke_heavy_pistol_gun': (gun, 'Duke heavy pistol: long silver slide with a black sight deck, green rear dots, red '
                                   'front bead, radiation badges, steel frame, wooden grip panels, black magazine base.'),
    'duke_heavy_pistol_light': (light, 'Duke heavy pistol: black tactical light under the dust cover, round body, pale lens '
                                       'and studs.'),
}
