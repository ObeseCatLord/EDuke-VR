"""Remote detonator of the pipe bomb (HUD 2570-2572; it has no pickup).

The art shows only a black block standing in Duke's fist with a red push button on top that the thumb presses.
Modelled as a small dark hand-held transmitter held upright: a head a little larger than the 7-wide handle,
finger grooves on the front, ribbed rubber side pads, the red domed button on a steel collar at the rear of
the top plate (under the thumb), an LED in a bezel at the front, and toward the player a hazard label and the
battery door. No antenna: the HUD frames show none (the part detonator_antenna stays in the kit, unused). All original parts (parts/detonator_*.vox, drawn by
parts/src/detonator.py); nothing from Voxel Duke. effects.py lights the `led` mark in v6's LED frames.
"""


def build(m):
    m.part('detonator_body')
    m.part('detonator_button')
    m.mark('grip', x=(1, 11), y=(-3, 3), z=(9, 25))
    m.mark('led', x=(2, 2), y=(-2, -2), z=(-2, -2))
    m.option(grip_axis=(0.0, 1.0), muzzle='v6')
