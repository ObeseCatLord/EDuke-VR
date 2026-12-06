"""World Tour Incinerator (the flamethrower; pickup 5134, HUD 5138-5140, pilot light 5174).

What the art shows: a red, boat-shaped fuel hull with orange lit edges and a pointed tail, a sunken black
equipment bay with a hazard-striped rim and a valve block standing in it, a big riveted steel burner head at
the front with a dark nozzle, a pressure gauge on a stalk between the head and the hull (its dial toward the
player), red valve knobs, a handle on the left for the off hand with an orange and yellow end, and the right
hand behind the hull on an upright handle with a black thumb button over it. Here the rear handle is a spade
grip: the red fin of the pickup is its upper arm, the pointed tail its lower arm, the trigger hangs inside.
All original parts (parts/incinerator_*.vox, drawn by parts/src/incinerator.py); nothing from Voxel Duke in
the model. The flame (Voxel Duke's fire effect voxels) and the pilot light are added by effects.py at the
muzzle mark, which is the nozzle.
"""


def build(m):
    m.part('incinerator_hull')
    m.part('incinerator_burner')
    m.part('incinerator_gauge')
    m.part('incinerator_side_handle')
    m.part('incinerator_spade_grip')
    m.mark('grip', x=(59, 69), y=(-2, 2), z=(-8, 3))
    m.mark('trigger', x=(57, 58), y=(0, 0), z=(-8, -5))
    m.mark('muzzle', x=(0, 3), y=(-3, 3), z=(-3, 3))
    m.mark('support', x=(24, 28), y=(8, 15), z=(-1, 3))
