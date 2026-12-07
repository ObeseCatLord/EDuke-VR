"""Alien Armageddon: Dea's energy claw (family dea_claw; HUD 21921-21926, hand tile 21919).

A jagged shard of blue energy carried over the fist, as tile 21919 shows it: the shard (stepped outline with
shoulders and notches, pale facets, white glints, dark rims; fullbright) stands on edge in the keel of a black
stirrup, runs back over the hand and far out in front of the knuckles, where it drops to its full width. The
fist closes palm-down on the stirrup's cross bar (a punch grip, `handlebar`), so the shard points where the fist
does. AA has no art of a mount (the HUD frames show the shard alone), so the stirrup is this pack's own design,
kept small and black like Dea's glove. All original parts (parts/dea_claw_*.vox, drawn by
parts/src/dea_claw.py); nothing from AA's voxels or Voxel Duke.
"""


def build(m):
    m.part('dea_claw_mount')
    m.part('dea_claw_blade')
    m.glow_material('claw_ice', 'claw_glint')
    m.mark('grip', x=(64, 68), y=(-8, 8), z=(-3, 3))
    m.mark('muzzle', x=(0, 2))
    m.option(handlebar=True, flash=False)
    m.option(hold_note='worn on the hand / forearm, not held by a grip')
