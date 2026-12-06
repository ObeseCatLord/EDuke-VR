"""Life's a Beach Pineapple (reskin of the pipe bomb; HUD 2573-2574, pickup 26).

A whole pineapple thrown like a grenade: a golden-brown barrel of a fruit, its rind cut into diamonds by spiral
grooves with a raised golden eye in each, and a crown of stiff grey-green leaves with pale tips. It stands in
the fist like the stock pipe bomb (crown up, the hand round the body). All original parts
(parts/pineapple_*.vox, drawn by parts/src/pineapple.py); nothing from Voxel Duke.
"""


def build(m):
    m.part('pineapple_body')
    m.part('pineapple_crown')
    m.mark('grip', x=(-10, 10), y=(-10, 10), z=(8, 24))
    m.option(upright=True, scale_axis=2, muzzle='v6')
