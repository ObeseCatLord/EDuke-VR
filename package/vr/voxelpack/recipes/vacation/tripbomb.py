"""Life's a Beach Voodoo Trip Bomb (reskin of the laser trip bomb; pickup 27, placed tile 2566; the HUD hands
2563-2565 are the base game's).

A carved wooden voodoo mask (bald domed forehead, sunk eyes, a grimace of teeth, grey hair strands down both
sides) on a rough plank of uneven boards. Like the stock voxel trip bomb it is a flat panel in the weapon's
x-z plane, held by its rear end and put against the wall; the mask is on the left face (+y), the side that
carries the stock bomb's keypad and lens, and the back is bare boards. All original parts
(parts/voodoo_mask_*.vox, drawn by parts/src/voodoo_mask.py); nothing from Voxel Duke.
"""


def by_hand(m):
    m.part('voodoo_mask_plank')
    m.part('voodoo_mask_face')
    m.mark('grip', x=(37, 49), y=(-1, 1), z=(0, 16))
    m.option(upright=True)

def traced(m):
    """Life's a Beach pickup 27 traced (35 x 12): the voodoo mask on its plank, 4 wide."""
    if not m.trace(27, [dict(x=(0, 34), section='box', half=2)]):
        return False
    m.mark('grip', x=(18, 33), y=(-2, 2), z=(0, 11))
    m.option(hold=dict(fist=dict(r=0.012, half=0.012)))    # the fist holds the plank by its rear half
    m.mark('muzzle', x=(0, 2))
    m.option(upright=True)
    return True


def build(m):
    """The pickup sprite traced when the build has game data; the hand-modelled shape otherwise."""
    if not traced(m):
        by_hand(m)
