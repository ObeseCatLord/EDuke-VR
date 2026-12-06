"""Life's a Beach Coconut Launcher (vacation.grp HUD 2544, pickup 23): a fat, short bundle of bamboo canes round
one wide launch tube, lashed with crossed ropes, a leaf sprig, a coconut in the mouth."""
import math

N = 9                    # canes round the launch tube
RING = 7.7               # their centres' distance from the axis
R = 2.9                  # cane radius
BORE = 4.5               # the launch tube's bore (a coconut fits)
GRIP_X = 47.0            # the handle's centre where it meets the bundle


def ring(i):
    a = 2 * math.pi * (i + 0.5) / N + math.pi / 2          # no cane dead centre underneath: two straddle the handle
    return (RING * math.cos(a), RING * math.sin(a))


def canes(m):
    # the launch tube: one wide cane in the middle, its wall showing as a dark ring at both ends
    m.cyl('x', (0, 0), 6.2, (2, 69), 'bamboodk')
    for i in range(N):
        c = ring(i)
        x0, x1 = (0, 3, 1, 4, 0, 2, 4, 1, 3)[i], 71 - (2, 0, 4, 1, 3, 0, 2, 5, 1)[i]
        m.cyl('x', c, R, (x0, x1), 'bamboo')
        for n in (11 + (i * 5) % 9, 27 + (i * 7) % 8, 43 + (i * 4) % 9, 59 + (i * 3) % 7):
            if x0 + 2 < n < x1 - 2:                         # a node: a dark groove and a swollen pale ring behind it
                m.cyl('x', c, R + 0.15, (n, n), 'bamboodk', shade=1)
                m.cyl('x', c, R + 0.5, (n + 1, n + 1), 'bamboo', shade=6)
        m.cyl('x', c, R - 1.3, (x0, x0), 'black', shade=0)  # the canes' own small bores, front and rear
        m.cyl('x', c, R - 1.3, (x1, x1), 'black', shade=1)
    # darker streaks of old cane along some flanks
    for i, xs in ((0, (20, 34)), (2, (36, 50)), (4, (14, 26)), (5, (44, 58)), (7, (24, 40)), (8, (52, 64))):
        c = ring(i)
        m.paint(xs, (c[0] - 3, c[0] + 3), (c[1] - 1, c[1] + 3), 'bamboodk', shade=4, only='bamboo')
    # the big open mouth and the open rear of the launch tube
    m.cyl('x', (0, 0), BORE, (0, 13), None)
    m.cyl('x', (0, 0), BORE + 0.9, (2, 13), 'bamboodk', hollow=BORE, shade=2)
    m.cyl('x', (0, 0), BORE, (14, 14), 'black', shade=0)
    m.cyl('x', (0, 0), BORE, (64, 71), None)
    m.cyl('x', (0, 0), BORE + 0.9, (64, 69), 'bamboodk', hollow=BORE, shade=1)
    m.cyl('x', (0, 0), BORE, (63, 63), 'black', shade=0)


def coconut(m):
    # the loaded coconut, sitting a little way down the mouth: brown, hairy, its three eyes to the front
    m.ellipsoid((9.5, 0, 0), (4.6, 4.4, 4.4), 'wood')
    for y, z in ((-1, -1), (1, -1), (0, 1)):
        m.paint((5, 6), (y, y), (z, z), 'black', shade=2)
    m.paint((5, 7), (-3, 3), (-4, -3), 'tan', shade=4, only='wood')


def lashing(m):
    # two rope lashings, each a pair of loops crossing on the flanks (the X of the pickup sprite), knots, loose ends
    rr = 11.0
    for x0 in (17, 55):
        for s in (1, -1):
            prev = None
            for k in range(49):
                a = 2 * math.pi * k / 48
                p = (x0 + s * 3.6 * math.sin(a), rr * math.cos(a), rr * math.sin(a))
                if prev:
                    m.line(prev, p, 0.85, 'rope')
                prev = p
        m.ellipsoid((x0, 0, -rr - 0.3), (1.8, 1.6, 1.3), 'rope')            # the knot on top
    m.line((17, 1, -11), (12, 4, -12.5), 0.7, 'rope')
    m.line((55, -10, 5), (59, -12, 10), 0.7, 'rope')
    m.line((59, -12, 10), (58, -12, 13), 0.7, 'rope', shade=2)
    # a strand along the top between the lashings
    m.line((20, -3, -10.6), (52, 3, -10.6), 0.7, 'rope')


def sprig(m):
    # the leaf sprig of HUD 2544: a looping green stem caught under the rear lashing and two leaves
    pts = [(54, 3, -11), (49, 5, -15), (43, 5, -17), (38, 4, -15), (37, 3, -12)]
    for a, b in zip(pts[:-1], pts[1:]):
        m.line(a, b, 0.9, 'leaf')
    m.ellipsoid((40, 5.5, -18.5), (3.6, 1.7, 0.9), 'leaf')
    m.ellipsoid((34.5, 3, -11.5), (3.0, 1.5, 0.9), 'leaf')
    m.paint((37, 43), (5, 6), (-19, -19), 'leaf', shade=6)
    m.paint((32, 37), (3, 3), (-12, -12), 'leaf', shade=6)


def stub(m, cx, z0, z1, rake, r):
    for i, z in enumerate(range(z0, z1 + 1)):
        m.cyl('z', (cx + i * rake, 0), r, (z, z), 'bamboo')
    mid = (z0 + z1) // 2 + 1
    m.cyl('z', (cx + (mid - z0) * rake, 0), r + 0.45, (mid, mid), 'bamboodk', shade=1)
    m.cyl('z', (cx + (z1 - z0) * rake, 0), r - 1.3, (z1, z1), 'bamboodk', shade=0)


def handle(m):
    # the shoulder launcher's pistol grip: a raked bamboo stub lashed under the bundle, with a trigger peg
    m.box((GRIP_X - 3, GRIP_X + 3), (-2, 2), (8, 10), 'bamboodk')           # saddle between the two bottom canes
    stub(m, GRIP_X, 9, 23, 0.25, 2.7)
    m.coil('z', (GRIP_X + 0.3, 0), 3.2, (10, 12), 'rope', wire=0.8, pitch=1.6)
    m.line((GRIP_X - 5, 0, 9), (GRIP_X - 4.6, 0, 13), 0.8, 'bamboodk')
    # the fore grip for the off hand
    m.box((20, 25), (-2, 2), (8, 10), 'bamboodk')
    stub(m, 22.5, 9, 18, 0.0, 2.6)
    m.coil('z', (22.5, 0), 3.1, (10, 12), 'rope', wire=0.8, pitch=1.6)


PARTS = {
    'coconut_launcher_canes': (canes, 'Coconut Launcher bundle: nine bamboo canes with nodes and staggered ends round one wide '
                                      'launch tube, open at the mouth and the rear.'),
    'coconut_launcher_coconut': (coconut, 'Coconut Launcher round: a brown coconut sitting in the mouth, eyes to the front.'),
    'coconut_launcher_lashing': (lashing, 'Coconut Launcher lashings: two crossed rope lashings with knots, loose ends and a top strand.'),
    'coconut_launcher_sprig': (sprig, 'Coconut Launcher leaf sprig: a looping green stem and two leaves on the top.'),
    'coconut_launcher_handle': (handle, 'Coconut Launcher handles: a raked bamboo pistol grip with a trigger peg, and a fore grip, '
                                        'both lashed under the bundle.'),
}
