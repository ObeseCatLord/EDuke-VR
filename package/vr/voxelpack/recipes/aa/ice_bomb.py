"""Alien Armageddon ice bomb (family ice_bomb; HUD 19914, icon 19919, pickup 19915).

Pewter balls chased all over with paisley scrolls, carried and thrown three at a time (the gloved hand of
HUD 19914 holds three, the icon 19919 is three; the pickup shows one). Three balls of 17 voxels (7 cm) in a
clutch: one in the fist, two riding on top of it side by side and a little forward, joined by a dark knot.
Every ball is engraved on all sides (a boss in the eye of each scroll, a wound groove, a beaded border), the
two engravings turned differently so they do not repeat. All original parts (parts/ice_bomb_*.vox, drawn by
parts/src/ice_bomb.py); nothing from Voxel Duke or AA's voxels.
"""


def build(m):
    m.part('ice_bomb_core', at=(-1, 0, -5))
    m.part('ice_bomb_ball_a', at=(0, 0, 5))                       # the ball in the fist
    m.part('ice_bomb_ball_b', at=(-3, 9, -10))                    # two on top, left and right
    m.part('ice_bomb_ball_a', at=(-3, -9, -10), orient='zxy', flip='x')
    m.mark('grip', x=(-9, 9), y=(-9, 9), z=(0, 12))
    m.option(upright=True, scale_axis=2, length_m=32 * 0.0042)
