"""Alien Armageddon ice bomb (HUD 19914, icon 19919, pickup 19915): pewter balls chased with paisley scrolls,
carried three at a time. One ball is drawn here (centre 0, 0, 0) with its engraving; the recipe places it
three times, turned differently, on a small dark core."""
import math

R = 8.5
MATERIALS = {'ib_pewter': ([3, 5, 8, 11, 14, 17, 21], (128, 124, 130))}


def _frame(a):
    n = math.sqrt(sum(v * v for v in a))
    a = [v / n for v in a]
    h = (0.0, 0.0, 1.0) if abs(a[2]) < 0.9 else (1.0, 0.0, 0.0)
    e1 = [a[1] * h[2] - a[2] * h[1], a[2] * h[0] - a[0] * h[2], a[0] * h[1] - a[1] * h[0]]
    n = math.sqrt(sum(v * v for v in e1))
    e1 = [v / n for v in e1]
    e2 = [a[1] * e1[2] - a[2] * e1[1], a[2] * e1[0] - a[0] * e1[2], a[0] * e1[1] - a[1] * e1[0]]
    return a, e1, e2


def _ball(m, scrolls):
    """scrolls: [(axis direction, half angle in degrees, turn of the tip in degrees, handedness)]."""
    m.ellipsoid((0, 0, 0), (R, R, R), 'ib_pewter')
    frames = [(_frame(a), math.radians(t0), math.radians(tw), hand) for a, t0, tw, hand in scrolls]
    n = int(R) + 1
    for x in range(-n, n + 1):
        for y in range(-n, n + 1):
            for z in range(-n, n + 1):
                d = math.sqrt(x * x + y * y + z * z)
                if not (R - 1.3 < d <= R):
                    continue
                u = (x / d, y / d, z / d)
                best = None
                for (a, e1, e2), t0, tw, hand in frames:
                    th = math.acos(max(-1.0, min(1.0, sum(u[i] * a[i] for i in range(3)))))
                    ph = math.atan2(sum(u[i] * e2[i] for i in range(3)), sum(u[i] * e1[i] for i in range(3))) * hand + tw
                    tm = t0 * (1 + 0.38 * math.cos(ph))             # a teardrop: longer toward its tip
                    s = th / tm
                    if best is None or s < best[0]:
                        best = (s, ph, tm)
                s, ph, tm = best
                turn = (ph / (2 * math.pi)) % 1.0
                if s < 0.2:                                         # the boss in the eye of the scroll
                    m.paint((x, x), (y, y), (z, z), 'ib_pewter', shade=6)
                elif s < 0.8:                                       # the scroll: a groove winding out of the eye
                    v = (s * 1.7 - turn) % 1.0
                    if v < 0.24:
                        m.box((x, x), (y, y), (z, z), None)
                    elif v > 0.82:
                        m.paint((x, x), (y, y), (z, z), 'ib_pewter', shade=5)
                elif s < 1.0:                                       # the beaded border
                    m.paint((x, x), (y, y), (z, z), 'ib_pewter', shade=5 if int(turn * 14) % 2 else 2)
                elif s < 1.0 + 0.11 / tm:                           # the cut line round each scroll
                    m.paint((x, x), (y, y), (z, z), 'ib_pewter', shade=1)
    # the metal under the cut lines is dark
    m.ellipsoid((0, 0, 0), (R - 1.3, R - 1.3, R - 1.3), 'ib_pewter', shade=1)


def ball_a(m):
    _ball(m, [((1, 0.3, -0.4), 52, 0, 1), ((-1, 0.5, 0.3), 50, 120, -1), ((0.1, -1, 0.5), 48, 200, 1),
              ((-0.2, 0.2, -1), 40, 60, -1), ((0.2, 0.6, 1), 44, 300, 1)])


def ball_b(m):
    _ball(m, [((0.4, 1, -0.3), 52, 90, -1), ((0.3, -1, -0.4), 50, 210, 1), ((-1, -0.1, 0.4), 50, 20, -1),
              ((1, 0.1, 0.7), 46, 150, 1), ((-0.3, 0.1, -1), 40, 270, 1)])


def core(m):
    m.ellipsoid((0, 0, 0), (3.5, 3.5, 3.5), 'ib_pewter', shade=1)


PARTS = {
    'ice_bomb_ball_a': (ball_a, 'Ice bomb ball, 17 across: pewter chased with five paisley scrolls (a boss in each eye, a wound '
                                'groove, a beaded border, a cut line round it).'),
    'ice_bomb_ball_b': (ball_b, 'Ice bomb ball, 17 across, a second engraving so the three balls do not repeat.'),
    'ice_bomb_core': (core, 'Ice bomb core: a small dark knot where the three balls meet.'),
}
