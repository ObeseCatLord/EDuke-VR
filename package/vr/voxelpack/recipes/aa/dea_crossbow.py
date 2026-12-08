"""Alien Armageddon Dea's crossbow (HUD 22253-22258, pickup 22251).

An orange sci-fi crossbow carried with its limbs folded back along the body (HUD 22253 / 22258; they swing
out only while it fires): pale blue rail ends at the front, a dark bolt channel between them, the tall
orange sight hood on top with the dark round eyepiece drum behind it that fills the middle of the HUD
frames, a lit yellow lamp on the spine, a dark grip with a ring guard under the rear.
The body is AA's own pickup voxel (22251_deaxbow) at two thirds of its resolution (AA's voxel is 1.5x as
fine as Voxel Duke's long guns). Drawn with kit primitives in this recipe: the sight hood and the eyepiece
drum (the pickup voxel only has a low hump there), the grip, trigger and ring guard (lost in the
resampling), the lamp. Nothing from Voxel Duke, no part files.
"""

AAVOX = '22251_deaxbow'   # AA's own pickup voxel (recipes/aa/_aavox.py); by_hand() without the AA install
RELEASE = True      # done (2026-12-08): grip, HUD-tile frames, casing, handle checked in the model viewer (ledger)
from importlib.util import spec_from_file_location as _sffl, module_from_spec as _mfs
from pathlib import Path as _P
_s = _sffl('aa_aavox', _P(__file__).with_name('_aavox.py')); A = _mfs(_s); _s.loader.exec_module(A)


# The automatic trace (build_recipes.auto_trace_aa) took the shoulder stock / a magazine for the grip: the
# trigger hand's grip (and the off hand's support) set by hand, in the traced sprite's pixels
AUTO_MARKS = dict(grip=dict(x=(100, 110), z=(22, 34)))
from pathlib import Path
import numpy as np


def aa_two_thirds(m, name, at):
    """AA's voxel at 2/3 resolution (every voxel doubled, then 3x3x3 blocks -> one voxel). The kit's own
    `downsample=` only takes whole factors: 1 leaves this voxel finer than Voxel Duke's long guns, 2 coarser
    than its launchers."""
    from scipy import ndimage
    from kitbash import Piece
    from kvx import fill_solid
    from voxmodel import Shape
    p = Piece(Path(m.aa_root) / 'voxels' / 'AA_voxels', name)
    c = p.rgb.astype(int)
    bad = p.occ & (c[..., 0] > 180) & (c[..., 1] < 80) & (c[..., 2] > 180)      # AA's editor marker colour
    solid = fill_solid(p.occ)
    _, ind = ndimage.distance_transform_edt(~(p.occ & ~bad), return_indices=True)
    p.rgb = np.where((solid & ~(p.occ & ~bad))[..., None], p.rgb[tuple(ind)], p.rgb)
    p.occ = solid
    for ax in range(3):
        p.occ, p.rgb = np.repeat(p.occ, 2, axis=ax), np.repeat(p.rgb, 2, axis=ax)
    p.downsample(3, occ_frac=0.45)
    sh = Shape(p.occ.shape)
    sh.occ, sh.rgb = p.occ.copy(), p.rgb
    m._paste(sh, at)
    m._log('aa_voxel', file=f'voxels/AA_voxels/{name}.kvx', box=None, at=list(at),
           ops=['doubled, then ' + p.log['ops'][-1]], voxels=int(p.occ.sum()),
           credit='Alien Armageddon 5.66 (the player\'s install; never redistributed)')
    return p.occ.shape


CY = -0.5                                             # the model is 24 voxels wide: y -12 .. 11


def by_hand(m):
    m.material('hood', [136, 139, 141, 143, 208, 211, 213])           # dark red shadow -> the body's orange
    aa_two_thirds(m, '22251_deaxbow', (0, -12, 0))
    # sight hood (HUD 22253): a tall wedge, sloped at the front, a dark slot in its rear face
    for x in range(38, 51):
        top = max(-6, 2 - (x - 38))
        m.box((x, x), (-3, 2), (top, 3), 'hood')
    m.box((40, 50), (-4, 3), (1, 3), 'hood')
    m.paint((50, 50), (-2, 1), (-4, 0), 'black', shade=1)
    m.paint((44, 50), (-3, 2), (-6, -6), 'hood', shade=6)
    # eyepiece drum behind it: dark, round, a paler ring and a dark glass in its rear face
    m.cyl('x', (CY, -0.5), 3.1, (51, 58), 'gunmetal')
    m.cyl('x', (CY, -0.5), 3.1, (58, 58), 'gunmetal', shade=5)
    m.cyl('x', (CY, -0.5), 2.1, (58, 58), 'black', shade=1)
    m.cyl('x', (CY, -0.5), 3.1, (53, 53), 'black', shade=1)
    m.box((51, 58), (-2, 1), (3, 3), 'gunmetal')                       # its saddle
    # lamp on the spine
    m.material('lamp', [151, 153, 155, 157, 158, 159, 159])
    m.box((64, 65), (-1, 0), (5, 5), 'lamp', shade=6)
    m.glow_material('lamp')
    # grip, ring guard and trigger
    m.box((66, 86), (-12, 11), (17, 24), None)
    m.box((67, 73), (-1, 0), (15, 20), 'gunmetal')
    m.box((68, 72), (-1, 0), (15, 19), None)
    m.box((71, 71), (-1, 0), (15, 17), 'steel', shade=5)
    for z in range(15, 25):
        x0 = 73 + int((z - 15) * 0.3)
        m.box((x0, x0 + 5), (-2, 1), (z, z), 'gunmetal')
    for z in (17, 19, 21, 23):
        m.paint((73, 82), (-2, -2), (z, z), 'black', shade=1)
        m.paint((73, 82), (1, 1), (z, z), 'black', shade=1)
    m.mark('grip', x=(73, 81), y=(-2, 1), z=(16, 24))
    m.mark('trigger', x=(71, 71), z=(15, 17))
    m.mark('muzzle', x=(0, 3), y=(-3, 2), z=(8, 15))
    m.mark('support', x=(28, 44), y=(-4, 3), z=(18, 23))
    m.option(flash_colours=((235, 245, 255), (110, 170, 255)))


def build(m):
    # AA's pickup voxel 22251_deaxbow (131 x 36 x 37): the folded bow arms (white / blue) lie along the fore-body
    # (x 3-34, |y| 9-18), the pistol grip hangs under the rear (x 104-117, z 26-36).
    # HUD (weapons_hud.CON, Dea, SHOTGUN_WEAPON with gotDB): 22253 idle (arms folded), 22254-22257 the arms swing
    # out to the sides as it is drawn and fired (counters 2-17), back to 22253. Frames fire_05..08: each arm turns
    # out about its root (x 34) by 25 / 50 / 75 / 90 degrees; the hands never move. No casing (bolts).
    turn = lambda d: {'arm_l': dict(rot=('z', -d, (34.0, 13.0, 18.0))), 'arm_r': dict(rot=('z', d, (34.0, -13.0, 18.0)))}
    if not A.aavox(m, AAVOX,
                   marks=dict(grip=dict(x=(104, 117), y=(-4, 4), z=(25, 36)), trigger=dict(x=(100, 103), z=(26, 30)),
                              support=dict(x=(38, 48), y=(-6, 6), z=(28, 35)), muzzle=dict(x=(0, 2), z=(12, 23))),
                   grip_axis=(0.25, 1.0),
                   parts=[('arm_l', (3, 34), (9, 18), (10, 26)), ('arm_r', (3, 34), (-18, -9), (10, 26))],
                   hud=[(22253, 22257)],
                   frames=[(22254, 22254, 5), (22255, 22255, 6), (22256, 22256, 7), (22257, 22257, 8)],
                   poses={5: turn(25), 6: turn(50), 7: turn(75), 8: turn(90)}):
        by_hand(m)
