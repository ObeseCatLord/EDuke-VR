"""Alien Armageddon: Duke's sawn-off double-barrel shotgun (HUD 18671-18676, pickup 18669).

Two round steel barrels side by side (the HUD frames look down between them), a wooden fore-end under them, a
rounded steel breech with a flat dark top plate, two hammers and the top lever, a trigger guard with two
triggers, and a sawn-off wooden pistol-grip stock bound with grey tape, which is the handle. All original
parts (parts/aa_atomic_double_*.vox, drawn by parts/src/aa_atomic_double.py); AA's pickup voxel 18669_DB (a
10-voxel slab) was used as reference only; nothing from Voxel Duke.
"""

# The automatic trace (build_recipes.auto_trace_aa) took the shoulder stock / a magazine for the grip: the
# trigger hand's grip (and the off hand's support) set by hand, in the traced sprite's pixels
AUTO_MARKS = dict(grip=dict(x=(70, 78), z=(6, 16)), grip_axis=(0.6, 1.0))


def build(m):
    m.part('aa_atomic_double_barrels')
    m.part('aa_atomic_double_stock')
    m.part('aa_atomic_double_breech')
    m.mark('grip', x=(58, 70), y=(-2, 2), z=(1, 16))
    m.mark('trigger', x=(48, 48), z=(10, 11))
    m.mark('muzzle', x=(0, 2), z=(0, 6))
    m.mark('support', x=(18, 37), z=(4, 8))
