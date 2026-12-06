"""Alien Armageddon energy saber (HUD 10928-10930, pickup 10934): a chrome hilt with a clawed emitter and a
broad, flat blade of light."""
import math

MATERIALS = {
    'saber_core': ([216, 217, 218, 219, 220, 221, 222], (250, 225, 150)),     # the blade's pale heart
    'saber_edge': ([203, 204, 213, 214, 215, 216, 217], (235, 150, 80)),      # its orange rim
}

TIP, BASE = 0, 104          # blade from the tip to the emitter
HX = 105                    # hilt starts here


def blade_half(x):
    """Half height of the blade at x: broad at the emitter, a steady taper, a slanted point."""
    u = (x - TIP) / (BASE - TIP)
    return 2.6 + 1.9 * u


def blade(m):
    for x in range(TIP, BASE + 1):
        h = blade_half(x)
        top, bot = -h, h
        if x < 12:                                   # the point: the back edge runs straight, the cutting edge sweeps up
            bot = h - (12 - x) * (2 * h - 1.0) / 12.0
        zt, zb = int(round(top)), int(round(bot))
        for z in range(zt, zb + 1):
            edge = z in (zt, zb) or x == TIP
            m.box((x, x), (0, 0), (z, z), 'saber_edge' if edge else 'saber_core')
            if not edge and zt + 1 < z < zb - 1 and x > 3:      # the flat is three voxels thick, the rims one
                m.box((x, x), (-1, 1), (z, z), 'saber_core')
            elif not edge and x > 1:
                m.box((x, x), (-1, 1), (z, z), 'saber_edge')
    # the bright streaks of the HUD blade: a white-hot line along the middle of each flat, broken twice
    for y in (-1, 1):
        for x0, x1 in ((8, 40), (44, 78), (82, 102)):
            m.paint((x0, x1), (y, y), (0, 0), 'saber_core', shade=6)
        for x0, x1 in ((20, 60), (70, 98)):
            m.paint((x0, x1), (y, y), (-2, -2), 'saber_core', shade=5)
    # the blade flares where it leaves the emitter
    for z in (-5, 5):
        m.box((BASE - 2, BASE), (0, 0), (z, z), 'saber_edge')


def hilt(m):
    c = (0, 0)
    # emitter: a short chrome throat and two claws that clasp the root of the blade (pickup 10934, left end)
    m.cyl('x', c, 2.4, (HX, HX + 3), 'silver')
    m.cyl('x', c, 1.2, (HX, HX), 'saber_core', shade=6)
    for s in (-1, 1):
        m.line((HX + 2, 0, 3 * s), (HX - 3, 0, 6 * s), 0.9, 'steel')
        m.line((HX - 3, 0, 6 * s), (HX - 7, 0, 6 * s), 0.9, 'steel')
        m.box((HX - 8, HX - 7), (0, 0), (5 * s, 5 * s), 'silver', shade=6)
    m.cyl('x', c, 3.0, (HX + 4, HX + 4), 'steel', shade=5)
    # neck with two grooves
    m.cyl('x', c, 2.0, (HX + 5, HX + 8), 'silver')
    m.cyl('x', c, 2.0, (HX + 6, HX + 6), 'gunmetal', shade=2)
    # black switch housing, wider than the hilt, with the control box under it and a red stud
    m.cyl('x', c, 3.2, (HX + 9, HX + 13), 'black')
    m.box((HX + 9, HX + 13), (-1, 1), (3, 4), 'black')
    m.box((HX + 10, HX + 12), (-1, 1), (5, 5), 'gunmetal', shade=3)
    m.paint((HX + 11, HX + 11), (0, 0), (-3, -3), 'red', shade=6)
    m.cyl('x', c, 2.6, (HX + 14, HX + 15), 'silver')
    m.cyl('x', c, 2.9, (HX + 14, HX + 14), 'silver', shade=6)
    # handle: chrome tube with six black rubber strips along it
    m.cyl('x', c, 2.5, (HX + 16, HX + 34), 'silver')
    for k in range(6):
        a = math.radians(30 + 60 * k)
        y, z = 2.6 * math.cos(a), 2.6 * math.sin(a)
        m.line((HX + 17, y, z), (HX + 33, y, z), 0.75, 'rubber')
    m.paint((HX + 16, HX + 34), (-3, 3), (-3, -3), 'white', shade=6, only='silver')
    # pommel with a ring groove and a belt stud
    m.cyl('x', c, 3.0, (HX + 35, HX + 36), 'silver')
    m.cyl('x', c, 2.4, (HX + 37, HX + 37), 'steel', shade=2)


PARTS = {
    'energy_saber_blade': (blade, 'Energy saber blade: a broad flat blade of light 105 long, one voxel thick at its orange rims and '
                                  'three in its pale flat, tapering to a slanted point, with white-hot streaks.'),
    'energy_saber_hilt': (hilt, 'Energy saber hilt: chrome tube with black rubber strips, a wider black switch housing with a '
                                'control box, a grooved neck, an emitter throat with two claws, a pommel.'),
}
