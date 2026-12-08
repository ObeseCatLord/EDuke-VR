"""Duke's RPG (weapon 4; HUD 2544 idle, 2545 / 2546 fire; pickup 23).

A fat steel launch tube with riveted flange rings and two pale bands, a rocket's nose in the muzzle, a thinner
tube slung underneath, a sight box on top, the exhaust cone at the rear; the trigger grip slants down behind
the tube and a side handle sticks out to the left half way along. Original work, procedural shapes only.

Moving parts (counters = kickback_pic): the rocket leaves on 4 and its nose is gone until 15 (reloaded); the
launcher kicks back on 4-10.
"""


def by_hand(m):
    m.material('tube', [3, 5, 8, 11, 14, 17, 20])
    c = (0, 0)
    m.cyl('x', c, 7.6, (3, 64), 'tube')
    m.cyl('x', c, 8.7, (0, 4), 'gunmetal')                                  # muzzle ring
    m.cyl('x', c, 5.8, (0, 7), None)                                       # the bore
    m.cyl('x', c, 5.8, (7, 8), 'black', shade=0)
    for x in (12, 46):                                                     # flange rings with rivets
        m.cyl('x', c, 8.8, (x, x + 2), 'gunmetal')
        for k in range(8):
            import math
            a = k * math.pi / 4 + 0.39
            m.box((x + 1, x + 1), (round(9 * math.cos(a)), round(9 * math.cos(a))),
                  (round(9 * math.sin(a)), round(9 * math.sin(a))), 'silver', shade=6)
    for x0 in (22, 34):                                                    # the pale bands
        m.paint((x0, x0 + 3), (-8, 8), (-8, 8), 'cream', only='tube')
    m.cyl('x', c, 7.6, (64, 70), 'gunmetal', r2=5.2)                       # exhaust cone
    m.cyl('x', c, 5.6, (70, 76), 'black', r2=6.8)
    m.cyl('x', c, 4.6, (72, 76), None)
    with m.group('rocket'):                                                # the rocket's nose in the muzzle
        m.cyl('x', c, 1.0, (1, 6), 'silver', r2=4.6)
        m.cyl('x', c, 4.6, (6, 7), 'red')
    # the thinner tube underneath, on two brackets
    m.cyl('x', (0, 11), 3.0, (16, 50), 'gunmetal')
    m.cyl('x', (0, 11), 3.4, (16, 17), 'tube')
    m.cyl('x', (0, 11), 3.4, (49, 50), 'tube')
    m.box((20, 22), (-2, 2), (7, 9), 'gunmetal')
    m.box((43, 45), (-2, 2), (7, 9), 'gunmetal')
    # sight box on top
    m.box((26, 40), (-2, 2), (-11, -8), 'gunmetal')
    m.box((28, 38), (-1, 1), (-12, -12), 'black')
    m.box((27, 27), (0, 0), (-13, -13), 'steel', shade=6)                  # front post
    m.box((39, 39), (-1, -1), (-13, -13), 'black', shade=4)                # rear notch
    m.box((39, 39), (1, 1), (-13, -13), 'black', shade=4)
    # side handle (off hand), left
    m.box((30, 33), (7, 9), (2, 5), 'gunmetal')
    m.cyl('y', (31.5, 3.5), 2.2, (9, 19), 'black')
    # trigger grip slanting down behind the tube
    for z in range(6, 22):
        dx = int(round((z - 6) * 0.4))
        m.box((55 + dx, 61 + dx), (-2, 2), (z, z), 'black')
        if z % 2 and z > 9:
            m.paint((56 + dx, 60 + dx), (-2, 2), (z, z), 'gunmetal', shade=2)
    m.box((52, 53), (0, 0), (8, 11), 'steel', shade=2)                     # trigger
    m.box((50, 50), (-1, 1), (8, 13), 'black')
    m.box((50, 57), (-1, 1), (13, 13), 'black')

    m.animate('rocket', {4: dict(hide=True), 15: {}})
    m.animate('all', {4: dict(move=(3, 0, 0)), 6: dict(move=(4, 0, 0)), 8: dict(move=(2, 0, 0)), 10: {}})
    m.mark('grip', x=(57, 68), y=(-2, 2), z=(9, 21))
    m.mark('trigger', x=(52, 53), z=(8, 11))
    m.mark('muzzle', x=(0, 2), y=(-6, 6), z=(-6, 6))
    m.mark('support', x=(30, 33), y=(10, 19), z=(1, 6))
    m.mark('sight_rear', x=(39, 39), z=(-13, -13))
    m.mark('sight_front', x=(27, 27), z=(-13, -13))

def traced(m):
    """Pickup 23 traced (77 x 24, Voxel Duke's size). Widths after Voxel Duke: the front tube 13-15, the main
    tube 19, the tail 11 then 7; its side handle sticks out to the left at x 28-30."""
    ok = m.trace(23, [
        dict(x=(0, 33), section='round', half=7, small=2, crest='round', crest_shift=4),
        dict(x=(34, 63), section='round', half=9.5, small=2.5, crest='round', crest_shift=4),
        dict(x=(64, 67), section='round', half=5.5, small=2.5, crest='round', crest_shift=4),
        dict(x=(68, 76), section='round', half=1.6, small=1.6),      # the strut the hand closes round: 4 cm
    ])
    if not ok:
        return False
    m.material('handle', [1, 2, 3, 4, 6, 8, 11], sprite=True)
    m.cyl('y', (29, 17), 1.4, (7, 13), 'handle')                           # the side handle (off hand)
    m.animate('all', {4: dict(move=(3, 0, 0)), 6: dict(move=(4, 0, 0)), 8: dict(move=(2, 0, 0)), 10: {}})
    m.mark('grip', x=(68, 76), y=(-1, 1), z=(12, 20))
    # The grip is the raked strut behind the tube: the fist closes round it, the tube runs on over the hand.
    m.option(grip_axis=(0.55, 0.83), hold=dict(fist=dict(r=0.02, half=0.02, top=0.03), slide_up=-0.02, palm_sink=0.0))
    m.mark('muzzle', x=(0, 2))
    m.mark('support', x=(28, 30), y=(8, 13), z=(16, 18))
    m.option(support_hold=dict(kind='bar'))      # how the off hand closes on it (solve_supports.py)
    return True


def build(m):
    """The pickup sprite traced when the build has game data; the hand-modelled shape otherwise."""
    if not traced(m):
        by_hand(m)
