"""Alien Armageddon thermal detonator (family thermal_detonator; HUD 20713 / 20718, pickup 20717).

A chrome ball the size of a grapefruit, thrown from the palm: eight polished segments meeting at the poles
(HUD 20718), a recessed black belt just below the middle with blue lamps glowing in it (the pickup), a blue
arming button on the top cap and a black thumb slot running back from it (HUD 20713 / 20718), a dark foot
underneath. All original parts (parts/thermal_detonator_*.vox, drawn by parts/src/thermal_detonator.py);
nothing from Voxel Duke or AA's voxels.
"""


def build(m):
    m.part('thermal_detonator_ball')
    m.part('thermal_detonator_controls')
    m.glow_material('lblue')
    m.mark('grip', x=(-4, 4), y=(-12, 12), z=(-6, 8))
