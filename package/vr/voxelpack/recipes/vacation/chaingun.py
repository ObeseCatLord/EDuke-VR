"""Life's a Beach Triple Poison Shooter (reskin of the chaingun; HUD 2536 idle, 2537-2540 the three mouths
spitting; pickup 22).

Modelled on the HANDHELD art, not the pickup (the user's rule for this weapon): a THICK, ROUND bundle of bamboo.
Three large reeds, the blowpipes, lie side by side in the core and stick out in front as the three mouths of HUD
2537; twelve smaller reeds are packed round them, each a round tube of its own with node rings and an open
round end, the gaps between them in shade; the cross-section is a full oval. A thick pale rope is wound twice
round the bundle at a slant with a knot on top and thin cord loops bind it further forward. Held as the chaingun
it reskins, at the chaingun's size: the trigger hand on a cane grip rising from the top of the rear (as the
chaingun's rear grip and HUD 2536's hand on top), the off hand on a cane side handle out of the left. Colours: the HUD's dark bamboo browns (palette indices sampled from HUD 2536,
spritecolour.py), a darker tone between the reeds. Original work, procedural shapes only.

Moving parts (counters = kickback_pic, shots on 3, 6, 9 as for the chaingun): each blowpipe jerks back in turn.
"""
import math

A, B = 9.0, 6.2             # the ring of small reeds: semi-axes of the oval their centres lie on (y, z); 9 (was 11)
                            # brings the bundle to the base chaingun's girth (26 x 19 voxels without the handles)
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
    # Ramps sampled from HUD 2536 (spritecolour.py tile=2536 addon=vacation): the handheld art's dark bamboo browns
    # and olive-yellows (its reeds: mostly 192-194 and 144-146, mean brightness about 57), not the pickup's lighter yellows
    m.material('reed', [99, 192, 192, 193, 194, 144, 145])     # median 43 like the HUD bundle's 46: lit faces take the light end
    m.material('gap', [97, 162, 163, 99, 167, 192, 193])         # the shade between reeds
    m.material('rope', [99, 167, 172, 176, 180, 183, 186])     # hemp: HUD 2536's rope is mostly mid browns with pale highlights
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
    for name, yc in (('pipe_l', 5.6), ('pipe_m', 0), ('pipe_r', -5.6)):
        with m.group(name):
            m.cyl('x', (yc, ZC), 3.0, (0, 86), 'reed')
            m.cyl('x', (yc, ZC), 3.0, (0, 0), 'reed', shade=6)              # the mouth's rim
            m.cyl('x', (yc, ZC), 2.0, (0, 2), 'gap', shade=0)               # its bore
            m.cyl('x', (yc, ZC), 2.0, (86, 86), 'gap', shade=4)
            for x in (7, 20):
                m.cyl('x', (yc, ZC), 3.3, (x, x), 'reed', shade=6)          # nodes
                m.cyl('x', (yc, ZC), 3.0, (x + 1, x + 1), 'reed', shade=1)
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
    zt = int(ZC - B - 2)        # just inside the bundle's top
    # The rear grip, as the chaingun's: a cane handle rising from the top of the bundle's rear, its top a little
    # forward (the base chaingun's grip axis), so the fist holds it on top of the bundle as HUD 2536 shows the hand
    # (on top at the rear) and the bundle hangs below the hand, out of the face. 12 voxels (14 cm), 4 cm thick.
    for z in range(zt - 12, zt + 3):
        m.cyl('z', (78 - (zt - z) * 0.35, 0), 1.8, (z, z), 'gap' if z in (zt - 12, zt - 6) else 'reed')
    m.cyl('z', (78 - 12 * 0.35, 0), 2.1, (zt - 12, zt - 12), 'reed', shade=5)      # the cut cane end on top
    m.mark('grip', x=(73, 79), y=(-2, 2), z=(zt - 11, zt - 1))
    # The off hand's side handle, out of the bundle's left like the chaingun's (a cane with a node and a cut end)
    for y in range(int(A + 2), int(A + 13)):
        m.cyl('y', (40, ZC), 1.7, (y, y), 'gap' if y in (int(A + 7), int(A + 12)) else 'reed')
    m.mark('muzzle', x=(0, 3), y=(-3, 3), z=(-2, 4))
    m.mark('support', x=(38, 42), y=(int(A + 5), int(A + 11)), z=(ZC - 1, ZC + 1))
    m.option(support_hold=dict(kind='bar'))      # how the off hand closes on it (solve_supports.py)
    # The chaingun's scale (the user's review of 2026-12-07: the reskin of the chaingun is about its size; the
    # earlier "too big" came from a hold that put the bundle in front of the face, not from its size): 88 voxels,
    # 1.02 m as the chaingun, a bundle about the chaingun's girth with its two handles.
    m.option(flash_colours=((235, 245, 255), (120, 170, 235)), grip_axis=(0.35, 1.0),
             hold=dict(fist=dict(r=0.019, half=0.019, clear=0.06)),
             hold_note='a fist round the cane grip rising from the bundle\'s rear (as the chaingun\'s rear grip); the off hand on the left side handle')
