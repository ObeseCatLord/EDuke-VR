"""Life's a Beach Triple Poison Shooter (reskin of the chaingun; HUD 2536-2540, pickup 22).

Three long bamboo blowpipes side by side (the three mouths of HUD 2537) in a bundle of shorter canes above and
below them, so the front is thin and the body thick like the pickup sprite; bamboo nodes, two wound rope
lashings with a strand crossing the top, a vine with leaves under the front lashing (HUD 2536), and a lashed
bamboo stub as the handle with a peg for the trigger finger. All original parts (parts/poison_shooter_*.vox,
drawn by parts/src/poison_shooter.py); nothing from Voxel Duke.
"""


def build(m):
    m.part('poison_shooter_bundle')
    m.part('poison_shooter_lashing')
    m.part('poison_shooter_handle')
    m.mark('grip', x=(64, 72), y=(-2, 2), z=(9, 19))
    m.mark('trigger', x=(59, 60), z=(7, 10))
    m.mark('muzzle', x=(0, 3), y=(-2, 2), z=(-3, 3))
    m.mark('support', x=(36, 52), z=(3, 8))
    m.option(flash_colours=((225, 255, 190), (120, 200, 60)))
