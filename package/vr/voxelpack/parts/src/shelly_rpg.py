"""Alien Armageddon Shelly's RPG (HUD 7715-7721, pickup 7714): a green camouflaged tube with steel bands and a
flared steel bell at the muzzle, a grey top rail with the boxy sight unit, a radiation label, a side tube and
two indicator lights on the left, a fat drum section with the grip under it and a black box at the rear."""

MATERIALS = {
    'led_red': ([246, 246, 247, 247, 248, 248, 248], (255, 30, 30)),
    'led_blue': ([252, 252, 253, 253, 254, 254, 254], (40, 60, 255)),
}
AX = 13                       # z of the tube axis


def tube(m):
    m.cyl('x', (0, AX), 4.5, (8, 92), 'olive')
    # camouflage: brighter green and tan blotches round the tube
    for x0, x1, y0, y1, z0, z1, mat in ((13, 22, -5, 5, 8, 11, 'green'), (30, 44, 2, 5, 12, 17, 'green'), (46, 54, -5, 0, 14, 18, 'green'),
                                        (74, 86, -5, 5, 8, 12, 'green'), (16, 19, -5, -1, 13, 15, 'cream'), (77, 81, -5, 5, 14, 15, 'cream'),
                                        (37, 41, -5, -2, 12, 14, 'cream'), (88, 91, -5, 5, 9, 12, 'green')):
        m.paint((x0, x1), (y0, y1), (z0, z1), mat)
    for x in (10, 24, 73, 87):                                          # steel bands
        m.cyl('x', (0, AX), 5.1, (x, x + 1), 'silver')
    m.cyl('x', (0, AX), 5.0, (91, 92), 'gunmetal')                      # rear collar, open exhaust
    m.cyl('x', (0, AX), 3.2, (89, 92), None)
    m.cyl('x', (0, AX), 3.2, (88, 88), 'black', shade=0)
    # flared bell at the muzzle, open
    m.lathe('x', (0, AX), [(0, 7.0), (2, 6.8), (9, 4.6)], 'steel')
    m.cyl('x', (0, AX), 7.0, (0, 0), 'silver', hollow=5.6)
    m.lathe('x', (0, AX), [(0, 5.6), (7, 3.2)], None)
    m.cyl('x', (0, AX), 3.4, (7, 7), 'black', shade=0)
    m.cyl('x', (0, AX), 2.0, (5, 6), 'darkred')                         # the rocket's nose down the bore
    # belly under the middle
    m.box((27, 55), (-3, 3), (16, 19), 'olive')
    m.box((27, 55), (-3, -3), (19, 19), None)
    m.box((27, 55), (3, 3), (19, 19), None)
    m.wedge((24, 27), (-2, 2), (17, 19), 'olive', ('x', 'z', -3, 0))


def drum(m):
    # the fat section over the grip: bright green drum between two steel rings
    m.cyl('x', (0, AX + 2), 6.3, (56, 72), 'green', squash=1.15)
    m.cyl('x', (0, AX + 2), 6.8, (56, 57), 'silver', squash=1.15)
    m.cyl('x', (0, AX + 2), 6.8, (71, 72), 'silver', squash=1.15)
    m.box((60, 68), (-7, 7), (17, 18), 'olive', shade=2)                # dark slot round the drum
    m.paint((60, 68), (-7, 7), (17, 18), 'olive', shade=1)
    # grip, trigger guard, red trigger
    for i, z in enumerate(range(22, 31)):
        x0 = 57 - i // 4
        m.box((x0, x0 + 5), (-2, 2), (z, z), 'black')
    for z in (24, 26, 28):
        m.paint((54, 63), (-2, 2), (z, z), 'gunmetal', shade=3)
    m.box((50, 56), (-1, 1), (26, 26), 'black', shade=2)
    m.box((50, 50), (-1, 1), (20, 26), 'black', shade=2)
    m.box((53, 54), (0, 0), (22, 23), 'red', shade=5)
    m.box((54, 54), (0, 0), (24, 24), 'red', shade=5)


def top(m):
    # grey rail housing along the top, the sight unit on its front end, the black box at the rear
    m.box((25, 56), (-2, 2), (6, 9), 'silver')
    m.box((25, 56), (-3, 3), (8, 9), 'steel')
    m.box((40, 40), (-3, 3), (6, 9), 'gunmetal', shade=2)
    m.box((26, 39), (-2, 2), (0, 5), 'olive')
    m.box((26, 39), (-2, 2), (0, 0), 'steel')
    for x in (29, 32, 35):
        m.box((x, x), (-2, 2), (1, 4), 'gunmetal', shade=2)
    m.box((26, 27), (-1, 1), (1, 4), 'led_red')                         # the sight's red lens (pickup)
    m.box((39, 39), (-1, 1), (1, 3), 'black', shade=1)
    m.box((57, 72), (-3, 3), (6, 9), 'black')                           # black box behind the lights (HUD)
    m.box((57, 72), (-3, -3), (6, 6), None)
    m.box((57, 72), (3, 3), (6, 6), None)
    m.box((59, 70), (-1, 1), (5, 5), 'gunmetal')
    # left side: the side tube with dark ends, radiation label, two indicator lights
    m.cyl('x', (5, 9), 1.6, (27, 50), 'olive')
    m.cyl('x', (5, 9), 2.0, (27, 28), 'black')
    m.cyl('x', (5, 9), 2.0, (49, 50), 'black')
    m.box((36, 40), (3, 4), (8, 10), 'steel')
    m.box((13, 21), (4, 5), (10, 16), 'cream')                          # label plate
    m.decal('left', (14, 11), ['..yyy..', '..yyy..', '...y...', '.y...y.', 'yy...yy'], {'y': ['yellow', 5]})
    m.box((52, 53), (4, 4), (11, 12), 'led_blue')
    m.box((55, 56), (4, 4), (11, 12), 'led_red')
    m.box((51, 57), (4, 4), (10, 13), 'steel', shade=3)
    m.box((52, 53), (4, 5), (11, 12), 'led_blue')
    m.box((55, 56), (4, 5), (11, 12), 'led_red')


PARTS = {
    'shelly_rpg_tube': (tube, "Shelly's RPG tube: camouflaged green tube with steel bands, open flared bell at the muzzle with "
                              'the rocket nose, open rear collar, belly.'),
    'shelly_rpg_drum': (drum, "Shelly's RPG drum: fat bright green section between steel rings, grip, trigger guard, red trigger."),
    'shelly_rpg_top': (top, "Shelly's RPG top and left side: grey rail, sight unit with a red lens, black rear box, side tube, "
                            'radiation label, blue and red indicator lights.'),
}
