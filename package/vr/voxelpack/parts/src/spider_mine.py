"""Alien Armageddon: the spider mine (HUD 10700-10710, pickup 8904): a chamfered grey disc with a red lens, two
round lugs ahead and a ribbed stem behind."""
import math

EARS = [(-11.5, 15.0), (-11.5, -15.0)]


def _apothem(x, y):
    return max(x * math.cos(k * math.pi / 4) + y * math.sin(k * math.pi / 4) for k in range(8))


def body(m):
    # eight-sided disc: a thick rim, a chamfer up to the top plate
    for z, R in ((2, 11.5), (3, 13.0), (4, 14.5), (5, 15.5), (6, 15.5), (7, 15.5), (8, 14.0)):
        for x in range(-16, 17):
            for y in range(-16, 17):
                if _apothem(x, y) <= R:
                    m.box((x, x), (y, y), (z, z), 'steel')
    # two round lugs ahead (HUD 10700: the ribbed knuckles either side), with a lit cap
    for ex, ey in EARS:
        m.cyl('z', (ex, ey), 5.6, (4, 7), 'steel')
        m.cyl('z', (ex, ey), 4.8, (3, 3), 'steel')
        m.cyl('z', (ex, ey), 3.0, (2, 2), 'silver', shade=5)
        for dx in (-3, -1, 1, 3):
            m.paint((round(ex) + dx, round(ex) + dx), (round(ey) - 6, round(ey) + 6), (3, 4), 'gunmetal', shade=3, only='steel')
        m.cyl('z', (ex, ey), 2.0, (8, 10), 'black')                  # foot
    # ribbed stem toward the player, rounded at its end
    m.box((13, 21), (-3, 3), (3, 7), 'steel')
    m.box((22, 22), (-2, 2), (4, 7), 'steel')
    for x in range(15, 22, 2):
        m.paint((x, x), (-3, 3), (3, 7), 'gunmetal', shade=3)
    m.paint((14, 21), (0, 0), (3, 3), 'silver', shade=5)
    m.cyl('z', (19, 0), 2.0, (8, 10), 'black')
    # dark seams from the ring to the rim at the eight corners
    for z in (2, 3, 4):
        for x in range(-16, 17):
            for y in range(-16, 17):
                r = math.hypot(x, y)
                if r < 9.5:
                    continue
                k = (math.atan2(y, x) / (math.pi / 4)) - 0.5
                if abs(k - round(k)) * (math.pi / 4) * r < 0.6:
                    m.paint((x, x), (y, y), (z, z), 'gunmetal', shade=2, only='steel')
    m.paint((-16, 16), (-16, 16), (5, 5), 'silver', shade=5, only='steel')    # lit rim edge
    m.paint((-16, 16), (-16, 16), (8, 8), 'gunmetal', shade=4, only='steel')


def lens(m):
    # beaded ring round the lens
    m.cyl('z', (0, 0), 9.2, (1, 1), 'steel')
    m.cyl('z', (0, 0), 8.6, (0, 0), 'silver', hollow=6.4)
    for x in range(-9, 10):
        for y in range(-9, 10):
            r = math.hypot(x, y)
            if 6.4 < r <= 8.6:
                k = int((math.atan2(y, x) + math.pi) / (2 * math.pi) * 28)
                m.paint((x, x), (y, y), (0, 0), 'white' if k % 2 else 'steel', shade=6 if k % 2 else 3)
    # the lens: a low marbled red dome
    m.ellipsoid((0, 0, 1.5), (6.4, 6.4, 2.6), 'darkred')
    m.box((-7, 7), (-7, 7), (2, 4), None)
    m.box((-6, 6), (-6, 6), (2, 2), 'steel', shade=2)
    for x in range(-6, 7):
        for y in range(-6, 7):
            h = (x * 5 + y * 11 + x * y) % 7
            if h == 0 and abs(x) + abs(y) < 5:
                m.paint((x, x), (y, y), (-2, 1), 'red', shade=5, only='darkred')
            elif h in (1, 2, 3):
                m.paint((x, x), (y, y), (-2, 1), 'ember', shade=3, only='darkred')
    m.paint((-3, -1), (1, 3), (-2, -1), 'pale', shade=5)                         # glint
    # the two posts between the lens and the stem (HUD 10700)
    for y0 in (-4, 2):
        m.box((9, 12), (y0, y0 + 2), (-1, 2), 'steel')
        m.paint((9, 12), (y0, y0 + 2), (-1, -1), 'silver', shade=5)
    m.box((9, 12), (-1, 1), (1, 2), 'gunmetal', shade=2)


PARTS = {
    'spider_mine_body': (body, 'Spider mine body: eight-sided chamfered disc 31 across, two round ribbed lugs ahead, a ribbed stem '
                               'behind, three feet, corner seams.'),
    'spider_mine_lens': (lens, 'Spider mine lens: beaded ring, low marbled red dome, the two posts toward the stem.'),
}
