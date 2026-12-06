"""Alien Armageddon cluster bomb (HUD 13006 / 13007, pickup 13004): a cast-iron tube mace held upright, a
flanged head bristling with spikes on top and a smaller spiked cap underneath. Drawn upright: z is the long
axis (top at small z), the tube's axis is x = y = 0."""
import math

MATERIALS = {'cb_iron': ([1, 2, 3, 4, 6, 8, 11], (52, 50, 56))}      # dark cast iron


def spike(m, base, d, length, r=1.0):
    """A tapering spike from `base` along direction d: a thick root, a thin shank, a bright point."""
    n = math.sqrt(sum(v * v for v in d))
    d = [v / n for v in d]
    at = lambda t: tuple(base[i] + d[i] * t for i in range(3))
    m.line(at(0), at(length * 0.4), r, 'cb_iron', shade=3)
    m.line(at(length * 0.35), at(length * 0.8), 0.7, 'cb_iron', shade=4)
    m.line(at(length * 0.8), at(length), 0.5, 'steel', shade=4)


def body(m):
    # tube: 11 across, rough cast iron
    m.cyl('z', (0, 0), 5.6, (11, 34), 'cb_iron')
    # the head: a wide flange with a lip (the band of HUD 13006) and a dome above it
    m.cyl('z', (0, 0), 7.6, (9, 12), 'cb_iron')
    m.cyl('z', (0, 0), 7.9, (10, 10), 'cb_iron', shade=5)                # lit upper lip
    m.cyl('z', (0, 0), 7.9, (12, 12), 'black', shade=1)                   # shadow under the flange
    m.cyl('z', (0, 0), 6.3, (13, 13), 'black', shade=2)
    m.lathe('z', (0, 0), [(3, 2.2), (4, 4.2), (5, 5.4), (7, 6.5), (9, 7.0)], 'cb_iron')
    # foot: a narrow ring, a groove, a rounded cap
    m.cyl('z', (0, 0), 6.5, (30, 31), 'cb_iron')
    m.cyl('z', (0, 0), 6.7, (30, 30), 'cb_iron', shade=4)
    m.cyl('z', (0, 0), 5.7, (32, 32), 'black', shade=1)
    m.lathe('z', (0, 0), [(33, 5.6), (35, 4.6), (36, 3.0), (37, 1.5)], 'cb_iron')
    # casting seams down both flanks, a groove round the middle, pitted highlights
    for y in (-6, 6):
        m.paint((0, 0), (y, y), (14, 29), 'cb_iron', shade=5 if y < 0 else 4)
    for x in (-6, 6):
        m.paint((x, x), (0, 0), (14, 29), 'cb_iron', shade=4)
    m.cyl('z', (0, 0), 5.7, (21, 21), 'black', shade=2, hollow=4.6)
    for a, z, s in ((20, 15, 5), (75, 18, 1), (130, 16, 4), (200, 19, 1), (250, 15, 5), (310, 17, 1),
                    (40, 25, 1), (100, 27, 4), (165, 24, 5), (225, 26, 1), (285, 28, 4), (345, 24, 5)):
        x, y = round(5.2 * math.cos(math.radians(a))), round(5.2 * math.sin(math.radians(a)))
        m.paint((x - 1, x + 1), (y - 1, y + 1), (z, z), 'cb_iron', shade=s, only='cb_iron')
    # eight rivets round the flange
    for k in range(8):
        a = math.radians(22.5 + 45 * k)
        x, y = round(7.3 * math.cos(a)), round(7.3 * math.sin(a))
        m.paint((x, x), (y, y), (11, 11), 'steel', shade=5)


def spikes(m):
    # head: a ring of eight flaring outward and up from the dome, a ring of eight level ones under the flange
    # lip, four steep ones and one straight up
    for k in range(8):
        a = math.radians(45 * k)
        c, s = math.cos(a), math.sin(a)
        spike(m, (5.0 * c, 5.0 * s, 6), (c, s, -0.6), 8.5, r=1.2)
    for k in range(8):
        a = math.radians(22.5 + 45 * k)
        c, s = math.cos(a), math.sin(a)
        spike(m, (6.5 * c, 6.5 * s, 9), (c, s, -0.15), 6.5 if k % 2 else 5.0, r=1.0)
    for k in range(4):
        a = math.radians(30 + 90 * k)
        c, s = math.cos(a), math.sin(a)
        spike(m, (2.6 * c, 2.6 * s, 4), (c * 0.5, s * 0.5, -1), 4.5, r=1.0)
    spike(m, (0, 0, 3), (0, 0, -1), 3.0)
    # foot: six short ones flaring out and down, three under the cap
    for k in range(6):
        a = math.radians(15 + 60 * k)
        c, s = math.cos(a), math.sin(a)
        spike(m, (4.6 * c, 4.6 * s, 34), (c, s, 0.6), 6.0, r=1.0)
    for k in range(3):
        a = math.radians(75 + 120 * k)
        c, s = math.cos(a), math.sin(a)
        spike(m, (1.8 * c, 1.8 * s, 36), (c * 0.35, s * 0.35, 1), 3.6, r=0.8)


PARTS = {
    'cluster_bomb_body': (body, 'Cluster bomb body, upright: cast-iron tube 11 across, flanged domed head with a lit lip and '
                                'rivets, ringed foot with a rounded cap, casting seams, a groove, pitted highlights.'),
    'cluster_bomb_spikes': (spikes, 'Cluster bomb spikes: 21 tapering spikes on the head (two rings of eight, four steep, one '
                                    'on top) and nine on the foot, dark roots and bright points.'),
}
