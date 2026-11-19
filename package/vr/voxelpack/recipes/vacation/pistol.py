"""Life's a Beach water pistol (reskin of the pistol; HUD 2524-2531, pickup 21).

A moulded blue plastic squirt gun, fat like the HUD art shows it from behind: an octagonal hull about as wide
as it is high, a tapered nose with a pale collar and a white nozzle, a filler slot in the top deck, a recessed
panel, a row of grooves and a screw on each side, the back plate with its chrome screw right of centre, and a
darker raked grip with finger ribs, a white butt plug, trigger guard and the frame bar under the hull.
All original parts (parts/water_pistol_*.vox, drawn by parts/src/water_pistol.py); nothing from Voxel Duke.
"""


def build(m):
    m.part('water_pistol_body')
    m.part('water_pistol_grip')
    m.mark('grip', x=(27, 41), y=(-2, 2), z=(12, 24))
    m.mark('trigger', x=(24, 26), z=(13, 15))
    m.mark('muzzle', x=(-3, 2), z=(2, 6))
    m.option(flash_colours=((235, 245, 255), (120, 170, 235)))
