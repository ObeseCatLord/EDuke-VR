"""Alien Armageddon juicer (family juicer; HUD 17656-17659, pickup 17660), the sprayer every character carries.

As the HUD frames show it from behind: a fat black pressure can with two blue bands and a chrome-rimmed steel
lid toward the player, riding high on the right, its white neck, blue valve ball and spray head in front; lower
and to the left a chrome pump tube with a collar, a frosted bulb at its mouth and the brown knob toward the
player, a silver lever hanging behind; both saddled on a small dark pistol frame with chrome strakes, lit blue
strips and a raked rubber grip. All original parts (parts/juicer_*.vox, drawn by parts/src/juicer.py); AA's
spray-can voxel (17660) was only looked at, nothing is taken from it or from Voxel Duke.
"""


def build(m):
    m.part('juicer_frame')
    m.part('juicer_tube')
    m.part('juicer_can')
    m.glow_material('juicer_glow')
    m.mark('grip', x=(42, 55), y=(-2, 2), z=(14, 26))
    m.mark('trigger', x=(38, 39), z=(13, 16))
    m.mark('muzzle', x=(2, 5), y=(1, 5), z=(-2, 4))
    m.mark('support', x=(14, 30), z=(5, 12))
    m.option(flash_colours=((235, 245, 255), (120, 170, 235)))
