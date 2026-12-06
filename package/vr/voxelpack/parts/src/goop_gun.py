"""Alien Armageddon goop gun (HUD 22278-22283, pickup 22276): a fat drum-fed sprayer: a caged drum with a lit
blue goop cell, an octagonal rear housing with stepped back plates, a flat top rail and a pistol grip."""

MATERIALS = {
    'goop_cell': ([66, 70, 73, 76, 78, 79, 31], (170, 205, 255)),       # the lit goop in the cell
    'goop_blue': ([86, 88, 90, 92, 94, 95, 66], (50, 75, 150)),         # the cell's dark glass
    'goop_lamp': ([92, 65, 68, 71, 74, 77, 79], (110, 160, 240)),       # the blue light bars and lamps
}

AX = (0, 12)          # the drum's axis (y, z)
BZ = 8                # the rear housing's centre height


def octagon(m, x, cz, half_h, half_w, cham, mat, shade=None):
    """An octagonal slab across the gun at x = (x0, x1)."""
    for dz in range(-half_h, half_h + 1):
        w = half_w - max(0, abs(dz) - (half_h - cham))
        m.box(x, (-w, w), (cz + dz, cz + dz), mat, shade=shade)


def drum(m):
    # the cell inside: dark blue glass, the lit goop in the middle, steel end caps
    m.cyl('x', AX, 7.0, (11, 31), 'goop_blue')
    m.cyl('x', AX, 7.2, (20, 26), 'goop_cell')
    m.cyl('x', AX, 7.2, (23, 24), 'goop_cell', shade=6)
    for x in (15, 17, 29):
        m.cyl('x', AX, 7.2, (x, x), 'goop_lamp', shade=3)
    # cage: two heavy rings joined by four bars (top, bottom and the two flank bars below the windows)
    m.cyl('x', AX, 11.0, (8, 12), 'gunmetal', hollow=6.5)
    m.cyl('x', AX, 11.0, (30, 33), 'gunmetal', hollow=6.5)
    m.box((12, 30), (-5, 5), (1, 4), 'gunmetal')
    m.box((12, 30), (-6, 6), (20, 23), 'gunmetal')
    for s in (-1, 1):
        m.box((12, 30), (8 * s, 10 * s), (15, 19), 'gunmetal')
        m.box((12, 30), (10 * s, 10 * s), (16, 18), 'steel', shade=3)        # the lighter strip under the window
        m.box((17, 19), (10 * s, 10 * s), (17, 17), 'goop_lamp', shade=5)    # its two blue lamps and an orange one
        m.box((27, 28), (10 * s, 10 * s), (17, 17), 'goop_lamp', shade=5)
        m.box((31, 31), (10 * s, 10 * s), (17, 17), 'orange', shade=5)
        m.box((12, 12), (9 * s, 10 * s), (6, 14), 'steel', shade=4)          # window frame, lit edge
        m.line((13, 9 * s, 5), (29, 9 * s, 5), 0.8, 'steel')                 # the chrome bar over the window
    # front: the flange with its chrome lip and the short nozzle
    m.cyl('x', AX, 10.0, (5, 7), 'gunmetal')
    m.cyl('x', AX, 10.4, (6, 6), 'silver', shade=5)
    m.cyl('x', AX, 8.0, (3, 4), 'gunmetal', r2=10.0)
    m.cyl('x', AX, 5.5, (0, 2), 'steel', hollow=3.5)
    m.cyl('x', AX, 3.5, (1, 2), 'black', shade=0)
    m.cyl('x', AX, 3.0, (2, 2), 'goop_lamp', shade=2)
    # belly under the drum (the bulge of the pickup's underside)
    m.cyl('x', (0, 20), 5.0, (13, 29), 'gunmetal')
    m.cyl('x', (0, 20), 5.3, (20, 21), 'steel', shade=2)
    # the chrome collar between drum and housing
    m.cyl('x', (0, 11), 9.5, (34, 36), 'silver')
    m.cyl('x', (0, 11), 9.5, (36, 36), 'steel', shade=2)


def body(m):
    # octagonal housing behind the collar, 13 wide and 15 high
    octagon(m, (37, 60), BZ, 7, 6, 3, 'gunmetal')
    m.box((37, 58), (-4, 4), (16, 19), 'gunmetal')                           # the keel the grip and guard hang from
    m.box((37, 40), (-5, 5), (16, 21), 'gunmetal')
    # flat top rail from the drum to the back plate (the grey slab of the HUD frames)
    m.box((7, 62), (-4, 4), (0, 1), 'warmgrey')
    m.box((7, 62), (-3, 3), (-1, -1), 'warmgrey')
    m.box((7, 8), (-4, 4), (0, 2), 'warmgrey', shade=3)
    for x in (20, 34, 48):
        m.paint((x, x), (-4, 4), (-1, 0), 'black', shade=2)                  # rail joints
    m.paint((9, 61), (-3, -3), (-1, -1), 'warmgrey', shade=6)
    m.paint((9, 61), (3, 3), (-1, -1), 'warmgrey', shade=6)
    # stepped back plates: a wide octagon, then two smaller ones toward the player
    octagon(m, (61, 64), BZ, 8, 8, 4, 'gunmetal')
    octagon(m, (65, 67), BZ, 7, 7, 3, 'warmgrey')
    octagon(m, (68, 69), BZ, 5, 5, 2, 'gunmetal')
    octagon(m, (69, 69), BZ, 3, 3, 1, 'black', shade=2)
    m.paint((69, 69), (-1, 1), (BZ - 1, BZ + 1), 'steel', shade=3)
    m.paint((61, 61), (-8, 8), (0, 16), 'steel', shade=4, only='gunmetal')   # the wide plate's lit front edge
    for s in (-1, 1):
        # a blue light bar on each upper flank and a lamp on the back plate's side
        for x in range(43, 57):
            m.decal('left' if s > 0 else 'right', (x, 4), ['b', 'B'], {'b': ['goop_lamp', 6], 'B': ['goop_lamp', 3]})
        m.decal('left' if s > 0 else 'right', (62, 7), ['bb', 'bb'], {'b': ['goop_lamp', 5]})
        m.decal('left' if s > 0 else 'right', (39, 6), ['s', 's', 's', 's', 's'], {'s': ['steel', 4]})
        m.decal('left' if s > 0 else 'right', (58, 6), ['d', 'd', 'd', 'd', 'd'], {'d': ['black', 2]})
        m.decal('left' if s > 0 else 'right', (45, 9), ['dddddddddd'], {'d': ['black', 2]})


def grip(m):
    # raked grip, five wide, with a ribbed back strap and a butt cap
    for i, z in enumerate(range(17, 35)):
        x0 = 57 + (i + 2) // 5
        m.box((x0 + 1, x0 + 6), (-2, 2), (z, z), 'rubber')
        m.box((x0, x0 + 7), (-1, 1), (z, z), 'rubber')
        if i % 3 == 1 and i > 3:
            m.paint((x0 + 7, x0 + 7), (-1, 1), (z, z), 'gunmetal', shade=3)
            m.paint((x0 + 2, x0 + 5), (-2, -2), (z, z), 'gunmetal', shade=2)
            m.paint((x0 + 2, x0 + 5), (2, 2), (z, z), 'gunmetal', shade=2)
    m.paint((57, 70), (-2, 2), (34, 34), 'steel', shade=2)
    # trigger guard and trigger
    m.box((44, 44), (-1, 1), (20, 23), 'gunmetal')
    m.box((44, 57), (-1, 1), (24, 24), 'gunmetal')
    m.box((52, 53), (0, 0), (20, 21), 'steel', shade=4)
    m.box((53, 53), (0, 0), (22, 22), 'steel', shade=3)


PARTS = {
    'goop_gun_drum': (drum, 'Goop gun drum: a round cage (two rings, top, bottom and flank bars) around a blue glass cell with lit '
                            'goop, a flange with a chrome lip and a short nozzle, a belly tank, a chrome collar.'),
    'goop_gun_body': (body, 'Goop gun housing: octagonal rear housing with stepped octagonal back plates, a flat top rail, blue '
                            'light bars and lamps on the flanks.'),
    'goop_gun_grip': (grip, 'Goop gun grip: raked five-wide rubber grip with a ribbed strap and butt cap, trigger guard, trigger.'),
}
