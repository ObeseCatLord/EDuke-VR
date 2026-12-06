"""Life's a Beach Voodoo Trip Bomb (reskin of the laser trip bomb; pickup 27, placed tile 2566; the HUD hands
2563-2565 are the base game's).

A carved wooden voodoo mask (bald domed forehead, sunk eyes, a grimace of teeth, grey hair strands down both
sides) on a rough plank of uneven boards. Like the stock voxel trip bomb it is a flat panel in the weapon's
x-z plane, held by its rear end and put against the wall; the mask is on the left face (+y), the side that
carries the stock bomb's keypad and lens, and the back is bare boards. All original parts
(parts/voodoo_mask_*.vox, drawn by parts/src/voodoo_mask.py); nothing from Voxel Duke.
"""


def build(m):
    m.part('voodoo_mask_plank')
    m.part('voodoo_mask_face')
    m.mark('grip', x=(37, 49), y=(-1, 1), z=(0, 16))
    m.option(upright=True)
