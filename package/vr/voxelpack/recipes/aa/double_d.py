"""Alien Armageddon: the Double D grenade launchers (family double_d; HUD 7780-7785, pickup 7790).

One of the pair, as each hand holds it in the HUD frames: a boxy black launcher with the pale barrel showing
through a window in its top, a vented nose with a red hooked sight, a stepped receiver, a side saddle of three
fat grenade shells on its left (tan noses forward, brass-ringed bases toward the player) and a knurled grey
pistol grip. All original parts (parts/double_d_*.vox, drawn by parts/src/double_d.py). AA's pickup voxel
(7790_grenade_launchers) is not used: it is the pair lying on their sides, tied by a bar, with stub handles
sticking out sideways, which cannot be held. PAIR = True adds the second launcher (mirrored, on a yoke) for a
twin model; the hold is always the right-hand launcher's grip.
"""

AAVOX = '7790_grenade_launchers'   # AA's own pickup voxel (recipes/aa/_aavox.py); by_hand() without the AA install
RELEASE = True      # done (2026-12-08): grip, HUD-tile frames, casing, handle checked in the model viewer (ledger)
from importlib.util import spec_from_file_location as _sffl, module_from_spec as _mfs
from pathlib import Path as _P
_s = _sffl('aa_aavox', _P(__file__).with_name('_aavox.py')); A = _mfs(_s); _s.loader.exec_module(A)


PAIR = False
GAP = 24                                                  # distance between the two launchers' centre lines


def by_hand(m):
    m.part('double_d_launcher')
    m.part('double_d_shells')
    if PAIR:
        m.part('double_d_launcher', at=(0, GAP, 0))
        m.part('double_d_shells', at=(0, GAP, 0))
        m.box((30, 32), (4, GAP - 4), (3, 5), 'gunmetal')
    m.glow((3, 5), (0, 0), (-3, -1))                                     # the red sight is a lit fibre
    m.mark('grip', x=(40, 48), y=(-3, 3), z=(11, 21))
    m.mark('trigger', x=(34, 35), z=(10, 12))
    m.mark('muzzle', x=(0, 2), y=(-3, 3), z=(1, 7))
    m.mark('support', x=(10, 24), y=(-3, 3), z=(7, 12))
    m.option(flash_colours=((255, 240, 180), (255, 120, 30)))


def build(m):
    # AA's own pickup voxel (112 x 70 x 25): Shelly's Double D, two launchers side by side (centred on y +15 / -15)
    # joined by a cross bar (x 57-62), each with a shell pod sticking out on its outer side (x 44-62) and a raked rear
    # handle (x 100-110, z 8-24): the trigger hand takes the right launcher's handle, the off hand the left one's
    # (HUD 7780 draws each launcher in its own hand).
    # HUD (weapons_hud.CON, Shelly's DEVISTATOR_WEAPON): 7780 idle, 7781 shot, 7782 / 7783 the shells turn on to the
    # next (both launchers use the same tiles). Frames fire_05 / fire_06: each pod turns 45 / 90 degrees about its
    # launcher's bore; the hands never move. No casing (rockets).
    turn = lambda d: {'pod_l': dict(rot=('x', d, (53.0, 15.0, 11.0))), 'pod_r': dict(rot=('x', -d, (53.0, -15.0, 11.0)))}
    if not A.aavox(m, AAVOX,
                   marks=dict(grip=dict(x=(100, 110), y=(-18, -12), z=(9, 24)), trigger=dict(x=(97, 99), z=(12, 16)),
                              support=dict(x=(100, 110), y=(12, 18), z=(9, 24)), muzzle=dict(x=(0, 2), z=(4, 15))),
                   grip_axis=(0.45, 1.0), support_hold=dict(kind='peg'),
                   note='two launchers side by side: each hand on its own rear handle, level with the other (HUD 7780)',
                   parts=[('pod_l', (44, 62), (23, 36), (0, 24)), ('pod_r', (44, 62), (-36, -23), (0, 24))],
                   hud=[(7780, 7783)],
                   frames=[(7782, 7782, 5), (7783, 7783, 6)],
                   poses={5: turn(45), 6: turn(90)}):
        by_hand(m)
