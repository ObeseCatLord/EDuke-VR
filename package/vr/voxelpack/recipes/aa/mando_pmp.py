"""Alien Armageddon: Mando's PMP shotgun (HUD 20656-20661, pickup 20655).

A sci-fi pump shotgun as the HUD frames show it from behind: a riveted grey shroud along the top, a blue band
of slotted windows under its lip, a white muzzle block, a humped blue rear housing with a red mark, a black
butt tube, and under them a dark body with a ribbed pale pump and a skeleton pistol-grip stock. All original
parts (parts/aa_pmp_*.vox, drawn by parts/src/aa_pmp.py); AA's pickup voxel mando_sg (a 10-voxel slab) was
used as reference only; nothing from Voxel Duke.
"""

AAVOX = 'mando_sg'   # AA's own pickup voxel (recipes/aa/_aavox.py); by_hand() without the AA install
RELEASE = True      # done (2026-12-08): grip, HUD-tile frames, casing, handle checked in the model viewer (ledger)
from importlib.util import spec_from_file_location as _sffl, module_from_spec as _mfs
from pathlib import Path as _P
_s = _sffl('aa_aavox', _P(__file__).with_name('_aavox.py')); A = _mfs(_s); _s.loader.exec_module(A)



def by_hand(m):
    m.part('aa_pmp_lower')
    m.part('aa_pmp_upper')
    m.glow((54, 58), (-4, 4), (3, 5))
    m.mark('grip', x=(51, 60), y=(-2, 2), z=(12, 21))
    m.mark('trigger', x=(47, 48), z=(12, 13))
    m.mark('muzzle', x=(0, 2), z=(3, 7))
    m.mark('support', x=(17, 33), z=(8, 14))
    m.option(flash_colours=((255, 240, 220), (255, 120, 60)))


def build(m):
    # AA's own pickup voxel (120 x 10 x 34): the grip hangs behind the trigger (x 73-83, z 22-33), the thumbhole
    # stock behind it, the lower tube under the barrel where the off hand cradles it.
    # HUD (weapons_hud.CON draw_mando_weapons, SHOTGUN_WEAPON): 20656 idle, 20657 shot, 20658-20660 the reload tilt
    # (the whole gun turns; nothing on it moves in those tiles), 20666-20670 their lit overlays: every tile `rest`.
    if not A.aavox(m, AAVOX,
                   marks=dict(grip=dict(x=(73, 83), y=(-4, 4), z=(21, 33)), trigger=dict(x=(68, 71), z=(20, 24)),
                              support=dict(x=(25, 55), y=(-4, 4), z=(14, 20)), muzzle=dict(x=(0, 2), z=(3, 12)),
                              casing=dict(x=(55, 65), y=(-5, -4), z=(3, 8))),
                   grip_axis=(0.3, 1.0), support_hold=dict(kind='cradle'), hud=[(20656, 20660), (20666, 20670)]):
        by_hand(m)
