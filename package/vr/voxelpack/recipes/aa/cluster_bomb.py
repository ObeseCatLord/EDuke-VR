"""Alien Armageddon cluster bomb (family cluster_bomb; HUD 13006 / 13007, pickup 13004).

A cast-iron tube mace thrown like a pipe bomb: the fist holds the tube upright (HUD 13006), a flanged, domed
head bristling with spikes stands above the hand and a smaller spiked cap hangs below it (the two ends of the
pickup sprite). Modelled upright (z is the long axis, 0.2 m as the old builder had it): tube 11 voxels across,
flange 16, spikes reaching 25. All original parts (parts/cluster_bomb_*.vox, drawn by
parts/src/cluster_bomb.py); nothing from Voxel Duke or AA's voxels.
"""


def build(m):
    m.part('cluster_bomb_body')
    m.part('cluster_bomb_spikes')
    m.mark('grip', x=(-6, 6), y=(-6, 6), z=(15, 29))
    m.option(upright=True, scale_axis=2, length_m=0.2)
