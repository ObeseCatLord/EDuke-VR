"""Shared by the Ion Fury recipes: a weapon traced from its pickup sprite (tiles 209-232 of fury.grp, the weapon's
left side, muzzle to the left; one sprite pixel = one surface voxel in the sprite's own colours), with hand-set
cross-sections (their widths follow the depth Ion Fury's own pickup voxels give each part, read for reference
only: nothing of them is copied), marks and the HUD tiles that show it. Without the game's data there is nothing
to trace and nothing is built (the game then draws its own 2D weapon)."""


def poses(m, table):
    """Named poses of the moving parts for the HUD tiles that show them: table = {N: {part: key}} makes model
    frame fire_NN with every listed part at its key (see Model.animate) and every other part at rest."""
    for part in sorted({g for pose in table.values() for g in pose}):
        m.animate(part, {n: dict(pose.get(part, {})) for n, pose in table.items()})


def gun(m, tile, parts, length_m, hud, grip, muzzle, trigger=None, support=None, note=None, frames=(), grip_axis=(0.2, 1.0),
        hold=None, support_hold=None):
    if not m.trace(tile, parts):
        raise RuntimeError("Ion Fury's art is not available (EDUKE32_GAME_FURY)")
    m.mark('grip', **grip)
    m.mark('muzzle', **muzzle)
    if trigger:
        m.mark('trigger', **trigger)
    if support:
        m.mark('support', **support)
        if support_hold:
            m.option(support_hold=support_hold)
    # `frames`: (first tile, last tile, frame) for the HUD tiles that show a moving part away from rest (later lines win)
    m.option(length_m=length_m, grip_axis=grip_axis, hold=hold if hold is not None else dict(fist={}),
             hud_tiles=[[a, b, 'rest'] for a, b in hud] + [[a, b, 'fire_%02d' % n] for a, b, n in frames],
             **({'hold_note': note} if note else {}))
