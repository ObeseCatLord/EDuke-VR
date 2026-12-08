"""Alien Armageddon Shelly's RPG (HUD 7715-7721, pickup 7714; AA voxel 7714_N64_RPG as the measure, stood
upright and turned so its flared bell is the muzzle, as the HUD frames show it).

A camouflaged green tube with steel bands and an open flared steel bell (the rocket's nose down the bore), the
grey top rail with the boxy sight unit and its red lens, the black box at the rear, and on the left the side
tube, the yellow radiation label and the blue and red indicator lights of HUD 7715/7716 (lit); a fat bright
green drum with the grip and red trigger under it. All original parts (parts/shelly_rpg_*.vox, drawn by
parts/src/shelly_rpg.py); nothing pasted from AA's voxel or Voxel Duke.
"""

# The automatic trace (build_recipes.auto_trace_aa) took the shoulder stock / a magazine for the grip: the
# trigger hand's grip (and the off hand's support) set by hand, in the traced sprite's pixels
AUTO_MARKS = dict(grip=dict(x=(55, 61), z=(17, 29)))


def build(m):
    m.part('shelly_rpg_tube')
    m.part('shelly_rpg_drum')
    m.part('shelly_rpg_top')
    m.glow_material('led_red', 'led_blue')
    m.mark('grip', x=(55, 62), y=(-2, 2), z=(22, 30))
    m.mark('trigger', x=(53, 54), z=(22, 24))
    m.mark('muzzle', x=(0, 2), z=(6, 20))
    m.mark('support', x=(27, 45), z=(16, 19))
    m.option(flash_colours=((255, 240, 200), (255, 140, 40)))
