"""The kit palette: the colours of the redistributable "Voxel (original)" pack.

The hand-modelled weapons name their materials as ramps of colour indices (voxmodel.MATERIALS) laid out like the
Duke Nukem 3D palette (greys 0-31, browns 32-63, blues 64-95, greens 96-127, reds 128-143, golds 144-159, skin
and warm greys 160-191, oranges 192-223, purples 224-239). A pack built on the player's machine (the Voxel Duke
pack) takes the real colours from the player's own game data. The pack that ships with the port must not carry
game data, so its colours come from this table instead: ramps written for this project (round anchor colours,
linearly interpolated) that follow the same layout, so a recipe looks alike with either palette.
"""
import numpy as np

# first index, last index, anchor colours (evenly spaced over the run)
RAMPS = [
    (0, 31, [(0, 0, 0), (40, 36, 38), (80, 76, 78), (120, 114, 118), (158, 150, 154), (190, 185, 188), (220, 214, 218), (246, 242, 246)]),
    (32, 63, [(0, 0, 0), (36, 18, 10), (72, 40, 26), (110, 64, 40), (146, 92, 60), (176, 124, 86), (200, 160, 120), (232, 204, 168)]),
    (64, 79, [(78, 96, 150), (108, 132, 178), (140, 170, 210), (182, 212, 240)]),
    (80, 95, [(0, 0, 0), (16, 20, 34), (38, 46, 76), (70, 84, 132)]),
    (96, 127, [(0, 0, 0), (34, 34, 16), (70, 66, 40), (106, 102, 64), (142, 138, 86), (162, 176, 98), (176, 204, 106), (182, 236, 116)]),
    (128, 143, [(0, 0, 0), (56, 8, 4), (116, 24, 8), (176, 40, 12), (216, 52, 16)]),
    (144, 159, [(100, 68, 24), (142, 110, 10), (180, 150, 16), (220, 196, 20), (244, 226, 24)]),
    (160, 191, [(0, 0, 0), (22, 16, 16), (50, 38, 32), (74, 60, 52), (104, 86, 76), (142, 118, 104), (176, 150, 134), (216, 180, 166), (236, 204, 190)]),
    (192, 207, [(52, 28, 0), (130, 64, 0), (204, 94, 4), (224, 146, 88), (232, 176, 124)]),
    (208, 223, [(218, 64, 24), (230, 120, 56), (242, 174, 92), (250, 218, 140), (254, 236, 170)]),
    (224, 239, [(8, 16, 52), (48, 8, 92), (124, 24, 120), (178, 40, 76), (210, 60, 60)]),
    (240, 255, [(68, 68, 0), (165, 0, 165), (255, 0, 0), (0, 0, 68), (255, 255, 255)]),
]


def palette():
    """uint8 [256, 3]."""
    pal = np.zeros((256, 3), float)
    for lo, hi, anchors in RAMPS:
        a = np.array(anchors, float)
        t = np.linspace(0, len(a) - 1, hi - lo + 1)
        for c in range(3):
            pal[lo:hi + 1, c] = np.interp(t, np.arange(len(a)), a[:, c])
    return np.clip(np.round(pal), 0, 255).astype(np.uint8)
