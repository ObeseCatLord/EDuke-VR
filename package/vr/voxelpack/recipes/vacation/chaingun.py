"""Life's a Beach Triple Poison Shooter (reskin of the chaingun; HUD 2536 idle, 2537-2540 the three mouths
spitting; pickup 22).

Modelled on the HANDHELD art, not the pickup (the user's rule for this weapon): a THICK, ROUND bundle of bamboo.
Three large reeds, the blowpipes, lie side by side in the core and stick out in front as the three mouths of HUD
2537; twelve smaller reeds are packed round them, each a round tube of its own with node rings and an open
round end, the gaps between them in shade; the cross-section is a full oval. A thick pale rope is wound twice
round the bundle at a slant with a knot on top and thin cord loops bind it further forward. There is no handle:
as in HUD 2536 the hand grips the bundle itself, from below at the rear. Colours: the HUD's yellows (palette
indices sampled from HUD 2536, spritecolour.py), a darker tone only between the reeds. Original work,
procedural shapes only.

Moving parts (counters = kickback_pic, shots on 3, 6, 9 as for the chaingun): each blowpipe jerks back in turn.
"""
import math

A, B = 11.0, 6.2            # the ring of small reeds: semi-axes of the oval their centres lie on (y, z)
ZC = 1.0                    # the bundle's axis height
RING = 12


def oval(n):
    """n points evenly spaced along the oval (by arc length)."""
    pts = [(A * math.cos(t), B * math.sin(t)) for t in [i * 2 * math.pi / 720 for i in range(720)]]
    acc, last = [0.0], pts[0]
    for p in pts[1:]:
        acc.append(acc[-1] + math.dist(p, last))
        last = p
    return [pts[min(range(720), key=lambda j: abs(acc[j] - acc[-1] * k / n))] for k in range(n)]


def build(m):
    m.material('reed', [145, 146, 147, 148, 149, 150, 152])     # the HUD's bamboo yellows
    m.material('gap', [97, 98, 99, 100, 144, 144, 145])         # the shade between reeds
    m.material('rope', [172, 176, 180, 183, 186, 189, 191])     # thick pale hemp
    m.material('cord', [100, 102, 104, 106, 108, 110, 112])
    # ---- the shade between the reeds: a core a little smaller than the bundle, closed at both ends
    m.cyl('x', (0, ZC), A + 0.5, (16, 82), 'gap', squash=(B + 0.5) / (A + 0.5))
    m.cyl('x', (0, ZC), A + 0.5, (82, 82), 'reed', shade=1, squash=(B + 0.5) / (A + 0.5))   # the rear end the player looks at: cut cane, in the reeds' own dark tone
    # ---- twelve small reeds round the core: round tubes, staggered ends with an open bore, node rings
    for k, (y, z) in enumerate(oval(RING)):
        a, b = 11 + (k * 5) % 6, 87 - (k * 3) % 5
        c = (y, ZC + z)
        m.cyl('x', c, 2.7, (a, b), 'reed')
        for end in (a, b):                                                 # a rounded open end: rim and bore
            m.cyl('x', c, 2.7, (end, end), 'reed', shade=5)
            m.cyl('x', c, 1.3, (end, end), 'gap', shade=0 if end == a else 4)   # the rear ends face the player: a shaded hollow, not a black hole
        for x in range(a + 5 + (k * 7) % 8, b - 3, 13):                    # bamboo nodes: a raised ring, a dark line behind it
            m.cyl('x', c, 3.0, (x, x), 'reed', shade=6)
            m.cyl('x', c, 2.7, (x + 1, x + 1), 'reed', shade=1)
    # ---- the three large blowpipes in the core; their mouths stick out in front
    for name, yc in (('pipe_l', 6.4), ('pipe_m', 0), ('pipe_r', -6.4)):
        with m.group(name):
            m.cyl('x', (yc, ZC), 3.3, (0, 86), 'reed')
            m.cyl('x', (yc, ZC), 3.3, (0, 0), 'reed', shade=6)              # the mouth's rim
            m.cyl('x', (yc, ZC), 2.0, (0, 2), 'gap', shade=0)               # its bore
            m.cyl('x', (yc, ZC), 2.0, (86, 86), 'gap', shade=4)
            for x in (7, 20):
                m.cyl('x', (yc, ZC), 3.6, (x, x), 'reed', shade=6)          # nodes
                m.cyl('x', (yc, ZC), 3.3, (x + 1, x + 1), 'reed', shade=1)
    # ---- lashings follow the bundle's outline
    def wrap(x0, slant, thick, mat, grow=3.4, shade=None):
        a, b = A + grow, B + grow
        for i in range(360):
            t = i * math.pi / 180
            y, z = a * math.cos(t), b * math.sin(t)
            x = x0 + slant * y
            m.box((x, x + thick - 1), (y, y), (ZC + z, ZC + z), mat, shade=shade)
            m.box((x, x + thick - 1), (y * 0.95, y * 0.95), (ZC + z * 0.93, ZC + z * 0.93), mat, shade=shade)
    wrap(54, 0.3, 3, 'rope')
    wrap(61, 0.3, 3, 'rope')
    for x0 in (54, 61):                                                    # the rope's twist
        for i in range(0, 360, 20):
            t = i * math.pi / 180
            y, z = (A + 3.4) * math.cos(t), (B + 3.4) * math.sin(t)
            x = int(round(x0 + 0.3 * y)) + 1
            m.paint((x, x), (y - 1, y + 1), (ZC + z - 1, ZC + z + 1), 'rope', shade=1, only='rope')
    m.ellipsoid((58, 3, ZC - B - 4.0), (3.4, 2.8, 2.0), 'rope')            # the knot
    m.line((58, 3, ZC - B - 4.0), (67, 8, ZC - B - 3.2), 1.0, 'rope')      # its loose end
    wrap(24, -0.15, 1, 'cord', grow=3.1)                                   # thin cord loops forward
    wrap(30, 0.12, 1, 'cord', grow=3.1)

    kick = lambda c0: {c0: dict(move=(3, 0, 0)), c0 + 1: dict(move=(1, 0, 0)), c0 + 2: {}}
    m.animate('pipe_l', kick(3))
    m.animate('pipe_m', kick(6))
    m.animate('pipe_r', kick(9))
    zb = int(ZC + B + 3)
    # A short cane peg under the rear, raked back a little: the HUD draws no handle, and none shows in the hand
    # (the fist closes round it), but a fist under the bundle is how the forearm can lie behind the weapon; a
    # hand laid over or under the bare bundle has to come at it from the side.
    for z in range(zb - 2, zb + 19):
        m.cyl('z', (72 + (z - zb) * 0.22, 0), 3.0, (z, z), 'gap' if z in (zb + 8, zb + 18) else 'reed')
    m.mark('grip', x=(70, 79), y=(-3, 3), z=(zb + 1, zb + 18))
    m.mark('muzzle', x=(0, 3), y=(-3, 3), z=(-2, 4))
    m.mark('support', x=(36, 48), y=(-6, 6), z=(zb - 3, zb))
    m.option(support_hold=dict(kind='cradle'))      # how the off hand closes on it (solve_supports.py)
    # 88 voxels long, 31 across: at the chaingun's own length (1.02 m) the bundle was 36 cm thick and filled the
    # view. HUD 2536 shows a bundle a little thicker than the forearm: 0.42 m long makes it 15 cm across.
    m.option(length_m=0.42, flash_colours=((235, 245, 255), (120, 170, 235)), grip_axis=(0.22, 1.0),
             hold=dict(fist=dict(r=0.015, half=0.015, top=0.05, clear=0.06)),
             hold_note='a fist round a cane peg under the bundle\'s rear; the peg is hidden in the hand')
