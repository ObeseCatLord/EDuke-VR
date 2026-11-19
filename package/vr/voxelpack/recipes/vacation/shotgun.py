"""Life's a Beach Super Soak'em (reskin of the shotgun; HUD 2613-2619, pickup 28).

A grey pump water gun: a round barrel with a muzzle ring over a thinner pump tube and a ribbed pump handle, a
boxy receiver with the black-and-yellow SUPER SOAK'EM label, a ribbed stock, and the blue water tank riding on
the top right with its two pale bands, two wire hoops, a coiled hose and the hose tail into the stock, as the
HUD frames show it from behind. All original parts (parts/super_soaker_*.vox, drawn by
parts/src/super_soaker.py); nothing from Voxel Duke.
"""


def build(m):
    m.part('super_soaker_gun')
    m.part('super_soaker_tank')
    m.mark('grip', x=(57, 66), y=(-2, 2), z=(13, 21))
    m.mark('trigger', x=(53, 55), z=(12, 14))
    m.mark('muzzle', x=(0, 3), z=(1, 7))
    m.mark('support', x=(21, 36), z=(6, 12))
    m.option(flash_colours=((235, 245, 255), (120, 170, 235)))
