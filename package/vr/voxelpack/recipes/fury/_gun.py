"""Shared by the Ion Fury recipes. The user's rule (2026-12-07): Ion Fury's weapons are its OWN voxel models (the
pickup KVX files inside fury.grp, read from the player's install at build time, as the Alien Armageddon recipes use
AA's voxels), not traces; a weapon with no voxel in fury.grp would be traced from its pickup sprite instead (none:
every weapon pickup 209-232 has one). On top of the voxel: moving parts keyed on the HUD tiles (the magazine moves
for a reload, never the hands), the casing port, the grip / support marks for the holds. The voxels already follow
the kit's convention (x from the muzzle, y left, z down, one pickup-sprite pixel per voxel), so marks are in the
pickup sprite's pixels. Without the game's data nothing is built (the game draws its own 2D weapon)."""


def poses(m, table):
    """Named poses of the moving parts for the HUD tiles that show them: table = {N: {part: key}} makes model
    frame fire_NN with every listed part at its key (see Model.animate) and every other part at rest."""
    for part in sorted({g for pose in table.values() for g in pose}):
        m.animate(part, {n: dict(pose.get(part, {})) for n, pose in table.items()})


def gun(m, voxel, length_m, hud, grip, muzzle, trigger=None, support=None, note=None, frames=(), grip_axis=(0.2, 1.0),
        hold=None, support_hold=None, parts=(), casing=None, voxel_y=None):
    """voxel = the KVX name in fury.grp (e.g. '230_SMG'); parts = [(group, x, y, z)] boxes of its voxels that move."""
    # voxel_y: the voxel's y index to put on the weapon's centre line (default: the middle of its width)
    m.game_voxel(voxel) if voxel_y is None else m.game_voxel(voxel, at=(0, -voxel_y, 0), centre_y=False)
    for group, x, y, z in parts:
        m.assign(group, x, y, z)
    m.mark('grip', **grip)
    m.mark('muzzle', **muzzle)
    if trigger:
        m.mark('trigger', **trigger)
    if casing:
        m.mark('casing', **casing)
    if support:
        m.mark('support', **support)
        if support_hold is not None:
            m.option(support_hold=support_hold)
    # `frames`: (first tile, last tile, frame) for the HUD tiles that show a moving part away from rest (later lines win)
    m.option(length_m=length_m, grip_axis=grip_axis, hold=hold if hold is not None else dict(fist={}),
             hud_tiles=hud_ranges([(a, b, 'rest') for a, b in hud] + [(a, b, 'fire_%02d' % n) for a, b, n in frames]),
             **({'hold_note': note} if note else {}))


def hud_ranges(lines):
    """(first, last, frame) lines, later lines winning, as non-overlapping ranges in tile order: the HUD-tile map
    then gives every tile one frame whichever way its reader resolves overlaps."""
    tile = {}
    for a, b, f in lines:
        for t in range(a, b + 1):
            tile[t] = f
    out = []
    for t in sorted(tile):
        if out and out[-1][1] == t - 1 and out[-1][2] == tile[t]:
            out[-1][1] = t
        else:
            out.append([t, t, tile[t]])
    return out
