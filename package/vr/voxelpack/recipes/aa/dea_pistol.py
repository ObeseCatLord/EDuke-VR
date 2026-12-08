"""Alien Armageddon: Dea's pistol (family dea_pistol; HUD 21970-21975 and the reload frames 21976-21981; the
game has no pickup sprite or voxel for it).

A grey alloy energy pistol as the HUD shows it from behind and above: a square heavy barrel with five deep
cooling slots across the top and a pale front bead, a wider receiver with a raised top rail, the glowing
green cell lying in a window cut into the left shoulder, two round drums bulging at the back with a strap
running over the back between them, a blue hose loop on each side where barrel and receiver meet, and a dark
raked grip. The side view (frame, trigger guard, grip) is not in the art and is plain on purpose.
All original parts (parts/dea_pistol_*.vox, drawn by parts/src/dea_pistol.py).
"""
RELEASE = True      # done (2026-12-08): grip, HUD-tile frames, casing, handle checked in the model viewer (ledger)


def build(m):
    m.part('dea_pistol_barrel')
    m.part('dea_pistol_receiver')
    m.part('dea_pistol_grip')
    m.glow((23, 28), (1, 3), (3, 6))
    m.glow((0, 0), (0, 0), (5, 5))
    m.mark('grip', x=(28, 40), y=(-2, 2), z=(13, 25))
    m.mark('trigger', x=(25, 26), z=(12, 14))
    m.mark('muzzle', x=(0, 2), z=(2, 8))
    m.option(flash_colours=((235, 255, 190), (120, 220, 60)))
    # HUD (weapons_hud.CON draw_dea_weapons, PISTOL_WEAPON): 21970 idle, 21971 shot, 21972-21983 the reload with the
    # gun turned and a cell clipped in by the free hand: nothing on the gun moves, every tile is `rest`.
    from importlib.util import spec_from_file_location as _sffl, module_from_spec as _mfs
    from pathlib import Path as _P
    _s = _sffl('aa_aavox', _P(__file__).with_name('_aavox.py')); A = _mfs(_s); _s.loader.exec_module(A)
    A.animate(m, hud=[(21970, 21972), (21974, 21983)])
