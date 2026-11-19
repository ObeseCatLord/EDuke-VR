"""Life's a Beach Triple Poison Shooter (vacation.grp HUD 2536-2540, pickup 22): three long bamboo blowpipes in
a lashed bundle of shorter canes."""
import math

ROW = [(-5, 0), (0, 0), (5, 0)]                       # the three shooters, side by side (HUD 2537)
OUTER = [(-2.5, -4.3), (2.5, -4.3), (-2.5, 4.3), (2.5, 4.3)]


def cane(m, c, x0, x1, r, nodes, bore=True):
    m.cyl('x', c, r, (x0, x1), 'bamboo')
    for n in nodes:                                   # a node: a dark groove with a swollen pale ring behind it
        if x0 + 1 < n < x1 - 1:
            m.cyl('x', c, r + 0.15, (n, n), 'bamboodk', shade=1)
            m.cyl('x', c, r + 0.45, (n + 1, n + 1), 'bamboo', shade=6)
    if bore:
        m.cyl('x', c, r - 1.2, (x0, x0), 'black', shade=0)
        m.cyl('x', c, r - 1.2, (x1, x1), 'black', shade=1)


def bundle(m):
    for i, c in enumerate(ROW):
        cane(m, c, 0 + (i == 1), 93 - 2 * (i == 0), 2.7, [13 + 3 * i, 29 - 2 * i, 45 + 4 * i, 62 - 3 * i, 78 + i])
    for i, c in enumerate(OUTER):
        cane(m, c, 26 + 3 * (i % 2) + (i // 2), 89 + (i % 3), 2.7, [39 - 3 * i, 55 + 2 * i, 74 - i])
    # darker streaks of old cane along some flanks
    for c, xs in ((ROW[0], (30, 44)), (OUTER[1], (40, 60)), (OUTER[2], (30, 50)), (ROW[2], (55, 70))):
        m.paint(xs, (c[0] - 3, c[0] + 3), (c[1] - 1, c[1] + 2), 'bamboodk', shade=4, only='bamboo')


def lashing(m):
    # two rope lashings wound round the bundle, a strand crossing the top between them, loose ends
    for x0 in (30, 68):
        m.coil('x', (0, 0), 8.2, (x0, x0 + 5), 'rope', wire=0.95, pitch=2.4)
    m.line((35, -5, -6.5), (68, 5, -6.5), 0.8, 'rope')
    m.line((68, -7, 2), (64, -9, 6), 0.7, 'rope')
    m.line((30, 7, 3), (27, 9, 7), 0.7, 'rope')
    # a vine with two leaves caught under the front lashing (the tendrils of HUD 2536)
    m.line((29, -6, -5), (18, -8, -3), 0.6, 'leaf')
    m.line((18, -8, -3), (13, -8, 1), 0.6, 'leaf')
    m.ellipsoid((14, -8.5, 2.5), (3.2, 0.8, 1.8), 'leaf')
    m.ellipsoid((21, -8.5, -4), (2.6, 0.8, 1.6), 'leaf')


def handle(m):
    # a lashed bamboo stub to hold it by, raked back, and a peg for the trigger finger
    for i, z in enumerate(range(6, 20)):
        cx = 75 + i * 0.3
        m.cyl('z', (cx, 0), 2.45, (z, z), 'bamboo')
    m.cyl('z', (75 + 7 * 0.3, 0), 2.9, (13, 13), 'bamboodk', shade=1)
    m.cyl('z', (75 + 13 * 0.3, 0), 1.2, (19, 19), 'bamboodk', shade=0)
    m.coil('z', (75.3, 0), 2.9, (6, 8), 'rope', wire=0.8, pitch=1.6)
    m.line((69, 0, 6), (68, 0, 10), 0.8, 'bamboodk')


PARTS = {
    'poison_shooter_bundle': (bundle, 'Triple Poison Shooter canes: three long bamboo blowpipes side by side with open bores, '
                                      'four shorter canes packed above and below, nodes, darker streaks.'),
    'poison_shooter_lashing': (lashing, 'Triple Poison Shooter lashings: two wound rope lashings, a crossing strand, loose ends, '
                                        'a vine with two leaves.'),
    'poison_shooter_handle': (handle, 'Triple Poison Shooter handle: a raked bamboo stub lashed under the rear, and a trigger peg.'),
}
