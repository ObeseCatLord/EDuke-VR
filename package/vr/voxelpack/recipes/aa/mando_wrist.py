"""Alien Armageddon: Mando's wrist blaster (family mando_wrist; HUD 20649-20650; AA voxel mando_glove).

A worn item: a deep blue armoured sleeve on the forearm (black ribbed cuff at the wrist, three plate ridges,
a round boss on the outer flank, the hollow elbow end) with the hood of the HUD frames over its front half:
a plate lying on the sleeve at its back edge and rising to the front and to the outer side, overhanging the
wrist, closed on the inner side, and under it the launcher: a dark block with the red lens facing out, a grey
mount and two copper prongs. The hand is not modelled; it sits ahead of the cuff (`palm`), the forearm inside.
All original parts (parts/mando_wrist_*.vox, drawn by parts/src/mando_wrist.py). AA's glove voxel
(mando_glove, a bare sleeve with a fist; 0.005 m per voxel cropped, 0.010 at half resolution) was only the
reference for the sleeve's size; none of its voxels are used. The sleeve is 36 voxels for 0.26 m (0.0072 m per
voxel, the pistols' density; length_m 0.31 includes the hood's overhang).
"""


def build(m):
    m.part('mando_wrist_sleeve')
    m.part('mando_wrist_shroud')
    m.glow((3, 3), (-7, -7), (-9, -5))
    m.mark('grip', x=(0, 3), z=(-6, 6))
    m.mark('muzzle', x=(-7, 3), y=(-8, -4), z=(-14, -5))
    m.option(palm=(-7, 0, 0), grip_axis=(0.0, 1.0), length_m=0.31)
    m.option(hold_note='worn on the hand / forearm, not held by a grip')
