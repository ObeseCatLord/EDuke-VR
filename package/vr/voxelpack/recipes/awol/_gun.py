"""Shared by the A.W.O.L. recipes: a weapon traced from its loadout icon (WEPSPRITE_*, tiles 5600-5606: the
weapon's left side, muzzle to the left), with hand-set cross-sections, marks and the HUD tiles that show it.
A.W.O.L. has no pickup sprites of its own for the guns; the loadout icons are its side views. Without the game's
data there is nothing to trace and nothing is built (the game then draws its own 2D weapon)."""


def poses(m, table):
    """Named poses of the moving parts for the HUD tiles that show them: table = {N: {part: key}} makes model
    frame fire_NN with every listed part at its key (see Model.animate) and every other part at rest. The frame
    numbers are only names here: A.W.O.L.'s scripts keep their own counters, so a HUD-tile map picks the frame."""
    for part in sorted({g for pose in table.values() for g in pose}):
        m.animate(part, {n: dict(pose.get(part, {})) for n, pose in table.items()})


def gun(m, tile, parts, length_m, hud, grip, muzzle, trigger=None, support=None, sights=None, note=None, irons=None,
        frames=()):
    if not m.trace(tile, parts):
        raise RuntimeError("A.W.O.L.'s art is not available (EDUKE32_GAME_AWOL)")
    if irons:
        m.iron_sights(**irons)
    m.mark('grip', **grip)
    m.mark('muzzle', **muzzle)
    if trigger:
        m.mark('trigger', **trigger)
    if support:
        m.mark('support', **support)
    for name, box in (sights or {}).items():
        m.mark(f'sight_{name}', **box)
    # grips: upright, raked a little (a grip box about as wide as it is high has no clear long axis of its own)
    # `frames`: (first tile, last tile, frame) for the HUD tiles that show a moving part away from rest (later lines win)
    m.option(length_m=length_m, grip_axis=(0.2, 1.0),
             hud_tiles=[[a, b, 'rest'] for a, b in hud] + [[a, b, 'fire_%02d' % n] for a, b, n in frames],
             **({'hold_note': note} if note else {}))
