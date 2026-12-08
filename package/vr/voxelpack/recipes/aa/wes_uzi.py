"""Alien Armageddon Wes' Uzi (HUD 19709-19711, pickup 19673).

The stamped-steel submachine gun as the HUD frames show it from behind and above: a boxy receiver with
embossed ribs along both flanks and a lit top-cover edge, the cocking knob in its slot, front and rear
sights between protective ears, a short barrel with its knurled nut, the magazine through the grip, the
grip safety, and the steel stock folded under and behind the receiver (pickup 19673).
All original parts (parts/wes_uzi_*.vox, drawn by parts/src/wes_uzi.py) at Voxel Duke density: AA's own
pickup voxel (19673_uzi) is twice as fine and turns to mush when halved, so it was only looked at for the
proportions. Nothing from AA's voxels or Voxel Duke is in the model.
"""

# The automatic trace (build_recipes.auto_trace_aa) took the shoulder stock / a magazine for the grip: the
# trigger hand's grip set by hand on the pistol grip, in the traced sprite's pixels
AUTO_MARKS = dict(grip=dict(x=(37, 46), z=(18, 33)), support=None)


def build(m):
    m.part('wes_uzi_body')
    m.part('wes_uzi_grip')
    m.mark('grip', x=(28, 33), y=(-2, 2), z=(11, 21))
    m.mark('trigger', x=(25, 25), z=(10, 12))
    m.mark('muzzle', x=(0, 2), y=(-1, 1), z=(5, 7))
    m.option(support='v6')
