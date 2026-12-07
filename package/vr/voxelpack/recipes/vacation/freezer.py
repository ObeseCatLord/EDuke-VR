"""Life's a Beach Ice Crusher, "MR. ICE MAKER" (reskin of the freezer; HUD 2548 / 2550, pickup 24).

A white kitchen appliance held by the black handle at its rear: a tall rounded housing with four black vent
slots on its sloped top, the ice window (cubes behind recessed glass in a chrome frame) under the nameplate
lettering on each flank, a black bracket handle beside it, and a lower front deck with the three black
OFF / SHAVE / CRUSH buttons; a chrome ice chute in the front face is the muzzle, a curly power cord with its plug
hangs under the rear, rubber feet underneath. The lettering is suggested with dark dashes (a letter would be
half a voxel). All original parts (parts/ice_crusher_*.vox, drawn by parts/src/ice_crusher.py); nothing from
Voxel Duke.
"""


def by_hand(m):
    m.part('ice_crusher_housing')
    m.part('ice_crusher_chute')
    m.part('ice_crusher_handle')
    m.part('ice_crusher_cord')
    m.mark('grip', x=(79, 86), y=(-2, 2), z=(2, 15))
    m.mark('muzzle', x=(0, 2), y=(-5, 5), z=(8, 15))
    m.mark('support', x=(14, 34), z=(15, 18))
    m.option(flash_colours=((235, 250, 255), (120, 190, 255)))

def traced(m):
    """Life's a Beach pickup 24 traced (65 x 30; the sprite shows the right side, the ice spilling from the
    muzzle on the right: flipped): the Ice Crusher, a rounded white appliance. A grip is added under its rear
    for the trigger hand; the off hand goes under the front. The top carries the HUD's four vent slots."""
    if not m.trace(24, [dict(x=(0, 64), section='box', half=9, chamfer=4, small=2)], flip=True):
        return False
    for z in range(28, 41):                                # the handle: black, as the HUD shows it in the fist (2548)
        m.box((52 + int((z - 28) * 0.3), 58 + int((z - 28) * 0.3)), (-2, 2), (z, z), 'black')
    # the top as the HUD frames show it: four black vent slots along the housing
    # (HUD 2548: bold black slashes on the white top, the first thing the player sees of it), each two voxels wide,
    # and a grey panel line round the raised top panel
    m.decal('top', (10, -6), ['g' * 36] + [('.' + 'k' * 32 + '...' if v % 3 != 2 else '.' * 36) for v in range(11)] + ['g' * 36],
            {'k': ['black', 0], 'g': ['steel', 3]}, keep_side=True)
    m.decal('back', (-6, 4), ['g' * 13] + ['g' + '.' * 11 + 'g'] * 9 + ['g' * 13], {'g': ['steel', 3]}, keep_side=True)   # the rear panel's seam
    m.mark('grip', x=(54, 61), y=(-2, 2), z=(30, 40))
    m.mark('muzzle', x=(0, 2))
    m.mark('support', x=(16, 30), z=(20, 29))
    m.option(support_hold=dict(kind='cradle'))      # how the off hand closes on it (solve_supports.py)
    m.option(flash_colours=((235, 250, 255), (120, 190, 255)), length_m=0.44)   # a hand-held appliance: 17 cm high
    return True


def build(m):
    """The pickup sprite traced when the build has game data; the hand-modelled shape otherwise."""
    if not traced(m):
        by_hand(m)
