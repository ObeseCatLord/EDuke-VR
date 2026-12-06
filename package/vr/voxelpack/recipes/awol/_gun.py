"""Shared by the A.W.O.L. recipes: a weapon traced from its loadout icon (WEPSPRITE_*, tiles 5600-5606: the
weapon's left side, muzzle to the left), with hand-set cross-sections, marks and the HUD tiles that show it.
A.W.O.L. has no pickup sprites of its own for the guns; the loadout icons are its side views. Without the game's
data there is nothing to trace and nothing is built (the game then draws its own 2D weapon)."""


def gun(m, tile, parts, length_m, hud, grip, muzzle, trigger=None, support=None, sights=None, note=None):
    if not m.trace(tile, parts):
        raise RuntimeError("A.W.O.L.'s art is not available (EDUKE32_GAME_AWOL)")
    m.mark('grip', **grip)
    m.mark('muzzle', **muzzle)
    if trigger:
        m.mark('trigger', **trigger)
    if support:
        m.mark('support', **support)
    for name, box in (sights or {}).items():
        m.mark(f'sight_{name}', **box)
    # every HUD tile of the weapon (hip, aim-down-sights, fire and reload frames) shows the one model at rest
    # grips: upright, raked a little (a grip box about as wide as it is high has no clear long axis of its own)
    m.option(length_m=length_m, grip_axis=(0.2, 1.0), hud_tiles=[[a, b, 'rest'] for a, b in hud], **({'hold_note': note} if note else {}))
