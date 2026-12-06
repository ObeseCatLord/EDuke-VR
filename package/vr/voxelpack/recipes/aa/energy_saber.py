"""Alien Armageddon energy saber (family energy_saber; HUD 10928-10930, pickup 10934).

A lit energy sword: a chrome hilt (rubber-stripped handle, black switch housing with its control box, grooved
neck, an emitter with two claws clasping the blade root, pommel) and a broad, flat blade of light as the HUD
frames show it: about twice the hilt's width at the emitter, tapering steadily to a slanted point, pale
yellow in the flat with orange rims and white-hot streaks; the whole blade is fullbright.
All original parts (parts/energy_saber_*.vox, drawn by parts/src/energy_saber.py); AA's hilt voxel
(10934_vorpal) was only looked at, nothing is taken from it or from Voxel Duke.
"""


def build(m):
    m.part('energy_saber_blade')
    m.part('energy_saber_hilt')
    m.glow_material('saber_core', 'saber_edge')
    m.mark('grip', x=(127, 139), y=(-3, 3), z=(-3, 3))
    m.mark('muzzle', x=(0, 2))
    m.option(flash=False)
