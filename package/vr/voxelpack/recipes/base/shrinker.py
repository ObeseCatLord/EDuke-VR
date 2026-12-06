"""Duke's Shrinker (weapon 6; HUD 2556 / 2557 idle, 2558-2561 the crystal glowing; pickup 25).

A wide open cradle: a ribbed emitter barrel at the front, two side rails with yellow lamps, three crossbars over
a chamber that holds the green crystal, a dark control panel toward the player, a pistol grip under the rear and
a fore grip under the body. The Expander (expander.py) is this body with a red crystal and a dish. Original
work, procedural shapes only.

Moving parts (counters = kickback_pic): the shot is on 10; the crystal swells on 1-12, a small kick on 10-12.
"""


def body(m, crystal, lamp):
    m.material('crystal', crystal)
    c = (0, 1)
    m.cyl('x', c, 6.2, (0, 22), 'gunmetal')                                # emitter barrel
    for x in (1, 6, 11, 16):
        m.cyl('x', c, 7.2, (x, x + 2), 'steel')                            # its rings
    m.cyl('x', c, 4.2, (0, 4), None)
    m.cyl('x', c, 4.2, (4, 5), 'black', shade=0)
    m.box((22, 66), (-9, 9), (-3, 7), 'gunmetal')                          # cradle
    m.box((22, 66), (-8, 8), (-4, 8), 'gunmetal')
    m.box((28, 58), (-6, 6), (-5, 2), None)                                # the chamber
    m.box((28, 58), (-6, 6), (2, 3), 'black')
    for y in (-10, 10):                                                    # side rails with lamps
        m.cyl('x', (y, 0), 3.0, (20, 68), 'steel')
        m.cyl('x', (y, 0), 3.5, (20, 22), 'black')
        m.cyl('x', (y, 0), 3.5, (66, 68), 'black')
        for x in (30, 40, 50):
            m.box((x, x + 2), (y + (2 if y > 0 else -3), y + (3 if y > 0 else -2)), (-3, -2), lamp, shade=6)
            m.glow((x, x + 2), (y - 3, y + 3), (-3, -2))
    with m.group('crystal'):
        m.ellipsoid((43, 0, -1), (12, 4.6, 3.4), 'crystal')
    m.glow_material('crystal')
    for x in (33, 43, 53):                                                 # crossbars over the chamber
        m.box((x, x + 1), (-9, 9), (-6, -5), 'steel')
    m.box((60, 66), (-7, 7), (-6, -4), 'black')                            # control panel
    for y in (-5, -2, 1, 4):
        m.box((62, 63), (y, y + 1), (-7, -7), 'green' if y < 0 else 'gold', shade=6)
    m.box((66, 74), (-5, 5), (-2, 6), 'gunmetal')                          # rear block
    for z in range(7, 20):                                                 # pistol grip under the rear
        dx = int(round((z - 7) * 0.3))
        m.box((66 + dx, 72 + dx), (-2, 2), (z, z), 'black')
    m.box((63, 64), (0, 0), (8, 11), 'steel', shade=2)
    m.box((38, 48), (-3, 3), (8, 12), 'black')                             # fore grip
    for x in range(39, 48, 2):
        m.paint((x, x), (-3, 3), (9, 12), 'gunmetal', shade=2)
    m.animate('crystal', {k: dict(move=(0, 0, -1 if k % 2 else 0)) for k in range(1, 13)})
    m.animate('all', {10: dict(move=(2, 0, 0)), 11: dict(move=(1, 0, 0)), 12: {}})
    m.mark('grip', x=(67, 76), y=(-2, 2), z=(9, 19))
    m.mark('trigger', x=(63, 64), z=(8, 11))
    m.mark('muzzle', x=(0, 2), y=(-5, 5), z=(-4, 6))
    m.mark('support', x=(38, 48), y=(-3, 3), z=(9, 12))


def by_hand(m):
    body(m, [104, 110, 116, 120, 122, 124, 127], 'yellow')
    m.option(flash_colours=((230, 255, 200), (90, 220, 60)))

def traced(m, tile=25, z0=0):
    """Pickup 25 traced (99 x 30; Voxel Duke's is the same shape at 91 x 26). 26 wide along the body like Voxel
    Duke's 24, the tail 13."""
    ok = m.trace(tile, [
        dict(x=(0, 90), z=(z0, z0 + 40), section='box', half=13, chamfer=5, small=3),
        dict(x=(91, 98), z=(z0, z0 + 40), section='box', half=6.5, chamfer=3, small=3),
        dict(x=(0, 98), section='round', half=5, small=1.5),               # anything above the body (the Expander's dish)
    ])
    if not ok:
        return False
    m.animate('all', {10: dict(move=(2, 0, 0)), 11: dict(move=(1, 0, 0)), 12: {}})
    m.mark('grip', x=(71, 85), y=(-3, 3), z=(z0 + 21, z0 + 27))
    m.mark('muzzle', x=(0, 2), z=(z0, z0 + 29))
    m.mark('support', x=(41, 52), z=(z0 + 13, z0 + 18))
    m.option(grip_axis=(0.0, 1.0), flash_colours=((230, 255, 200), (90, 220, 60)))
    return True


def build(m):
    """The pickup sprite traced when the build has game data; the hand-modelled shape otherwise."""
    if not traced(m):
        by_hand(m)
