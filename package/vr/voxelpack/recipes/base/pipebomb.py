"""Duke's pipe bomb (weapon 5; HUD 2573 / 2574 in the hand; pickup 26).

A fat steel pipe held upright like a can: dark end caps, a black-and-yellow hazard band inside each cap, a
riveted label plate on the side. Modelled standing (its long axis is z). Original work, procedural shapes only.
The whole model is hidden once thrown (counters 12-19), as in the original set.
"""


def by_hand(m):
    c = (0, 0)
    m.cyl('z', c, 7.4, (-22, 22), 'steel')
    for z0, z1 in ((-22, -19), (19, 22)):
        m.cyl('z', c, 7.9, (z0, z1), 'gunmetal')
    m.cyl('z', c, 5.0, (-23, -23), 'black')                                # fuse cap
    m.cyl('z', c, 1.4, (-25, -23), 'red')
    for z0, z1 in ((-18, -14), (14, 18)):
        m.stripes((-8, 8), (-8, 8), (z0, z1), ['black', 'yellow'], width=3)
    m.decal('left', (-4, -8), ['ooooooooo', 'o.......o', 'o.xx.xx.o', 'o.......o', 'o.xxx.x.o', 'o.......o', 'o.x.xxx.o',
                               'o.......o', 'o.xx.xx.o', 'o.......o', 'o.xxxxx.o', 'o.......o', 'ooooooooo'],
            {'o': ['gunmetal', 2], '.': ['white', 4], 'x': ['black', 2]})
    m.paint((-8, 8), (-8, 8), (0, 0), 'gunmetal', shade=3)                 # seam
    m.mark('grip', x=(-8, 8), y=(-8, 8), z=(-4, 14))
    m.option(upright=True, scale_axis=2, muzzle='v6', hold=dict(fist=dict(r=0.04, half=0.04)))   # a fist round the 8-9 cm can, the thumb round its far side

def traced(m):
    """Pickup 26 traced (86 x 38): a round pipe (each column a circle), then stood on end, as it is held."""
    if not m.trace(26, [dict(x=(0, 85), section='round', under='mirror')]):
        return False
    m.stand_up()
    m.mark('grip', x=(-38, 0), y=(-14, 14), z=(30, 66))
    m.option(upright=True, scale_axis=2, muzzle='v6', hold=dict(fist=dict(r=0.04, half=0.04)))   # a fist round the 8-9 cm can, the thumb round its far side
    return True


def build(m):
    """The pickup sprite traced when the build has game data; the hand-modelled shape otherwise."""
    if not traced(m):
        by_hand(m)
