"""Duke's Freezethrower (weapon 9; HUD 2548 idle, 2550 the other view; pickup 24).

A yellow moulded hull with black hazard stripes over a dark machinery bay, a big grey ribbed drum at the front
with the nozzle in its middle, an orange warning dome on a steel collar behind the drum, a side handle on the
left for the off hand, hoses, and a black trigger block at the rear. Original work, procedural shapes only.

Moving parts (counters = kickback_pic; the weapon loops 1-5 while fire is held): the front drum turns.
"""


def build(m):
    m.material('hull', [144, 146, 149, 152, 155, 157, 159])
    m.material('dome', [196, 198, 200, 202, 208, 212, 216])
    c = (0, 2)
    with m.group('drum'):
        m.cyl('x', c, 9.4, (3, 12), 'gunmetal')
        m.cyl('x', c, 8.4, (1, 3), 'steel')
        import math
        for k in range(10):                                                # radial ribs on the face and rim
            a = k * math.pi / 5
            m.line((1, 2.2 * math.cos(a), 2 + 2.2 * math.sin(a)), (1, 8 * math.cos(a), 2 + 8 * math.sin(a)), 0.6, 'black')
            m.line((4, 9.6 * math.cos(a), 2 + 9.6 * math.sin(a)), (11, 9.6 * math.cos(a), 2 + 9.6 * math.sin(a)), 0.7, 'steel')
        m.cyl('x', c, 3.0, (0, 2), 'silver')
    m.cyl('x', c, 2.4, (-4, 0), 'steel')                                   # nozzle
    m.cyl('x', c, 1.3, (-4, -3), 'black', shade=0)
    # hull
    m.box((12, 60), (-9, 9), (-3, 10), 'hull')
    m.cyl('x', (0, -3), 9.2, (12, 60), 'hull', squash=0.55)
    m.box((30, 52), (-6, 6), (-9, -2), None)                               # the machinery bay
    m.box((30, 52), (-6, 6), (-2, -1), 'black')
    m.box((34, 40), (-4, 1), (-5, -3), 'gunmetal')
    m.box((43, 49), (-1, 5), (-6, -3), 'steel')
    m.cyl('y', (38, -4), 1.6, (-6, 6), 'gunmetal')
    m.stripes((24, 29), (-9, 9), (-9, -5), ['black', 'hull'], width=2)     # hazard bands either side of the bay
    m.stripes((53, 58), (-9, 9), (-9, -5), ['black', 'hull'], width=2)
    m.paint((12, 60), (-9, 9), (6, 6), 'black', shade=2)                   # belt line
    for x in range(34, 50, 4):
        m.paint((x, x + 1), (-9, 9), (1, 4), 'black', shade=1)             # side vents
    m.box((12, 60), (-7, 7), (11, 11), 'gunmetal')
    # the orange warning dome on its collar
    m.cyl('z', (19, 0), 4.2, (-9, -7), 'steel')
    m.ellipsoid((19, 0, -10), (3.6, 3.6, 3.4), 'dome')
    m.glow_material('dome')
    # side handle (left) and a hose
    m.box((24, 28), (9, 11), (0, 4), 'gunmetal')
    m.cyl('y', (26, 2), 2.3, (11, 20), 'black')
    m.cyl('y', (26, 2), 2.8, (20, 21), 'hull')
    m.coil('x', (-10, 8), 1.4, (14, 30), 'black', wire=0.9, pitch=3.0)
    # rear trigger block
    m.box((60, 64), (-6, 6), (-2, 9), 'gunmetal')
    m.box((64, 70), (-4, 4), (2, 12), 'black')
    for z in range(4, 12, 2):
        m.paint((64, 70), (-4, 4), (z, z), 'gunmetal', shade=2)
    m.box((62, 63), (0, 0), (10, 13), 'steel', shade=2)

    import math
    m.animate('drum', {k: dict(rot=('x', 36 * k, (0, 0, 2))) for k in range(1, 6)})
    m.mark('grip', x=(64, 70), y=(-4, 4), z=(3, 12))
    m.mark('muzzle', x=(-4, -2), y=(-3, 3), z=(-1, 5))
    m.mark('support', x=(24, 28), y=(12, 20), z=(0, 4))
    m.option(flash_colours=((235, 250, 255), (120, 190, 255)))
