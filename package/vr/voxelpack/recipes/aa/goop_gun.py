"""Alien Armageddon goop gun (family goop_gun; HUD 22278-22283, pickup 22276).

A fat drum-fed sprayer: in front a round cage (two heavy rings and four bars) around a blue glass cell whose
middle is lit goop, seen through a window on each flank, with a flange, chrome lip and short nozzle before it
and a belly tank under it; a chrome collar; behind it the octagonal housing with the stepped octagonal back
plates the HUD frames show from behind, a flat grey rail along the whole top, a blue light bar on each upper
flank, and a raked pistol grip under the back plates. The cell, light bars and lamps are fullbright.
All original parts (parts/goop_gun_*.vox, drawn by parts/src/goop_gun.py); nothing from AA's voxels or Voxel
Duke.
"""


def build(m):
    m.part('goop_gun_drum')
    m.part('goop_gun_body')
    m.part('goop_gun_grip')
    m.glow_material('goop_cell', 'goop_lamp')
    m.mark('grip', x=(58, 68), y=(-2, 2), z=(19, 33))
    m.mark('trigger', x=(52, 53), z=(20, 22))
    m.mark('muzzle', x=(0, 2), y=(-6, 6), z=(6, 18))
    m.mark('support', x=(13, 29), z=(15, 25))
    m.option(flash_colours=((225, 240, 255), (90, 140, 240)))
