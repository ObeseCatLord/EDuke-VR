"""Alien Armageddon: the blade launcher, the Ripsaw (HUD 19925-19930, pickup 19931).

A two-pronged fork that throws saw blades: two round warm-steel prongs with dark slotted top rails closing in
toward a dark swollen engine (the pickup's top view), the saw blade lying flat between them on its spindle
with the flat bright knob on top (HUD 19927-19929; the blade tile is 19930), a carrier arm with an orange lamp,
steel ribs and a round dial on the engine, a cocking lever at the rear and a pistol grip underneath.
AA's pickup voxel (19931_ripsaw) is the flat top view extruded, 102 long, with no grip and no blade; it was
only looked at. All original parts (parts/blade_launcher_*.vox, drawn by parts/src/blade_launcher.py);
nothing from AA's voxel or Voxel Duke.
"""


def build(m):
    m.part('blade_launcher_engine')
    m.part('blade_launcher_fork')
    m.part('blade_launcher_blade')
    m.part('blade_launcher_grip')
    m.mark('grip', x=(47, 55), y=(-2, 2), z=(10, 19))
    m.mark('trigger', x=(44, 45), z=(8, 10))
    m.mark('muzzle', x=(2, 6), y=(-6, 6), z=(-1, -1))
    m.mark('support', x=(24, 34), y=(-2, 2), z=(3, 5))
    m.option(flash_colours=((255, 240, 200), (255, 140, 40)))
