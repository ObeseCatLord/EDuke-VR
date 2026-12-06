"""Duke's chaingun, the Ripper (weapon 3; pickup 22; HUD 2536 idle, 2537-2540 the barrels firing).

Shape after the pickup sprite and Voxel Duke's model of it (looked at, nothing copied): three thin barrels side
by side in a slotted cradle; a chamfered front block with a round boss on its left and a small lug on top; a
short neck; a larger receiver with ribs along the top and vent slots in its flanks, tapering to a ribbed neck;
and the REAR GRIP, a thick ribbed tube that curves up behind the gun, with the red TRIGGER at the front of its
top. A side handle sticks out to the left of the front block for the off hand. Original work, procedural shapes
only. Colours: palette indices sampled from pickup 22 (spritecolour.py).

One model at two densities: the regular one (88 voxels long, 11.6 mm voxels) and, with EDUKE32_VOXEL_HD=1, an
"HD" one at twice the linear resolution with the detail that allows (round barrels with bores and a slotted
cradle, bolts, seams, finer ribbing, a knurled handle, a shaped trigger). Shapes are generated at the density,
never upsampled.

Hold: the trigger hand takes the rear grip (index finger on the red trigger), the off hand the side handle.
Moving parts (counters = kickback_pic; the three shots of a burst are on 3-4, 6-7 and 9-10): the barrels kick
back in turn.
"""
import os

S = 2 if os.environ.get('EDUKE32_VOXEL_HD') else 1


def R(a, b):
    """Regular-density inclusive range -> this density."""
    return (a * S, b * S + S - 1)


def C(v):
    """Regular-density centre coordinate -> this density (centres between voxels stay between voxels)."""
    return v * S + (S - 1) * 0.5


def by_hand(m):
    """The model without game data to trace: shapes fitted by hand to the pickup's outline."""
    hd = S == 2
    m.material('barrel', [2, 3, 4, 7, 7, 9, 13], sprite=True)             # pickup 22: barrels
    m.material('block', [2, 3, 4, 6, 7, 9, 14], sprite=True)              # pickup 22: front block
    m.material('recv', [2, 3, 4, 4, 5, 7, 9], sprite=True)                # pickup 22: receiver
    m.material('grip', [2, 3, 4, 5, 7, 9, 12], sprite=True)               # pickup 22: the ribbed rear grip
    m.material('trig', [128, 131, 133, 133, 136, 136, 138], sprite=True)  # pickup 22: the red trigger
    m.material('dark', [0, 1, 1, 2, 2, 3, 4], sprite=True)                # slots, bores, the belly
    ZC = 14                                                  # the barrels' row in the pickup (rows 12-16)
    # ---- three thin barrels side by side, on a rail
    for name, yc in (('barrel_l', 4), ('barrel_m', 0), ('barrel_r', -4)):
        with m.group(name):
            m.cyl('x', (C(yc), C(ZC)), 2.3 * S, R(0, 19), 'barrel')
            m.cyl('x', (C(yc), C(ZC)), 1.0 * S, R(0, 0), 'dark', shade=0)
            for x in (3, 7, 11, 15):                                       # the dark rings of the pickup's barrel
                m.cyl('x', (C(yc), C(ZC)), 2.3 * S, R(x, x), 'barrel', shade=1)
            if hd:
                m.cyl('x', (C(yc), C(ZC)), 5.2, (2, 4), 'block')            # muzzle ring
                m.cyl('x', (C(yc), C(ZC)), 2.4, (0, 2), 'dark', shade=0)    # a real bore
    m.box(R(6, 18), R(-6, 6), R(17, 17), 'block')                          # the rail under them
    # ---- front block: chamfered, a lug on top, a round boss on its left
    m.box(R(19, 42), R(-7, 7), R(10, 20), 'block')
    m.box(R(21, 42), R(-7, 7), R(9, 20), 'block')
    m.box(R(22, 36), R(-6, 6), R(8, 21), 'block')
    m.box(R(28, 32), R(-2, 2), R(6, 7), 'block')                           # lug
    m.cyl('y', (C(31), C(15)), 2.8 * S, R(7, 8), 'barrel')                 # the boss
    m.cyl('y', (C(31), C(15)), 1.3 * S, R(8, 8), 'dark', shade=1)
    m.paint(R(27, 35), R(-7, 7), R(13, 20), 'dark', shade=2, only='block')  # the block's dark lower half
    m.paint(R(19, 19), R(-7, 7), R(10, 20), 'dark', shade=2)
    if hd:
        for x, z in ((42, 20), (42, 38), (80, 20), (80, 38)):
            for y in (-15, 15):
                m.box((x, x + 1), (y, y), (z, z + 1), 'barrel', shade=6)    # corner bolts
        m.cyl('y', (C(31), C(15)), 6.6, (16, 17), 'block', hollow=5.0)     # boss ring
    # ---- side handle for the off hand, out of the block's left
    m.cyl('y', (C(31), C(15)), 1.3 * S, R(8, 22), 'grip')
    m.cyl('y', (C(31), C(15)), 2.0 * S, R(22, 23), 'block')
    if hd:
        for y in range(20, 44, 3):
            m.cyl('y', (C(31), C(15)), 3.1, (y, y), 'recv', hollow=2.4, shade=2)
    # ---- the receiver: ribs along the top, vent slots in the flanks, a belly, tapering to the rear
    m.box(R(43, 62), R(-8, 8), R(9, 20), 'recv')
    m.box(R(44, 61), R(-7, 7), R(8, 21), 'recv')
    m.box(R(43, 61), R(-6, 6), R(22, 23), 'dark')                          # belly
    for x in range(48, 61, 3):                                             # ribs along the top
        m.box(R(x, x + 1), R(-5, 5), R(6, 7), 'recv')
    m.box(R(48, 60), R(-2, 2), R(7, 7), 'recv')
    for x in range(52, 60, 2):                                             # vent slots, both flanks
        m.paint(R(x, x), R(-8, 8), R(14, 19), 'dark', shade=0)
    for i, x in enumerate(range(63, 70)):                                  # the taper behind it
        m.box(R(x, x), R(-7 + i // 2, 7 - i // 2), R(9 + (i + 1) // 2, 21 - i // 3), 'recv')
    m.paint(R(63, 65), R(-7, 7), R(11, 14), 'barrel', shade=6)             # the bright facet
    if hd:
        m.paint((86, 123), (-17, 17), (30, 30), 'dark', shade=1)           # seam
        for x, y in ((88, -14), (88, 14), (122, -14), (122, 14)):
            m.box((x, x + 1), (y, y + 1), (16, 16), 'barrel', shade=6)      # top bolts
        for x in range(105, 120, 4):
            m.paint((x + 1, x + 1), (-17, 17), (28, 39), 'recv', shade=6)   # slot highlights
    # ---- ribbed neck and the REAR GRIP curving up behind the gun
    pts = [(68, 0, 16.5), (80, 0, 16.5), (84, 0, 15.5), (85, 0, 12), (83.5, 0, 8), (81, 0, 4), (80, 0, 1.2)]
    for a, b in zip(pts[:-1], pts[1:]):
        m.line([C(v) for v in a], [C(v) for v in b], 3.1 * S, 'grip')
    for x in range(70, 81, 3):                                             # the neck's ribs
        m.cyl('x', (C(0), C(16.5)), 3.9 * S, R(x, x), 'grip', shade=5)
        m.cyl('x', (C(0), C(16.5)), 3.4 * S, R(x + 1, x + 1), 'grip', shade=1)
    if hd:
        for k, (x, z) in enumerate(((169, 22), (167, 16), (164, 10), (161, 5))):
            m.ellipsoid((x, 0.5, z), (6.6, 7.0, 1.2), 'grip', shade=1)     # grooves round the grip
    # the trigger: red, on the front of the grip's top, under the index finger
    m.box(R(74, 77), R(-1, 1), R(3, 5), 'trig')
    m.box(R(75, 77), R(-1, 1), R(2, 2), 'trig')
    if hd:
        m.box((148, 149), (-1, 2), (5, 8), 'trig', shade=6)
    m.glow_material('trig')



def traced(m):
    """Pickup 22 traced (88 x 24 pixels = voxels): the side view is the sprite; depth per part after Voxel Duke's
    model and the HUD frames."""
    hd = S == 2
    ok = m.trace(22, [
        dict(x=(0, 18), z=(11, 17), section='round', y=(4, 0, -4), group=('barrel_l', 'barrel_m', 'barrel_r')),  # three thin barrels
        dict(x=(19, 36), section='box', half=6.5, chamfer=2),        # front block
        dict(x=(37, 43), section='box', half=4, chamfer=1),          # the neck between block and receiver
        dict(x=(44, 62), section='box', half=8, chamfer=3),          # receiver
        dict(x=(63, 66), section='box', half=6, chamfer=3),          # its taper to the rear
        dict(x=(67, 69), section='box', half=4.5, chamfer=2),
        dict(x=(70, 87), section='round', half=3.3),                 # ribbed neck and the rear grip (with the red trigger)
    ], scale=S)
    if not ok:
        return False
    m.material('grip', [2, 3, 4, 5, 7, 9, 12], sprite=True)        # pickup 22: grip greys, for the parts the sprite cannot show
    m.material('block', [2, 3, 4, 6, 7, 9, 14], sprite=True)
    m.material('recv', [2, 3, 4, 4, 5, 7, 9], sprite=True)
    m.material('dark', [0, 1, 1, 2, 2, 3, 4], sprite=True)
    # what the side view cannot show: the off hand's side handle out of the block's left (Voxel Duke, HUD 2536)
    m.cyl('y', (C(31), C(15)), 1.3 * S, R(7, 22), 'grip')
    m.cyl('y', (C(31), C(15)), 2.0 * S, R(22, 23), 'block')
    for name, yc in (('barrel_l', 4), ('barrel_m', 0), ('barrel_r', -4)):          # bores, seen from the front
        with m.group(name):
            m.cyl('x', (C(yc), C(14)), 1.0 * S, R(0, 0), 'dark', shade=0)
    top_and_underside(m)
    if hd:                                                         # HD: detail on the faces the sprite does not show
        for y in range(20, 44, 3):
            m.cyl('y', (C(31), C(15)), 3.1, (y, y), 'recv', hollow=2.4, shade=2)       # knurled handle
        for x in range(98, 122, 6):                                # ribs across the receiver's top
            m.box((x, x + 2), (-11, 11), (11, 11), 'recv', shade=5)
        for x, y in ((90, -13), (90, 13), (128, -13), (128, 13)):
            m.box((x, x + 1), (y, y + 1), (15, 15), 'block', shade=6)                  # top bolts
        m.box((46, 80), (-1, 0), (15, 16), 'dark', shade=1)        # seam along the block's top
        for name, yc in (('barrel_l', 4), ('barrel_m', 0), ('barrel_r', -4)):
            with m.group(name):
                m.cyl('x', (C(yc), C(14)), 2.2, (0, 2), 'dark', shade=0)               # deeper bores
    return True


def top_and_underside(m):
    """The faces the side sprite cannot show, after Voxel Duke's top and underside and the HUD frames, in the
    pickup's greys (fixed ramp steps): the gaps between the barrels, a recessed square plate on the front block,
    ribs along the receiver's top, the dark belly with its seams and the slotted rail under the barrels."""
    L = {'d': ['dark', 1], 'D': ['dark', 3], 'm': ['recv', 4], 'l': ['block', 5], 'h': ['block', 6]}
    k = S

    def grid(rows):                                # the pattern at this density
        return [''.join(ch * k for ch in r) for r in rows for _ in range(k)]
    # top: gaps between the three barrels, broken by the bands
    m.decal('top', (1 * k, -3 * k), grid(['.dddd.ddddd.ddddd.', '..................', '..................',
                                          '..................', '.dddd.ddddd.ddddd.', '..................']), L)
    # top of the front block: a raised frame round a recessed square plate with a centre stud
    m.decal('top', (22 * k, -5 * k), grid(['.llllllllllll.', 'l............l', 'l..dddddddd..l', 'l..dmmmmmmd..l',
                                           'l..dmmhhmmd..l', 'l..dmmhhmmd..l', 'l..dmmmmmmd..l', 'l..dddddddd..l',
                                           'l............l', '.llllllllllll.']), L)
    # top of the receiver: four ribs along it, a dark groove between each
    m.decal('top', (45 * k, -6 * k), grid(['hhhhhhhhhhhhhhhhh', 'ddddddddddddddddd', '.................', 'hhhhhhhhhhhhhhhhh',
                                           'ddddddddddddddddd', '.................', '.................', 'ddddddddddddddddd',
                                           'hhhhhhhhhhhhhhhhh', '.................', 'ddddddddddddddddd', 'hhhhhhhhhhhhhhhhh']), L)
    # underside: the belly plate with a centre seam, cross seams and four bolts; slots in the barrel rail
    m.decal('under', (44 * k, -6 * k), grid(['D...............D', '.................', '....d.......d....', '....d.......d....',
                                             '....d.......d....', '....d.......d....', 'ddddddddddddddddd', '....d.......d....',
                                             '....d.......d....', '....d.......d....', '....d.......d....', '.................',
                                             'D...............D']), L)
    m.decal('under', (21 * k, -5 * k), grid(['..............', '.llllllllllll.', '.l..........l.', '.l..dddddd..l.', '.l..dddddd..l.',
                                             '.l..dddddd..l.', '.l..dddddd..l.', '.l..........l.', '.llllllllllll.', '..............']), L)
    m.decal('under', (2 * k, -5 * k), grid(['................', '.dd.dd.dd.dd.dd.', '................', '................', '................',
                                            '.dd.dd.dd.dd.dd.', '................', '................', '................',
                                            '.dd.dd.dd.dd.dd.', '................']), L)


def build(m):
    if not traced(m):
        by_hand(m)
    kick = lambda c0: {c0: dict(move=(2 * S, 0, 0)), c0 + 1: dict(move=(1 * S, 0, 0)), c0 + 2: {}}
    m.animate('barrel_l', kick(3))
    m.animate('barrel_m', kick(6))
    m.animate('barrel_r', kick(9))

    m.mark('grip', x=R(78, 88), y=R(-3, 3), z=R(0, 12))                    # the upright part of the rear grip
    m.mark('trigger', x=R(74, 77), z=R(2, 5))
    m.mark('muzzle', x=R(0, 2), y=R(-6, 6), z=R(12, 16))
    m.mark('support', x=R(30, 32), y=R(10, 21), z=R(14, 16))
    m.option(grip_axis=(0.35, 1.0))
