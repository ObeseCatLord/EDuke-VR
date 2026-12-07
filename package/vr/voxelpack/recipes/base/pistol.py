"""Duke's pistol (weapon 1; HUD 2524-2526 idle / fire, 2528-2531 reload; pickup 21).

The HUD art shows the gun from behind and above: a blocky dark gunmetal slide with bevelled top edges, a band
of vertical grip serrations at the rear, an ejection port on the right, low sights, a frame with a square dust
cover under the barrel, and a black grip with the magazine in it. Original work, procedural shapes only.

Moving parts (counters = kickback_pic, see v6-original/metadata/animation_mapping.json):
  slide  back on 1-2 (the shot is on 2), forward by 4; locked back through the reload (6-21), released on 22
  mag    drops out on 6-10, a new one goes in on 14-19
  all    the muzzle rises a little on 2-3
"""


def by_hand(m):
    # ---- frame (body): rails, dust cover, trigger guard, grip
    m.box((4, 44), (-3, 3), (8, 10), 'black')
    m.box((4, 13), (-3, 3), (11, 12), 'black')                      # the square dust cover under the barrel
    m.paint((5, 12), (-3, 3), (11, 11), 'black', shade=1)           # accessory groove
    m.box((14, 14), (-2, 2), (11, 17), 'black')                     # trigger guard: front bow
    m.box((14, 27), (-2, 2), (17, 17), 'black')                     # its floor
    m.box((22, 23), (0, 0), (11, 14), 'steel', shade=2)             # trigger blade
    for z in range(11, 27):                                         # raked grip, 5 wide core + side panels
        dx = int(round((z - 11) * 0.28))
        m.box((27 + dx, 40 + dx), (-2, 2), (z, z), 'black')
        if 13 <= z <= 24:
            m.box((29 + dx, 39 + dx), (-3, 3), (z, z), 'rubber')
            if z % 2 == 0:
                m.paint((30 + dx, 38 + dx), (-3, 3), (z, z), 'gunmetal', shade=1)      # chequering rows
    m.box((41, 44), (-2, 2), (11, 13), 'black')                     # beavertail
    m.box((45, 45), (-1, 1), (5, 8), 'steel', shade=2)              # hammer
    # ---- magazine: the core of the grip, with its base plate
    with m.group('mag'):
        for z in range(12, 28):
            dx = int(round((z - 11) * 0.28))
            m.box((30 + dx, 37 + dx), (-1, 1), (z, z), 'steel', shade=2 if z < 26 else None)
        m.box((33, 43), (-2, 2), (27, 28), 'gunmetal')              # base plate
    # ---- slide
    with m.group('slide'):
        m.box((0, 44), (-3, 3), (1, 7), 'gunmetal')
        m.box((0, 44), (-2, 2), (0, 0), 'gunmetal')                 # bevelled top
        for x in range(33, 43, 2):                                  # rear serrations, both sides
            m.paint((x, x), (-3, 3), (2, 6), 'black', shade=1)
        m.paint((16, 23), (-3, -1), (0, 2), 'black', shade=0)       # ejection port (right side)
        m.paint((17, 22), (-2, -2), (1, 1), 'gold', shade=3)        # the chambered round
        m.box((1, 2), (0, 0), (-1, -1), 'steel', shade=5)           # front sight
        m.box((41, 43), (-2, -2), (-1, -1), 'black', shade=4)       # rear sight: two posts, notch between
        m.box((41, 43), (2, 2), (-1, -1), 'black', shade=4)
        m.paint((44, 44), (-2, 2), (1, 6), 'black', shade=2)        # rear face plate
        m.box((0, 0), (-1, 1), (3, 5), None)                        # opening for the barrel
    m.cyl('x', (0, 4), 1.6, (0, 13), 'steel', hollow=0.6)           # barrel (stays when the slide runs back)
    m.box((1, 12), (-1, 1), (6, 7), 'steel', shade=2)               # recoil spring guide under it

    m.animate('slide', {1: dict(move=(4, 0, 0)), 2: dict(move=(6, 0, 0)), 3: dict(move=(3, 0, 0)), 4: {},
                        6: dict(move=(6, 0, 0)), 22: dict(move=(2, 0, 0)), 24: {}})
    m.animate('mag', {6: dict(move=(1, 0, 5)), 8: dict(move=(3, 0, 12)), 10: dict(hide=True),
                      14: dict(move=(3, 0, 12)), 17: dict(move=(1, 0, 5)), 19: {}})
    m.animate('all', {2: dict(rot=('y', 5, (36, 0, 18))), 3: dict(rot=('y', 2, (36, 0, 18))), 4: {}})

    m.mark('grip', x=(29, 45), y=(-3, 3), z=(13, 25))
    m.mark('trigger', x=(22, 23), z=(11, 14))
    m.mark('muzzle', x=(0, 2), z=(2, 6))
    m.mark('sight_rear', x=(41, 43), z=(-1, -1))
    m.mark('sight_front', x=(1, 2), z=(-1, -1))
    m.mark('casing', x=(17, 22), y=(-3, -3), z=(0, 2))             # the ejection port (right side of the slide)

def traced(m):
    """Pickup 21 traced (36 x 20; the sprite is drawn tilted, muzzle low: `pitch_deg` levels the bore in the
    hand). Voxel Duke's pistol is 6 wide; the grip is a little narrower than the slide."""
    top = lambda x: 4.6 - x * 0.125                      # the slide's top edge in the sprite
    ok = m.trace(21, [
        dict(x=(0, 35), z=(0, 9), section='box', half=3, chamfer=1, group='slide',
             mask=lambda x, z: z <= top(x) + 3.6),       # the slide: the upper band, parallel to the top edge
        dict(x=(0, 35), z=(0, 10), section='box', half=3, chamfer=0),      # frame under it
        dict(x=(18, 26), z=(10, 13), section='box', half=1),              # trigger guard and trigger
        dict(x=(24, 35), z=(10, 19), section='box', half=2.5, chamfer=1),  # grip
    ])
    if not ok:
        return False
    # the magazine: the core of the grip, a moving part of its own (it shows only when it drops out on a reload)
    m.assign('mag', (27, 33), (-1, 1), (11, 19))
    m.animate('mag', {6: dict(move=(1, 0, 4)), 8: dict(move=(2, 0, 9)), 10: dict(hide=True),
                      14: dict(move=(2, 0, 9)), 17: dict(move=(1, 0, 4)), 19: {}})
    m.animate('slide', {1: dict(move=(3, 0, 0)), 2: dict(move=(5, 0, 0)), 3: dict(move=(2, 0, 0)), 4: {},
                        6: dict(move=(5, 0, 0)), 22: dict(move=(2, 0, 0)), 24: {}})
    m.animate('all', {2: dict(rot=('y', 5, (30, 0, 14))), 3: dict(rot=('y', 2, (30, 0, 14))), 4: {}})
    m.mark('grip', x=(26, 35), y=(-2, 2), z=(11, 19))
    m.option(hold=dict(fist={}))           # a closed fist round the grip (it reads as a closed hand from every side)
    m.mark('trigger', x=(22, 24), z=(10, 12))
    m.mark('muzzle', x=(0, 1), z=(4, 8))
    # Real sights, cut out of the sprite's own top rows so the outline stays the sprite's: a thin front post (the
    # slide's first rows narrowed to their centre line) and a rear notch between two posts; the slide's top edge is
    # the sight line (the sprite is drawn tilted: PITCH levels it). They run back with the slide. Zeroed at 15 m.
    with m.group('slide'):
        m.iron_sights(front=dict(x=(1, 2), top=4), rear=dict(x=(31, 33), top=0), depth=1, channel='line', zero_m=15)
    # the top of the slide as the HUD shows it from behind (2524): the ejection port on the right, grip serrations
    m.decal('top', (13, -2), ['kkkkk', 'kkkkk'], {'k': ['black', 0]})
    m.decal('top', (26, -2), ['k.k.k', '.....', '.....', '.....', 'k.k.k'], {'k': ['black', 1]})
    m.mark('casing', x=(13, 17), y=(-3, -3), z=(1, 3))             # the ejection port: right side of the slide
    m.option(pitch_deg=PITCH, grip_axis=(0.25, 1.0))        # the grip box is as wide as it is high: say which way it runs
    return True


PITCH = -7.6          # the sprite's tilt: levels the line over the front and rear sights


def build(m):
    """The pickup sprite traced when the build has game data; the hand-modelled shape otherwise."""
    if not traced(m):
        by_hand(m)
