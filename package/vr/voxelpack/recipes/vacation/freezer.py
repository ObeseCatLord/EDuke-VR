"""Life's a Beach Ice Crusher, "MR. ICE MAKER" (reskin of the freezer; HUD 2548 / 2550, pickup 24).

A white kitchen appliance held by the black handle at its rear: a tall rounded housing with four black vent
slots on its sloped top, the ice window (cubes behind recessed glass in a chrome frame) under the nameplate
lettering on each flank, a black bracket handle beside it, and a lower front deck with the three black
OFF / SHAVE / CRUSH buttons; a chrome ice chute in the front face is the muzzle, a curly power cord with its plug
hangs under the rear, rubber feet underneath. The lettering is suggested with dark dashes (a letter would be
half a voxel). All original parts (parts/ice_crusher_*.vox, drawn by parts/src/ice_crusher.py); nothing from
Voxel Duke.
"""


def build(m):
    m.part('ice_crusher_housing')
    m.part('ice_crusher_chute')
    m.part('ice_crusher_handle')
    m.part('ice_crusher_cord')
    m.mark('grip', x=(79, 86), y=(-2, 2), z=(2, 15))
    m.mark('muzzle', x=(0, 2), y=(-5, 5), z=(8, 15))
    m.mark('support', x=(14, 34), z=(15, 18))
    m.option(flash_colours=((235, 250, 255), (120, 190, 255)))
