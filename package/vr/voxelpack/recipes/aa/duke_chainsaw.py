"""Alien Armageddon: Duke's chainsaw (HUD 7642-7644, pickup 7641).

The orange-brown "SMART" chainsaw: AA's own pickup voxel (7641_saw_smart, already at Voxel Duke density) used
whole for the guide bar with its chain teeth and logo, the engine block with the starter disc on the left and
the tubular front handle that wraps over the top. Added with kit primitives, as the HUD frames show it from
behind: the rear of the block is cut off square and given a black rear handle (a bar turning down into an upright grip) for the trigger hand (the
pickup voxel has only a tapering tail there), a throttle trigger, the two black caps on the top deck (the big
filler cap and the smaller one left of it) and a dark back plate with a lit rim.
"""

RELEASE = True      # done (2026-12-08): own voxel at full resolution, rear handle, HUD tiles mapped
AAVOX = '7641_saw_smart'   # built from AA's own voxel (this recipe's build() pastes it): no sprite trace

import numpy as np


def _solidify(m):
    """AA's voxel is a shell: fill its inside (colour of the nearest stored voxel) so it can be cut."""
    from scipy import ndimage
    from kvx import fill_solid
    solid = fill_solid(m.occ)
    new = solid & ~m.occ
    _, ind = ndimage.distance_transform_edt(~m.occ, return_indices=True)
    m.rgb[new] = m.rgb[tuple(i[new] for i in ind)]
    m.mat[new] = -1
    m.occ |= new


def build(m):
    m.aa('7641_saw_smart', at=(0, -13, 0), note='the whole pickup voxel')
    _solidify(m)
    # square the tail off behind the engine block and close it with a dark plate
    m.box((69, 80), (-14, 13), (0, 24), None)
    m.material('sawbrown', [35, 37, 39, 41, 43, 45, 48])
    m.paint((68, 68), (-9, 11), (8, 22), 'sawbrown', shade=1)
    m.paint((68, 68), (-6, 8), (11, 19), 'black', shade=1)
    # rear handle: a black bar out of the top of the back plate turning down into an upright grip, 5 wide, open
    # below so the whole hand fits behind the block
    m.box((69, 79), (0, 2), (8, 10), 'rubber')
    m.box((69, 78), (-1, 3), (9, 9), 'rubber')
    m.box((75, 79), (0, 2), (8, 25), 'rubber')
    m.box((76, 78), (-1, 3), (9, 25), 'rubber')
    m.paint((79, 79), (0, 2), (9, 25), 'rubber', shade=5)
    for z in (13, 15, 17, 19, 21, 23):
        m.paint((76, 78), (-1, 3), (z, z), 'rubber', shade=0)
    m.paint((75, 79), (-1, 3), (25, 25), 'gunmetal', shade=3)
    m.box((73, 74), (1, 1), (11, 13), 'steel', shade=4)                       # throttle trigger
    # the two caps on the top deck (HUD 7642)
    m.cyl('z', (61, -2), 3.2, (2, 6), 'black')
    m.cyl('z', (61, -2), 2.2, (1, 1), 'gunmetal', shade=3)
    m.paint((60, 62), (-3, -1), (1, 1), 'sawbrown', shade=4)
    m.cyl('z', (57, 6), 1.9, (3, 6), 'black')
    m.paint((57, 57), (6, 6), (3, 3), 'gunmetal', shade=5)
    m.mark('grip', x=(75, 79), y=(-1, 3), z=(12, 24))
    m.mark('trigger', x=(73, 74), z=(11, 13))
    m.mark('muzzle', x=(0, 3))
    m.mark('support', x=(50, 53), z=(0, 2))
    m.option(flash=False)
    # HUD 7642-7644 (DUKESAWSTART, sawpic cycles while it runs: the chain's teeth move along the bar; drawn the same
    # in voxels at this size): all at rest; the hands never move. No casing.
    from importlib.util import spec_from_file_location as _sffl, module_from_spec as _mfs
    from pathlib import Path as _P
    _s = _sffl('aa_aavox', _P(__file__).with_name('_aavox.py')); A = _mfs(_s); _s.loader.exec_module(A)
    A.animate(m, hud=[(7642, 7644)])
