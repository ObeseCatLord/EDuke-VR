"""Shared by the AMC Squad recipes: a weapon traced from its side-view picture (the loadout screen's preview tile,
CODE/GUI/LOADOUT/<CHAR>_LO.CON `rotatesprite 288 148 ... <tile>`: the weapon's left side, muzzle to the left, the
same tile is the gun's pickup picture: WEAPON_TILE[slot] in CODE/PLAYER/CHAR/<NAME>.CON, shown on pickup by the
generic slot pickups of ACTORS/ITEMS/WEAPONS.CON), with hand-set
cross-sections, marks and the HUD tiles that show it (CODE/WEAP_DISP/WEP_<CHAR>.CON). Tile numbers are AMC's own
(the AMC engine build moves the VR tiles by +20400; build_vr_def handles that). The art is read at build time from
the player's AMCART.GRP (EDUKE32_GAME_AMC = a folder with its tiles*.art and PALETTE.DAT); nothing of AMC is kept.

AMC's HUD weapon tiles show the gun only; the character's hands are separate tiles (C_PISTOL_R ...), so the VR
hands are the character's own (games/amc/hands/<character>). A HUD tile is shown for whole ranges of weaponcount
with only a rotation changing (reloads tilt one tile), so a frame can follow a tile, not a count: a magazine that
is never drawn moving cannot move. Contract muzzle-flash frames: pistol fire_01-02, shotgun fire_01-04, rpg 01-07.
Sights and scopes: tag_sight_rear / tag_sight_front (the marks sight_rear / sight_front; the line through them is
the sight line, zeroed), tag_scope / tag_scope_eye on guns with a real optic (objective lens / eyepiece)."""


def poses(m, table):
    """Named poses of the moving parts for the HUD tiles that show them: table = {N: {part: key}} makes model
    frame fire_NN with every listed part at its key (see Model.animate) and every other part at rest. The frame
    numbers are only names here: A.W.O.L.'s scripts keep their own counters, so a HUD-tile map picks the frame."""
    for part in sorted({g for pose in table.values() for g in pose}):
        m.animate(part, {n: dict(pose.get(part, {})) for n, pose in table.items()})


def side_colours(m, tile, xranges, rows=None):
    """After sights are cut out of the picture's top rows, the outermost voxel of a column on either side may be an
    inner one (the post or blade narrowed to the centre line): give it the picture's own pixel colour again, so the
    side view stays the picture, colour for colour."""
    import numpy as np
    import voxmodel
    img, O = m.sprite(tile), voxmodel._ORG
    H, W = img.shape
    for x0, x1 in xranges:
        for x in range(x0, x1 + 1):
            for z in (rows or range(H)):
                if not (0 <= x < W and 0 <= z < H) or img[z, x] == 255:
                    continue
                ys = np.nonzero(m.occ[x + O[0], :, z + O[2]])[0]
                for y in ((ys.max(), ys.min()) if len(ys) else ()):
                    m.mat[x + O[0], y, z + O[2]] = -1
                    m.rgb[x + O[0], y, z + O[2]] = m.palette[img[z, x]]


def hud_ranges(lines):
    """(first, last, frame) lines, later lines winning, as non-overlapping ranges in tile order: the HUD-tile map
    then gives every tile one frame whichever way its reader resolves overlaps (the map takes the first line)."""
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


def gun(m, tile, parts, length_m, hud, grip, muzzle, trigger=None, support=None, sights=None, note=None, irons=None,
        frames=(), casing=None, grip_axis=(0.2, 1.0), hold=None, support_hold=None, pitch_deg=None):
    if not m.trace(tile, parts):
        raise RuntimeError("AMC Squad's art is not available (EDUKE32_GAME_AMC)")
    if irons:
        m.iron_sights(**irons)
        side_colours(m, tile, [irons['front']['x'], irons['rear']['x']])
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
    for name, box in (sights or {}).items():
        m.mark(f'sight_{name}', **box)
    # `frames`: (first tile, last tile, frame) for the HUD tiles that show a moving part away from rest (later lines win)
    m.option(length_m=length_m, grip_axis=grip_axis, hold=hold if hold is not None else dict(fist={}),
             hud_tiles=hud_ranges([(a, b, 'rest') for a, b in hud] + [(a, b, 'fire_%02d' % n) for a, b, n in frames]),
             **({'hold_note': note} if note else {}), **({'pitch_deg': pitch_deg} if pitch_deg is not None else {}))
