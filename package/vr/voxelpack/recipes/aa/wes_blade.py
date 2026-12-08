"""Alien Armageddon: Wes's blade, the Daywalker sword (HUD 19458-19463, pickup 19674).

A long straight double-edged sword held by its hilt: a bright silver blade of diamond section (edges up and
down, flats to the sides) with a white ridge, a little wider at the base, a round guard collar, a black handle
banded with steel rings like the pickup shows, and a pommel cap. The blue blade of HUD 19459 / 19461 / 19463 is
the charged state and is not modelled. All original parts (parts/wes_blade_*.vox, drawn by
parts/src/wes_blade.py); nothing from AA's voxel (255 voxels long, 2.5x finer than Voxel Duke) or Voxel Duke.
"""

AAVOX = '19674_daywalker_sword'   # AA's own pickup voxel (recipes/aa/_aavox.py); by_hand() without the AA install
RELEASE = True      # done (2026-12-08): grip, HUD-tile frames, casing, handle checked in the model viewer (ledger)
from importlib.util import spec_from_file_location as _sffl, module_from_spec as _mfs
from pathlib import Path as _P
_s = _sffl('aa_aavox', _P(__file__).with_name('_aavox.py')); A = _mfs(_s); _s.loader.exec_module(A)



def by_hand(m):
    m.part('wes_blade_blade')
    m.part('wes_blade_hilt')
    m.mark('grip', x=(84, 104), y=(-3, 3), z=(-3, 3))
    m.mark('muzzle', x=(0, 2))
    m.option(flash=False)


def build(m):
    # AA's own pickup voxel 19674_daywalker_sword (255 x 11 x 11): the blade x 0-196, the guard x 197-200, the banded
    # handle x 201-254. The fist on the handle by the guard; the off hand behind it toward the pommel (HUD 19456 /
    # 19460 hold it two-handed), so the support is behind the grip (hold_note). Pitched 50 degrees point-up so the
    # handle lies in the fist like a raked grip, the blade forward and up as HUD 19458 carries it.
    # HUD 19456-19465: strikes and the charged (blue) blade (19466 / 19467 are the kick); nothing on the sword moves.
    if not A.aavox(m, AAVOX,
                   marks=dict(grip=dict(x=(202, 226), y=(-4, 4), z=(1, 9)), support=dict(x=(230, 252), y=(-4, 4), z=(1, 9)),
                              muzzle=dict(x=(0, 2))),
                   grip_axis=None, support_hold=dict(kind='peg'),
                   note='a sword: the fist by the guard, the off hand behind it on the hilt (HUD 19456 / 19460)',
                   hud=[(19456, 19465)]):
        return by_hand(m)
    m.option(pitch_deg=-50.0, flash=False)
