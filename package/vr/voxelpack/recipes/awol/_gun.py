"""Shared by the A.W.O.L. recipes: a weapon traced from its loadout icon (WEPSPRITE_*, tiles 5600-5606: the
weapon's left side, muzzle to the left), with hand-set cross-sections, marks and the HUD tiles that show it.
A.W.O.L. has no pickup sprites of its own for the guns; the loadout icons are its side views. Without the game's
data there is nothing to trace and nothing is built (the game then draws its own 2D weapon).

HUD tiles (data/awol_weapons.con, display_<gun>): a gun's idle tile is its base (hip) or base + 10 / + 5 (aiming
down the sights); the shot and the recoil tiles are base + an offset from w_count_corr (= w_count - FIREDELAY) and
a random `sideflag`; reloads are a base tile + reloadcount / 2. The frame each tile shows is named in the HUD-tile
map (`frames` below), so the model follows the 2D art: only the moving parts move (slide, bolt, magazine, pump),
never the hands. Contract muzzle-flash frames (weapon_specs.SPECS): pistol fire_01-02, shotgun fire_01-04, rpg
fire_01-07, so only the shot tile itself is mapped to a flash frame.

Sights: the sights are cut out of the icon's own top rows (Model.iron_sights; marks sight_front / sight_rear ->
MD3 tags tag_sight_front / tag_sight_rear, the names the engine's aim-down-sights and sight report read, commit
dbed73e) with a converging zero. None of A.W.O.L.'s guns has an optic in its art (icon or HUD), so no model has
tag_scope / tag_scope_eye."""


def poses(m, table):
    """Named poses of the moving parts for the HUD tiles that show them: table = {N: {part: key}} makes model
    frame fire_NN with every listed part at its key (see Model.animate) and every other part at rest. The frame
    numbers are only names here: A.W.O.L.'s scripts keep their own counters, so a HUD-tile map picks the frame."""
    for part in sorted({g for pose in table.values() for g in pose}):
        m.animate(part, {n: dict(pose.get(part, {})) for n, pose in table.items()})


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
        raise RuntimeError("A.W.O.L.'s art is not available (EDUKE32_GAME_AWOL)")
    if irons:
        m.iron_sights(**irons)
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
