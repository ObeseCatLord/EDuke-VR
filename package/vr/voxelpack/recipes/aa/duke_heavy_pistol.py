"""Alien Armageddon: Duke's heavy pistol (family duke_heavy_pistol; HUD 10384-10388, pickup 10377).

A long-slide silver .45: bright slide with a black sight deck over the rear third (two green dots facing the
shooter, a red front bead), cocking serrations, a radiation badge on each flank, the white barrel bushing, a
steel frame with beavertail and hammer, wooden grip panels with screws, a black magazine base, and the black
tactical light clamped under the dust cover that the HUD frames show (the pickup voxel is the bare gun).
All original parts (parts/duke_heavy_pistol_*.vox, drawn by parts/src/duke_heavy_pistol.py); proportions follow
AA's pickup voxel 10377_Duke_Pistol_Up at half its resolution, none of its voxels are used.
"""


def build(m):
    m.part('duke_heavy_pistol_gun')
    m.part('duke_heavy_pistol_light')
    m.glow((36, 36), (-1, 1), (0, 0))
    m.mark('grip', x=(28, 41), y=(-2, 2), z=(9, 22))
    m.mark('trigger', x=(25, 26), z=(7, 9))
    m.mark('muzzle', x=(0, 2), z=(1, 5))
