"""Alien Armageddon: the rolly turret (HUD 7725-7730 and 7776, pickup 7727).

A grey keg held in the palm and thrown: two blunt grooved cones, a tan collar each side of the middle, and a
band of chevrons round the middle that is lit blue-white on top (fullbright) between two blue trim lines; an
olive lens sits in each end cap (HUD 7728-7730). AA's pickup voxel (7727_turret) is a perforated shell 84
voxels long that does not survive the downsample to Voxel Duke density, so the shape is lathed again from kit
primitives at half its resolution: all original (parts/rolly_turret_shell.vox, drawn by
parts/src/rolly_turret.py); nothing from AA's voxel or Voxel Duke.
"""


def build(m):
    m.part('rolly_turret_shell')
    m.glow_material('white', 'lblue')
    m.mark('grip', x=(17, 24))
    m.option(flash=False)
