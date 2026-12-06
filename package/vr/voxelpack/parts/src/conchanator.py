"""Life's a Beach Conchanator (vacation.grp HUD 2510 / 2511, pickup 29): a big conch shell, its flared mouth to
the front, the ribbed whorls of the spire winding back to a point."""
import math

APEX = 57.0              # x of the spire's tip

# the body whorl, a body of revolution about x: (x, outer radius); the mouth flares at the front
BODY = [(0, 13.5), (1, 13.0), (3, 11.8), (6, 11.2), (10, 11.3), (15, 11.6), (19, 11.0), (23, 9.0), (26, 6.0)]
INNER = [(0, 12.0), (1, 11.3), (3, 9.9), (6, 8.8), (10, 7.4), (13, 5.4), (16, 2.5), (17, 0.0)]
# the spire's whorls behind the body: (centre x, half length, radius, centre offset y, z); each a ribbed bulge
WHORLS = [(32.0, 5.2, 9.0, 0.8, 0.4), (41.0, 4.0, 6.6, -0.5, 0.6), (47.5, 3.0, 4.6, -0.4, -0.4), (52.3, 2.3, 3.0, 0.3, -0.2),
          (55.6, 1.8, 1.9, 0.0, 0.2)]


def body_r(x):
    return next(r0 + (r1 - r0) * (x - x0) / (x1 - x0) for (x0, r0), (x1, r1) in zip(BODY[:-1], BODY[1:]) if x0 <= x <= x1)


def body(m):
    m.lathe('x', (0, 0), BODY, 'steel')
    # ribs: raised cords running from the shoulder to the lip, winding a sixth of a turn on the way
    for k in range(10):
        a0 = 2 * math.pi * k / 10
        prev = None
        for x in range(0, 26):
            a = a0 + (25 - x) * 0.042
            p = (x, (body_r(x) + 0.2) * math.cos(a), (body_r(x) + 0.2) * math.sin(a))
            if prev:                                        # some stretches of the crests are weathered warm brown
                m.line(prev, p, 1.15, 'warmgrey' if (x * 3 + k * 7) % 23 < 6 and p[2] < 3 else 'steel')
            prev = p
        prev = None
        for x in range(2, 25):                              # the groove beside each rib, darker
            a = a0 + (25 - x) * 0.042 + math.pi / 10
            p = (x, (body_r(x) - 0.3) * math.cos(a), (body_r(x) - 0.3) * math.sin(a))
            if prev:
                m.line(prev, p, 0.6, 'gunmetal', shade=4)
            prev = p
    # blunt knobs on the shoulder, one on every other rib
    for k in range(0, 10, 2):
        a = 2 * math.pi * k / 10 + 0.3
        m.ellipsoid((18, 12.2 * math.cos(a), 12.2 * math.sin(a)), (2.4, 2.0, 2.0), 'steel')
    # the mouth: a pale pink lining just inside the lip, dark further down the throat
    m.lathe('x', (0, 0), [(x, r + 1.3) for x, r in INNER if x <= 6], 'flesh')
    m.lathe('x', (0, 0), [(x, r + 1.3) for x, r in INNER if x >= 6], 'darkred', shade=1)
    m.lathe('x', (0, 0), INNER, None)
    m.cyl('x', (0, 0), 3.2, (16, 17), 'black', shade=0)
    # the outer lip flares further on the left and upper side, and runs out into the curled canal tip (HUD 2510)
    for i in range(13):
        a = math.radians(-150 + i * 12)                     # the upper left quarter, seen from the front
        y, z = 14.2 * math.cos(a), 14.2 * math.sin(a)
        if y > 2 or z < -6:
            m.ellipsoid((0.6, y, z), (1.2, 1.9, 1.9), 'steel')
    pts = [(1, 12, 7), (-2, 14.5, 9), (-5, 16, 9), (-7.5, 16, 6.5), (-8, 15, 4)]
    for i, (a, b) in enumerate(zip(pts[:-1], pts[1:])):
        m.line(a, b, 1.9 - 0.3 * i, 'steel')


def spire(m):
    # the whorls wind back to the apex: bulges with deep sutures between them, each crossed by slanted ribs
    for n, (cx, hx, r, oy, oz) in enumerate(WHORLS):
        m.ellipsoid((cx, oy, oz), (hx + 0.8, r, r), 'steel')
        ribs = (10, 8, 6, 0, 0)[n]
        for k in range(ribs):
            for groove in (0, 1):
                prev = None
                for i in range(-10, 11):
                    t = i / 10 * 0.9
                    rr = r * math.sqrt(1 - t * t) + (-0.2 if groove else 0.6)
                    a = 2 * math.pi * (k + 0.5 * groove) / ribs + t * 0.45 + n
                    p = (cx + t * hx, oy + rr * math.cos(a), oz + rr * math.sin(a))
                    if prev:
                        if groove:
                            m.line(prev, p, 0.6, 'gunmetal', shade=4)
                        else:
                            m.line(prev, p, 1.1 if n < 2 else 0.8, 'steel')
                    prev = p
    m.line((APEX - 1, 0, 0), (APEX + 2, 0, 0), 0.9, 'steel')    # the pointed tip


def spots(m):
    # the greenish algae flecks of the HUD art: single voxels on the shell's surface, on every side
    g = {'g': ['green', 5], 'h': ['green', 3]}
    for face, pts in (('top', ((5, -3), (11, 6), (17, -8), (22, 3), (9, 10), (27, -5), (33, 4), (36, -3), (41, 2), (3, 8), (47, -1), (14, -1))),
                      ('left', ((7, -6), (15, 4), (21, -3), (30, 3), (35, -4), (11, 8), (43, 1), (25, 7))),
                      ('right', ((6, 3), (13, -5), (19, 6), (28, -2), (34, 5), (41, -2), (23, -8), (9, -9))),
                      ('under', ((8, 5), (16, -6), (24, 2), (31, -4), (12, -2)))):
        for i, (u, v) in enumerate(pts):
            m.decal(face, (u, v), ['g' if i % 3 else 'gh'], g)


def grip(m):
    # the hand hold: one long blunt spine growing down and back out of the spire's first whorls, ringed like the shell
    for i, z in enumerate(range(3, 20)):
        cx = 37 + i * 0.28
        w = 3 if z < 15 else 2
        m.box((cx - w, cx + w), (-1, 1), (z, z), 'steel')
        m.box((cx - w + 1, cx + w - 1), (-2, 2), (z, z), 'steel')
    for z in (9, 12, 15, 18):
        m.paint((34, 46), (-2, 2), (z, z), 'gunmetal', shade=4)
    m.ellipsoid((41.8, 0, 19.5), (2.4, 1.9, 1.5), 'steel')


def shell(m):
    spire(m)
    body(m)
    grip(m)
    spots(m)


PARTS = {
    'conchanator_shell': (shell, 'Conchanator: a conch shell, the flared mouth with its pink lining to the front, ten winding ribs '
                                 'and shoulder knobs on the body whorl, a curled canal tip, the ribbed whorls of the spire winding '
                                 'back to a point, one long spine underneath to hold it by, brown weathering and green flecks.'),
}
