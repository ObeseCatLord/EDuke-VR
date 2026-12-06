"""Alien Armageddon: Dea's energy claw (HUD 21921-21926, hand tile 21919): a jagged shard of blue energy riding
over the fist on a black knuckle frame."""

MATERIALS = {
    'claw_ice': ([90, 93, 95, 65, 68, 71, 74], (90, 130, 215)),       # the shard's body, deep to bright blue
    'claw_glint': ([72, 74, 76, 77, 78, 79, 31], (190, 220, 255)),    # its pale facets and white glints
}

# the shard's side outline: (x, top z, bottom z), straight between the points; two points one voxel apart = a step
OUTLINE = [(0, -14.0, -13.0), (6, -16.0, -11.0), (7, -17.0, -10.0), (26, -17.5, -6.0), (27, -16.0, -5.5),
           (44, -16.5, -4.0), (45, -16.5, -7.0), (55, -17.5, -6.0), (56, -18.0, -11.0), (72, -17.0, -11.0),
           (73, -16.0, -11.0), (79, -14.0, -12.0)]


def outline(x):
    for (x0, t0, b0), (x1, t1, b1) in zip(OUTLINE[:-1], OUTLINE[1:]):
        if x0 <= x <= x1:
            u = (x - x0) / max(1, x1 - x0)
            return t0 + (t1 - t0) * u, b0 + (b1 - b0) * u
    raise ValueError(x)


def blade(m):
    for x in range(0, 80):
        t, b = outline(x)
        zt, zb = int(round(t)), int(round(b))
        for z in range(zt, zb + 1):
            d = min(z - zt, zb - z)                          # a faceted section: one voxel at the edges, three inside
            hw = 0 if d < 1 or x < 2 else 1
            m.box((x, x), (-hw, hw), (z, z), 'claw_ice')
        m.paint((x, x), (0, 0), (zt, zt), 'claw_ice', shade=1)   # dark rims, like the HUD shard's outline
        m.paint((x, x), (0, 0), (zb, zb), 'claw_ice', shade=0)
    # pale facets (the light patches of HUD 21921-21926), the same on both flats, and white glints in them
    for cx, cz, rx, rz in ((14, -13, 5, 2), (33, -10, 6, 3), (40, -14, 3, 1), (51, -11, 3, 2), (64, -14, 5, 2), (22, -9, 3, 1)):
        for x in range(cx - rx, cx + rx + 1):
            for z in range(cz - rz, cz + rz + 1):
                if ((x - cx) / (rx + 0.3)) ** 2 + ((z - cz) / (rz + 0.3)) ** 2 <= 1.0:
                    m.paint((x, x), (-1, 1), (z, z), 'claw_glint', shade=3 + (x + z) % 2, only='claw_ice')
    for x, z in ((12, -14), (31, -11), (35, -9), (50, -12), (62, -15), (67, -13)):
        m.paint((x, x + 1), (-1, 1), (z, z), 'claw_glint', shade=6)
    # deep-blue veins running back along the flats
    for x0, x1, z in ((16, 28, -15), (36, 43, -6), (46, 54, -15), (57, 70, -12)):
        m.paint((x0, x1), (-1, 1), (z, z), 'claw_ice', shade=1, only='claw_ice')


def mount(m):
    # the cross bar the fist closes on, palm down (a punch grip): ribbed rubber between two steel collars
    m.cyl('y', (66, 0), 2.3, (-8, 8), 'rubber')
    for y in (-6, -3, 0, 3, 6):
        m.cyl('y', (66, 0), 2.3, (y, y), 'gunmetal', shade=2)
    for s in (-1, 1):
        m.cyl('y', (66, 0), 3.0, (9 * s, 9 * s), 'steel')
        # stirrup: a cheek on each side of the fist, leaning forward to the bridge over the knuckles
        m.box((63, 69), (10 * s, 11 * s), (-8, 3), 'black')
        m.box((64, 68), (10 * s, 11 * s), (4, 4), 'black')
        m.box((61, 70), (9 * s, 11 * s), (-10, -9), 'black')
        m.box((62, 62), (10 * s, 11 * s), (-8, -6), 'black')
        m.paint((66, 66), (11 * s, 11 * s), (0, 0), 'silver', shade=6)          # the bar's end bolt
        m.paint((64, 68), (11 * s, 11 * s), (-5, -5), 'gunmetal', shade=4)       # a panel line
        m.paint((61, 70), (11 * s, 11 * s), (-11, -11), 'steel', shade=4)
    # bridge over the back of the hand, with the keel the shard stands in running forward and back from it
    m.box((60, 71), (-9, 9), (-11, -10), 'black')
    m.box((59, 59), (-6, 6), (-11, -10), 'black')
    m.box((72, 72), (-6, 6), (-11, -10), 'black')
    m.box((52, 79), (-2, 2), (-11, -10), 'black')
    m.box((54, 77), (-1, 1), (-9, -9), 'gunmetal', shade=2)
    m.box((50, 53), (-1, 1), (-9, -7), 'gunmetal')                             # the keel's toe props the shard's step
    m.paint((60, 71), (-9, 9), (-11, -11), 'gunmetal', shade=4)
    for x, y in ((61, -8), (61, 8), (70, -8), (70, 8)):
        m.paint((x, x), (y, y), (-11, -11), 'silver', shade=6)
    for y in (-4, 4):                                                          # two emitter slits that glow with the shard
        m.paint((62, 69), (y, y), (-11, -11), 'claw_glint', shade=4)


PARTS = {
    'dea_claw_blade': (blade, 'Dea claw shard: a jagged blade of blue energy 80 long, stepped outline with shoulders and notches, '
                              'faceted section (one voxel at the rims, three inside), pale facets, white glints, dark veins.'),
    'dea_claw_mount': (mount, 'Dea claw mount: a ribbed rubber cross bar for the fist (punch grip), a black stirrup (a cheek on each side, a bridge '
                              'over the back of the hand) and the keel the shard stands in, with rivets and two emitter slits.'),
}
