"""Life's a Beach Triple Poison Shooter (reskin of the chaingun; HUD 2536 idle, 2537-2540 the three mouths
spitting; pickup 22).

Modelled on the HANDHELD art, not the pickup (which is skinnier and lighter): a THICK, ROUND bundle. Three
large reeds, the blowpipes, lie side by side in the core and stick out in front as the three mouths of HUD
2537; a ring of smaller dark reeds is packed all the way round them, so the cross-section is a full oval, about
twice as wide as it is high. A thick pale rope is wound twice round the bundle at a slant with a knot on top,
thin cord loops bind it further forward, and a lashed bamboo stub under the rear is the handle. Original work,
procedural shapes only.

Moving parts (counters = kickback_pic, shots on 3, 6, 9 as for the chaingun): each blowpipe jerks back in turn.
"""
import math

A, B = 12.2, 6.6            # the ring of small reeds: semi-axes of the oval their centres lie on (y, z)
ZC = 1.0                    # the bundle's axis height


def oval(n):
    """n points evenly spaced along the oval (by arc length)."""
    pts = [(A * math.cos(t), B * math.sin(t)) for t in [i * 2 * math.pi / 720 for i in range(720)]]
    acc, last = [0.0], pts[0]
    for p in pts[1:]:
        acc.append(acc[-1] + math.dist(p, last))
        last = p
    out = []
    for k in range(n):
        want = acc[-1] * k / n
        i = min(range(720), key=lambda j: abs(acc[j] - want))
        out.append(pts[i])
    return out


def build(m):
    m.material('reed', [98, 100, 102, 144, 145, 146, 147])      # dark, weathered cane
    m.material('reedlt', [102, 144, 145, 146, 147, 148, 150])   # the blowpipes: a little fresher
    m.material('rope', [172, 176, 180, 183, 186, 189, 191])     # thick pale hemp
    m.material('cord', [100, 102, 104, 106, 108, 110, 112])
    # ---- packing: the dark heart between the pipes, so nothing shows through
    m.cyl('x', (0, ZC), 5.0, (14, 84), 'reed', shade=0, squash=1.0)
    m.cyl('x', (-6, ZC), 4.6, (14, 84), 'reed', shade=0)
    m.cyl('x', (6, ZC), 4.6, (14, 84), 'reed', shade=0)
    # ---- the ring of smaller reeds all the way round, ends staggered, node rings
    for k, (y, z) in enumerate(oval(18)):
        a, b = 10 + (k * 5) % 8, 88 - (k * 3) % 7
        c = (y, ZC + z)
        m.cyl('x', c, 2.05, (a, b), 'reed')
        m.cyl('x', c, 0.9, (a, a), 'black', shade=1)
        m.cyl('x', c, 0.9, (b, b), 'black', shade=1)
        for x in range(a + 4 + (k * 7) % 9, b - 2, 12):
            m.cyl('x', c, 2.3, (x, x), 'reed', shade=1)
        if k % 3 == 0:                                         # a sun-bleached streak on the outer face
            m.line((a + 8, y * 1.14, ZC + z * 1.2), (a + 26, y * 1.14, ZC + z * 1.2), 0.6, 'reedlt', shade=4)
    # ---- the three large blowpipes in the core; their mouths stick out in front
    for name, yc in (('pipe_l', 6.6), ('pipe_m', 0), ('pipe_r', -6.6)):
        with m.group(name):
            m.cyl('x', (yc, ZC), 3.3, (0, 34), 'reedlt')
            m.cyl('x', (yc, ZC), 2.0, (0, 2), 'black', shade=0)             # bore
            m.cyl('x', (yc, ZC), 3.6, (7, 7), 'reedlt', shade=1)            # nodes
            m.cyl('x', (yc, ZC), 3.6, (19, 19), 'reedlt', shade=1)
            m.line((3, yc, ZC - 3.4), (17, yc, ZC - 3.4), 0.6, 'bamboo', shade=6)
    # ---- lashings follow the bundle's outline
    def wrap(x0, slant, thick, mat, grow=2.6, shade=None):
        a, b = A + grow, B + grow
        for i in range(360):
            t = i * math.pi / 180
            y, z = a * math.cos(t), b * math.sin(t)
            x = x0 + slant * y
            m.box((x, x + thick - 1), (y, y), (ZC + z, ZC + z), mat, shade=shade)
            m.box((x, x + thick - 1), (y * 0.96, y * 0.96), (ZC + z * 0.94, ZC + z * 0.94), mat, shade=shade)
    wrap(54, 0.3, 3, 'rope')
    wrap(61, 0.3, 3, 'rope')
    for x0 in (54, 61):                                                    # the rope's twist
        for i in range(0, 360, 20):
            t = i * math.pi / 180
            y, z = (A + 2.6) * math.cos(t), (B + 2.6) * math.sin(t)
            x = int(round(x0 + 0.3 * y)) + 1
            m.paint((x, x), (y - 1, y + 1), (ZC + z - 1, ZC + z + 1), 'rope', shade=1, only='rope')
    m.ellipsoid((58, 3, ZC - B - 3.4), (3.4, 2.8, 2.0), 'rope')            # the knot
    m.line((58, 3, ZC - B - 3.4), (67, 8, ZC - B - 2.6), 1.0, 'rope')      # its loose end
    wrap(22, -0.15, 1, 'cord', grow=2.3)                                   # thin cord loops forward
    wrap(29, 0.12, 1, 'cord', grow=2.3)
    wrap(40, -0.08, 1, 'cord', grow=2.3, shade=2)
    # ---- handle: a bamboo stub lashed under the rear
    z0 = int(ZC + B + 2)
    for z in range(z0, z0 + 14):
        dx = int(round((z - z0) * 0.25))
        m.cyl('z', (75 + dx, 0), 2.6, (z, z), 'reedlt')
    m.cyl('z', (77, 0), 2.9, (z0 + 6, z0 + 6), 'reedlt', shade=1)
    m.box((72, 80), (-3, 3), (z0, z0 + 1), 'rope')
    m.box((70, 71), (0, 0), (z0 + 1, z0 + 4), 'reed', shade=2)             # the peg under the index finger

    kick = lambda c0: {c0: dict(move=(3, 0, 0)), c0 + 1: dict(move=(1, 0, 0)), c0 + 2: {}}
    m.animate('pipe_l', kick(3))
    m.animate('pipe_m', kick(6))
    m.animate('pipe_r', kick(9))
    m.mark('grip', x=(73, 82), y=(-2, 2), z=(z0 + 2, z0 + 13))
    m.mark('trigger', x=(70, 71), z=(z0 + 1, z0 + 4))
    m.mark('muzzle', x=(0, 3), y=(-3, 3), z=(-2, 4))
    m.mark('support', x=(36, 50), y=(-8, 8), z=(z0 - 3, z0 - 1))
    m.option(flash_colours=((235, 245, 255), (120, 170, 235)))
