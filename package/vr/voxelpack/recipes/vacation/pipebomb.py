"""Life's a Beach Pineapple (reskin of the pipe bomb; HUD 2573-2574, pickup 26).

A whole pineapple thrown like a grenade: a golden-brown barrel of a fruit, its rind cut into diamonds by spiral
grooves with a raised golden eye in each, and a crown of stiff grey-green leaves with pale tips. It stands in
the fist like the stock pipe bomb (crown up, the hand round the body). All original parts
(parts/pineapple_*.vox, drawn by parts/src/pineapple.py); nothing from Voxel Duke.
"""


def by_hand(m):
    m.part('pineapple_body')
    m.part('pineapple_crown')
    m.mark('grip', x=(-10, 10), y=(-10, 10), z=(8, 24))
    m.option(upright=True, scale_axis=2, muzzle='v6')

def traced(m):
    """Life's a Beach pickup 26 traced (61 x 38): the pineapple, round, stood on end with its leaves up."""
    if not m.trace(26, [dict(x=(0, 60), section='round', small=1.5, under='mirror')], flip=True):
        return False
    m.stand_up()
    m.mark('grip', x=(-38, 0), y=(-14, 14), z=(26, 56))
    m.option(upright=True, scale_axis=2, muzzle='v6')
    return True


def build(m):
    """The pickup sprite traced when the build has game data; the hand-modelled shape otherwise."""
    if not traced(m):
        by_hand(m)
