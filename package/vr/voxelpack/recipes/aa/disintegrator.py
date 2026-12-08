"""Alien Armageddon: the Mandalorian disintegrator rifle (family disintegrator; HUD 21190-21197, pickup voxel
21188_mando_desintegr).

A long chrome-and-black rifle: a slim barrel in a silver shroud with orange chevrons, a hooded sight box whose
blue screen faces the shooter with a small blue readout under it, an orange heating coil on the flank, a big
chrome reactor sphere with a lit orange band, a skeleton stock. The body is AA's own pickup voxel resampled to
3/5 of its size (Voxel Duke density); rebuilt by hand with kit primitives: the round barrel and muzzle collar,
the lit sight screen and readout, the lit orange chevrons, coil and sphere band, the pistol grip (wide enough
for a hand), trigger guard and trigger. Nothing from Voxel Duke.
Since 2026-12-08 build() pastes AA's voxel at FULL resolution with hand-set marks; the resampled body above is
kept as resampled() for reference.
"""

RELEASE = True      # done (2026-12-08): AA's voxel at full resolution, grip, HUD-tile map checked in the model viewer
AAVOX = '21188_mando_desintegr'   # built from AA's own voxel (this recipe's build() pastes it): no sprite trace
from importlib.util import spec_from_file_location as _sffl, module_from_spec as _mfs
from pathlib import Path as _P
_s = _sffl('aa_aavox', _P(__file__).with_name('_aavox.py')); A = _mfs(_s); _s.loader.exec_module(A)



def _aa_scaled(m, name, up, down, at=(0, 0, 0), box=None, occ_frac=0.45, note=None):
    """Paste AA's own voxel `name` resampled to up/down of its size (m.aa only offers whole-number
    downsampling): the voxel is filled solid, every cell repeated `up` times, then down^3 blocks become one
    voxel (solid when >= occ_frac full; colour = the block's most common surface colour). AA's editor marker
    colour (magenta) takes its neighbour's colour. Returns the pasted size."""
    from pathlib import Path
    import numpy as np
    from scipy import ndimage
    from kitbash import Piece
    from kvx import fill_solid
    from voxmodel import Shape
    p = Piece(Path(m.aa_root) / 'voxels' / 'AA_voxels', name, box=[tuple(b) for b in box] if box else None)
    c = p.rgb.astype(int)
    bad = p.occ & (c[..., 0] > 180) & (c[..., 1] < 80) & (c[..., 2] > 180)
    good = p.occ & ~bad
    _, ind = ndimage.distance_transform_edt(~good, return_indices=True)
    rgb = p.rgb[tuple(ind)]                               # every cell: the nearest real surface colour
    solid = fill_solid(p.occ)
    for ax in range(3):
        solid, rgb = np.repeat(solid, up, ax), np.repeat(rgb, up, ax)
    pads = [(0, (-n) % down) for n in solid.shape]
    solid, rgb = np.pad(solid, pads), np.pad(rgb, pads + [(0, 0)])
    X, Y, Z = (n // down for n in solid.shape)
    ob = solid.reshape(X, down, Y, down, Z, down).transpose(0, 2, 4, 1, 3, 5).reshape(X, Y, Z, -1)
    cb = rgb.reshape(X, down, Y, down, Z, down, 3).transpose(0, 2, 4, 1, 3, 5, 6).reshape(X, Y, Z, -1, 3)
    occ = ob.mean(-1) >= occ_frac
    key = cb[..., 0].astype(np.int32) * 65536 + cb[..., 1].astype(np.int32) * 256 + cb[..., 2]
    sh = Shape((X, Y, Z))
    sh.occ = occ
    for i, j, k in np.argwhere(occ):
        v, n = np.unique(key[i, j, k][ob[i, j, k]], return_counts=True)
        best = int(v[np.argmax(n)])
        sh.rgb[i, j, k] = (best >> 16, (best >> 8) & 255, best & 255)
    m._paste(sh, at)
    m._log('aa_voxel', file=f'voxels/AA_voxels/{name}.kvx', box=[list(b) for b in box] if box else None, at=list(at),
           ops=[f'resample x{up}/{down} (solid fill, occupancy >= {occ_frac}, majority colour)'], recolour=None, note=note,
           voxels=int(occ.sum()), credit="Alien Armageddon 5.66 (the player's install; never redistributed)")
    return X, Y, Z


C = 8                                                     # the model's centre line (y)


def resampled(m):
    """The previous model: AA's voxel resampled to Voxel Duke density plus kit primitives (kept for reference)."""
    _aa_scaled(m, '21188_mando_desintegr', 3, 5)
    m.material('dis_lit', [193, 195, 197, 199, 201, 203, 206])
    # barrel: a round tube with a collar and a bore glowing orange
    m.box((0, 13), (0, 16), (7, 16), None)
    m.cyl('x', (C, 11.5), 2.2, (1, 16), 'gunmetal')
    m.cyl('x', (C, 11.5), 3.0, (0, 2), 'black')
    m.cyl('x', (C, 11.5), 3.0, (7, 8), 'black')
    m.cyl('x', (C, 11.5), 1.3, (0, 0), 'dis_lit', shade=3)
    m.glow((0, 0), (C - 1, C + 1), (10, 13))
    # orange chevrons on top of the shroud, lit
    m.decal('top', (20, C - 2), ['o..o'] * 5, {'o': ['dis_lit', 5]})
    m.glow((19, 25), (C - 2, C + 2), (5, 10))
    # heating coil on each flank: lit orange ribs
    m.decal('both', (47, 12), ['o.o.o.o.o.', 'o.o.o.o.o.'], {'o': ['dis_lit', 4]})
    m.glow((47, 56), (0, 3), (12, 13))
    m.glow((47, 56), (13, 16), (12, 13))
    # sight box: blue screen facing the shooter, a small blue readout on the deck behind it
    m.box((55, 56), (C - 2, C + 2), (0, 5), 'black')
    m.box((56, 56), (C - 1, C + 1), (1, 4), 'blue', shade=4)
    m.box((56, 56), (C, C), (2, 3), 'lblue', shade=5)
    m.glow((56, 56), (C - 1, C + 1), (1, 4))
    m.box((58, 61), (C - 2, C + 2), (5, 5), 'black', shade=2)
    m.box((59, 60), (C - 1, C + 1), (5, 5), 'lblue', shade=4)
    m.glow((59, 60), (C - 1, C + 1), (5, 5))
    # the reactor sphere's lit orange band on each side
    for y0, y1 in ((0, 1), (15, 16)):
        m.paint((60, 65), (y0, y1), (12, 13), 'dis_lit', shade=4)
        m.glow((60, 65), (y0, y1), (12, 13))
    # trigger guard and trigger
    m.box((53, 60), (0, 16), (19, 24), None)
    m.box((52, 61), (C - 1, C + 1), (24, 24), 'black', shade=3)
    m.box((52, 52), (C - 1, C + 1), (22, 24), 'black', shade=3)
    m.box((57, 57), (C, C), (19, 21), 'steel')
    m.box((58, 58), (C, C), (21, 21), 'steel')
    # pistol grip: raked, 5 wide with rounded edges
    m.box((59, 72), (0, 16), (19, 31), None)
    for i, z in enumerate(range(19, 31)):
        x0 = 60 + (i + 1) // 3
        m.box((x0 + 1, x0 + 6), (C - 2, C + 2), (z, z), 'gunmetal')
        m.box((x0, x0 + 7), (C - 1, C + 1), (z, z), 'gunmetal')
    for z in (22, 24, 26, 28):
        m.paint((60, 72), (C - 2, C + 2), (z, z), 'black', shade=3, only='gunmetal')
    m.mark('grip', x=(61, 71), y=(C - 2, C + 2), z=(20, 30))
    m.mark('trigger', x=(57, 58), z=(19, 21))
    m.mark('muzzle', x=(0, 2), z=(8, 15))
    m.mark('support', x=(22, 40), z=(16, 21))
    m.option(flash_colours=((255, 245, 210), (255, 140, 30)))


def build(m):
    # AA's own pickup voxel at full resolution (154 x 28 x 52): the long barrel with its underslung tube (x 34-60, z
    # 29-35: the off hand), the round receiver, the raked pistol grip x 101-112 under it with the trigger ahead, the
    # skeleton stock behind. HUD (weapons_hud.CON displaydesintegrator, 21190-21195 the gun idle / charging / firing,
    # 21196 / 21197 the sight brought up): no moving part shows, every tile is the model at rest. No casing (beam).
    if not A.aavox(m, AAVOX,
                   marks=dict(grip=dict(x=(101, 112), y=(-3, 3), z=(35, 50)), trigger=dict(x=(96, 98), z=(33, 37)),
                              support=dict(x=(35, 60), z=(29, 35)), muzzle=dict(x=(0, 2), z=(14, 22))),
                   grip_axis=(0.3, 1.0), support_hold=dict(kind='cradle'), hud=[(21190, 21197)]):
        raise RuntimeError('disintegrator: needs the Alien Armageddon install (AA voxel 21188_mando_desintegr)')
    m.option(flash_colours=((255, 245, 210), (255, 140, 30)))
