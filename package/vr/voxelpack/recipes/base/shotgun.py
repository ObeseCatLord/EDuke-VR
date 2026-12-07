"""Duke's shotgun (weapon 2; HUD 2613 idle, 2614 / 2615 fire, 2616-2619 pump; pickup 28).

A black pump-action riot gun without a stock: barrel under a ventilated heat shield (a row of slots along the
top), magazine tube below it, a ridged pump with an angled fore grip, a boxy grey-black receiver with a round
emblem on the left and the ejection port on the right, a pistol grip. Original work, procedural shapes only.

Moving parts (counters = kickback_pic): the shot is on 4, the muzzle rises 4-7, the pump runs back on 10-12
and forward on 14-16.
"""


def by_hand(m):
    m.material('blued', [1, 2, 3, 4, 6, 8, 11])
    # ---- barrel and magazine tube
    m.cyl('x', (0, 3), 2.1, (0, 54), 'blued')
    m.cyl('x', (0, 3), 1.1, (0, 1), 'black', shade=0)                       # bore
    m.cyl('x', (0, 8), 1.9, (5, 54), 'blued')
    m.cyl('x', (0, 8), 2.2, (5, 6), 'gunmetal')                            # tube cap
    m.box((8, 10), (-1, 1), (4, 7), 'gunmetal')                            # barrel band
    # heat shield: a half tube over the barrel with slots
    m.cyl('x', (0, 3), 3.1, (9, 50), 'blued', hollow=2.1)
    m.box((9, 50), (-4, 4), (4, 7), None)                                  # only the upper half
    m.cyl('x', (0, 3), 2.1, (9, 50), 'blued')
    m.cyl('x', (0, 8), 1.9, (9, 50), 'blued')
    for x in range(11, 49, 3):
        m.paint((x, x + 1), (-2, -2), (0, 1), 'black', shade=0)
        m.paint((x, x + 1), (2, 2), (0, 1), 'black', shade=0)
        m.paint((x, x), (0, 0), (0, 0), 'gunmetal', shade=5)               # rib highlight
    m.box((3, 4), (0, 0), (0, 0), 'steel', shade=6)                        # bead sight
    # ---- pump with its fore grip
    with m.group('pump'):
        m.cyl('x', (0, 8.5), 3.4, (22, 40), 'black')
        m.box((22, 40), (-4, 4), (3, 6), None)                             # clear of the barrel
        m.cyl('x', (0, 8), 1.9, (22, 40), 'black')
        for x in range(23, 40, 2):
            m.paint((x, x), (-4, 4), (7, 12), 'gunmetal', shade=3)         # ridges
        for z in range(12, 21):                                            # angled fore grip
            dx = int(round((z - 12) * 0.35))
            m.box((29 + dx, 34 + dx), (-2, 2), (z, z), 'black')
        m.paint((30, 37), (-2, 2), (20, 20), 'gunmetal', shade=2)
    m.cyl('x', (0, 3), 2.1, (22, 40), 'blued')                             # the barrel runs on above the pump
    # ---- receiver
    m.box((51, 70), (-3, 3), (1, 11), 'gunmetal')
    m.box((51, 70), (-2, 2), (0, 0), 'gunmetal')
    m.paint((55, 62), (-3, -3), (3, 6), 'black', shade=0)                  # ejection port (right)
    m.paint((56, 61), (-3, -3), (4, 4), 'steel', shade=3)                  # the bolt in it
    m.decal('left', (57, 4), [' ooo ', 'o.o.o', 'oo.oo', 'o.o.o', ' ooo '], {'o': ['steel', 3], '.': ['black', 1]})
    m.paint((51, 70), (-3, 3), (8, 8), 'black', shade=1)                   # frame seam
    m.box((66, 68), (-2, -2), (-1, -1), 'black', shade=4)                  # rear sight posts
    m.box((66, 68), (2, 2), (-1, -1), 'black', shade=4)
    # trigger guard, trigger, pistol grip
    m.box((60, 60), (-1, 1), (12, 16), 'black')
    m.box((60, 69), (-1, 1), (16, 16), 'black')
    m.box((65, 65), (0, 0), (12, 14), 'steel', shade=2)
    for z in range(10, 25):
        dx = int(round((z - 10) * 0.45))
        m.box((69 + dx, 76 + dx), (-2, 2), (z, z), 'black')
        if 13 <= z <= 22 and z % 2:
            m.paint((70 + dx, 75 + dx), (-2, 2), (z, z), 'gunmetal', shade=2)
    m.wedge((71, 77), (-3, 3), (1, 11), 'gunmetal', ('x', 'z', 0, 5))      # the receiver's sloped tail
    m.box((77, 78), (-2, 2), (6, 10), 'black')

    m.animate('pump', {10: dict(move=(5, 0, 0)), 11: dict(move=(10, 0, 0)), 12: dict(move=(11, 0, 0)),
                       14: dict(move=(7, 0, 0)), 16: {}})
    m.animate('all', {4: dict(rot=('y', 7, (74, 0, 16))), 5: dict(rot=('y', 9, (74, 0, 16))),
                      6: dict(rot=('y', 5, (74, 0, 16))), 7: dict(rot=('y', 2, (74, 0, 16))), 8: {}})

    m.mark('grip', x=(70, 86), y=(-2, 2), z=(12, 24))
    m.mark('trigger', x=(65, 65), z=(12, 14))
    m.mark('muzzle', x=(0, 2), z=(1, 5))
    m.mark('support', x=(24, 38), y=(-3, 3), z=(9, 14))
    m.mark('sight_rear', x=(66, 68), z=(-1, -1))
    m.mark('sight_front', x=(3, 4), z=(0, 0))
    m.mark('casing', x=(55, 62), y=(-3, -3), z=(3, 6))             # the ejection port (right side of the receiver)

def traced(m):
    """Pickup 28 traced (88 x 25; the sprite shows the right side, muzzle to the right: flipped). Voxel Duke's
    shotgun is 4 wide at the barrel and stock end and 6 at the pump."""
    ok = m.trace(28, [
        dict(x=(22, 41), z=(9, 22), section='box', half=3, chamfer=1, group='pump'),   # pump and its fore grip
        dict(x=(0, 50), section='round', half=2.2, small=1.5),                         # barrel under its rib, magazine tube
        dict(x=(51, 87), section='box', half=2.5, chamfer=1, small=2),                 # receiver, guard, pistol grip
    ], flip=True)
    if not ok:
        return False
    m.animate('pump', {10: dict(move=(5, 0, 0)), 11: dict(move=(9, 0, 0)), 12: dict(move=(10, 0, 0)),
                       14: dict(move=(6, 0, 0)), 16: {}})
    m.animate('all', {4: dict(rot=('y', 7, (80, 0, 16))), 5: dict(rot=('y', 9, (80, 0, 16))),
                      6: dict(rot=('y', 5, (80, 0, 16))), 7: dict(rot=('y', 2, (80, 0, 16))), 8: {}})
    m.mark('grip', x=(76, 86), y=(-2, 2), z=(13, 23))
    m.option(hold=dict(fist={}))           # a closed fist round the pistol grip
    m.mark('trigger', x=(70, 72), z=(11, 13))
    m.mark('muzzle', x=(0, 2), z=(0, 4))
    m.mark('support', x=(28, 37), z=(10, 20))
    m.option(support_hold=dict(kind='cradle'))      # how the off hand closes on it (solve_supports.py)
    # Real sights, cut out of the sprite's own top row so the outline stays the sprite's: the bead at the muzzle
    # (the top row narrowed to its centre line), a notch in the receiver's top, and the rib between them grooved
    # along its centre so the bead shows through the notch. Zeroed at 15 m.
    m.iron_sights(front=dict(x=(0, 1), top=0), rear=dict(x=(64, 67), top=0), depth=1, channel=True, zero_m=15)
    m.mark('casing', x=(54, 60), y=(-3, -2), z=(3, 6))             # the ejection port: right side of the receiver
    m.option(grip_axis=(0.35, 1.0))        # the grip box is square: without this the solver tips the gun up out of the hand
    return True


def build(m):
    """The pickup sprite traced when the build has game data; the hand-modelled shape otherwise."""
    if not traced(m):
        by_hand(m)
