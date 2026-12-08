"""Alien Armageddon Mando's drum launcher (HUD 21206-21211, pickup 21205; AA voxel mando_rpg as the measure).

A black slotted handguard with a rail, the front sight and an open muzzle, a tan vertical foregrip, the big
steel drum with orange rims that fills the left of the HUD frames (chamber mouths on its front face, the blue
wedge on top), a steel receiver with the dark port on its top left and a rear sight block, tan strips, and
the tan raked pistol grip and skeleton stock. All original parts (parts/mando_rpg_*.vox, drawn by
parts/src/mando_rpg.py); nothing pasted from AA's voxel or Voxel Duke.
"""

AAVOX = 'mando_rpg'   # AA's own pickup voxel (recipes/aa/_aavox.py); by_hand() without the AA install
RELEASE = True      # done (2026-12-08): grip, HUD-tile frames, casing, handle checked in the model viewer (ledger)
from importlib.util import spec_from_file_location as _sffl, module_from_spec as _mfs
from pathlib import Path as _P
_s = _sffl('aa_aavox', _P(__file__).with_name('_aavox.py')); A = _mfs(_s); _s.loader.exec_module(A)


# The automatic trace (build_recipes.auto_trace_aa) took the shoulder stock / a magazine for the grip: the
# trigger hand's grip (and the off hand's support) set by hand, in the traced sprite's pixels
AUTO_MARKS = dict(grip=dict(x=(74, 84), z=(30, 46)), support=dict(x=(10, 18), z=(26, 44)))


def by_hand(m):
    m.part('mando_rpg_drum')
    m.part('mando_rpg_front')
    m.part('mando_rpg_receiver')
    m.part('mando_rpg_stock')
    m.mark('grip', x=(45, 53), y=(-2, 2), z=(11, 21))
    m.mark('trigger', x=(41, 42), z=(11, 13))
    m.mark('muzzle', x=(0, 2), z=(4, 10))
    m.mark('support', x=(6, 10), z=(14, 23))
    m.option(flash_colours=((255, 255, 255), (255, 200, 120)))


def build(m):
    # AA's own pickup voxel (124 x 34 x 47), a revolving grenade launcher: the orange fore grip (x 10-17, the off
    # hand), the six-shot drum (x 33-64, round the axis y 0 / z 21), the orange pistol grip x 72-86 behind it, the
    # stock (not a grip).
    # HUD (weapons_hud.CON draw_mando_weapons, RPG_WEAPON): 21206 idle, 21207 shot (counters 3-6), 21208 / 21209 the
    # reload (17-21 / 22-26). Frames: fire_05 the drum on half a chamber (21207), fire_06 / 07 turned on as rounds go
    # in (21208 / 21209); the hands never move. No casing.
    drum = lambda d: {'drum': dict(rot=('x', d, (48.5, 0.5, 21.0)))}
    if not A.aavox(m, AAVOX,
                   marks=dict(grip=dict(x=(73, 85), y=(-4, 4), z=(26, 44)), trigger=dict(x=(68, 71), z=(25, 30)),
                              support=dict(x=(10, 17), y=(-4, 4), z=(21, 40)), muzzle=dict(x=(0, 2), z=(4, 22))),
                   grip_axis=(0.3, 1.0), support_hold=dict(kind='peg'),
                   parts=[('drum', (33, 64), (-17, 18), (0, 43))],
                   hud=[(21206, 21209)], frames=[(21207, 21207, 5), (21208, 21208, 6), (21209, 21209, 7)],
                   poses={5: drum(30.0), 6: drum(45.0), 7: drum(60.0)}):
        by_hand(m)
