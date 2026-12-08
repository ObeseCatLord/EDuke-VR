"""Shared by the Alien Armageddon recipes that are built from AA's OWN pickup voxels (the user's rule, as Ion Fury's:
voxels/AA_voxels/*.kvx of the player's install, read at build time; never shipped). A recipe says
`AAVOX = '<kvx name>'` (build_recipes then skips the sprite trace for it when the AA install is there) and its build()
calls `aavox(m, ...)`; without the install the recipe's hand-modelled `by_hand(m)` is used.

The KVX files follow the kit's convention (x from the muzzle, y to the left, z down). Marks are in the pasted voxel's
own coordinates (y centred on 0). The grip is found as the sprite trace finds it (the rearmost part hanging below the
body) unless `marks` sets it; `marks` = {'grip': dict(x=, z=[, y=]), 'support': ... or None, 'trigger': ..., ...}
(a hand-set grip skips the automatic support: give `support` too, or None).

Per-HUD-tile animation (as Ion Fury's, recipes/fury/_gun.py): `hud` = [(first, last), ...] every HUD tile of the
family (all shown as `rest`), `frames` = [(first, last, N), ...] the tiles that show a moving part away from rest
(model frame fire_NN; later lines win), `poses` = {N: {part: key}} (Model.animate keys), `parts` = [(group, x, y,
z)] boxes of the pasted voxels that move. N is never a contract flash / motion frame (1-3): use 5 and up. Recorded
as the option `hud_frames` (non-overlapping (first, last, frame) ranges); build_recipes copies it into the AA
record and build_vr_def.py writes them into the AA HUD-tile map (`tile model fire_NN`)."""
import numpy as np

_ORG = np.array([96, 80, 96])


def _side(m):
    occ = m.occ
    idx = np.argwhere(occ) - _ORG
    return idx


_ARRS = ('occ', 'mat', 'fix', 'rgb', 'glowm', 'grp')


def _box_idx(m, x, y, z):
    g = m._grid(x, y, z) + _ORG
    ok = ((g >= 0) & (g < np.array(m.occ.shape))).all(1)
    g = g[ok]
    return g[m.occ[tuple(g.T)]]


def move(m, x, y, z, d, copy=False):
    """Move (or copy) the voxels of a box of the model by d = (dx, dy, dz) voxels: a stock set out beside the
    forearm, a part lowered. Every per-voxel array moves with them."""
    src = _box_idx(m, x, y, z)
    if not len(src):
        return 0
    vals = {a: getattr(m, a)[tuple(src.T)].copy() for a in _ARRS}
    if not copy:
        m.occ[tuple(src.T)] = False
        m.glowm[tuple(src.T)] = False
    dst = src + np.asarray(d, int)
    for a in _ARRS:
        getattr(m, a)[tuple(dst.T)] = vals[a]
    return len(src)


def fill_like(m, x, y, z, src, shape=None):
    """New voxels in a box (or where shape(x, y, z) is true for the box's model coordinates) coloured like the
    pasted voxel: the colours of the `src` box (x, y, z ranges of existing voxels) tiled over the new box, so a
    handle or bar added to an AA voxel carries the voxel's own texture (baked colours, no speckle of its own)."""
    sx, sy, sz = (np.arange(a, b + 1) for a, b in src)
    cols = {}
    for i in sx:
        for j in sy:
            for k in sz:
                q = (i + _ORG[0], j + _ORG[1], k + _ORG[2])
                if m.occ[q]:
                    cols.setdefault((i - sx[0], k - sz[0]), []).append(q)
    if not cols:
        raise ValueError('fill_like: no voxels in the source box')
    g = m._grid(x, y, z)
    keys = sorted(cols)
    n = 0
    for p in g:
        if shape is not None and not shape(*p):
            continue
        key = ((p[0] - x[0]) % len(sx), (p[2] - z[0]) % len(sz))
        if key not in cols:
            key = min(keys, key=lambda c: abs(c[0] - key[0]) + abs(c[1] - key[1]))
        q = cols[key][0]
        t = tuple(p + _ORG)
        for a in _ARRS:
            getattr(m, a)[t] = getattr(m, a)[q]
        m.grp[t] = m._cur
        m.glowm[t] = False
        n += 1
    m._log('aa_fill', box=[list(x), list(y), list(z)], src=[list(v) for v in src], voxels=n)
    return n


def handle(m, x, z, length, src, rake=0.3, hx=3.5, hy=3.0, y=0.0, trigger=True):
    """A pistol grip added under a body that has none (queue item 4: the fist needs a handle to close on): an oval
    section hx x hy voxels (half-depths along x and y) whose front-top is at (x, y, z), running `length` voxels down
    and `rake` voxels back per voxel of drop, coloured like the voxel's own `src` box (fill_like); a short trigger
    blade ahead of its top. Returns the grip and trigger marks."""
    zs = (int(z), int(z + length))
    cx = lambda zz: x + hx + (zz - z) * rake
    n = fill_like(m, (int(x - 1), int(x + 2 * hx + rake * length + 2)), (int(y - hy - 1), int(y + hy + 1)), zs, src,
                  shape=lambda a, b, c: ((a - cx(c)) / hx) ** 2 + ((b - y) / hy) ** 2 <= 1.0)
    marks = dict(grip=dict(x=(int(x), int(round(cx(z + length) + hx))), y=(int(y - hy), int(y + hy)), z=zs))
    if trigger:
        fill_like(m, (int(x - 3), int(x - 2)), (int(round(y)), int(round(y))), (int(z), int(z + 3)), src)
        marks['trigger'] = dict(x=(int(x - 3), int(x - 2)), z=(int(z), int(z + 3)))
    return marks


def hud_ranges(lines):
    """(first, last, frame) lines, later lines winning, as non-overlapping ranges in tile order."""
    tile = {}
    for a, b, f in lines:
        for t in range(a, b + 1):
            tile[t] = f
    out = []
    for t in sorted(tile):
        if out and out[-1][1] == t - 1 and out[-1][2] == tile[t]:
            out[-1][1] = t
        else:
            out.append([t, t, tile[t]])
    return out


def animate(m, hud=(), frames=(), poses=None):
    """The HUD-tile frames of a family (see the module docstring); usable by recipes that do not paste via aavox."""
    for part in sorted({g for pose in (poses or {}).values() for g in pose}):
        m.animate(part, {n: dict(pose.get(part, {})) for n, pose in poses.items()})
    if hud or frames:
        m.option(hud_frames=hud_ranges([(a, b, 'rest') for a, b in hud] + [(a, b, 'fire_%02d' % n) for a, b, n in frames]))


def aavox(m, kvx, length_m=None, crop=None, downsample=None, marks=None, grip_axis=(0.2, 1.0), hold=None,
          hud=(), frames=(), poses=None, parts=(), note=None, support_hold=None, after=None, at=(0, 0, 0), orient=None, flip=()):
    if getattr(m, 'aa_root', None) is None:
        return False
    try:
        m.aa(kvx, box=crop, downsample=downsample, at=at, orient=orient, flip=flip)
    except ValueError:                           # bigger than the working volume (a bow, a launcher): 2x2x2 blocks
        m.record.pop() if m.record and m.record[-1].get('kind') == 'aa_voxel' else None
        downsample = 2
        m.occ[:] = False
        m.aa(kvx, box=crop, downsample=downsample, at=at, orient=orient, flip=flip)
    # centre across the width: shift so the occupied y range is symmetric about 0
    idx = _side(m)
    y0, y1 = idx[:, 1].min(), idx[:, 1].max()
    if y0 + y1:
        m.occ[:] = False
        m.record.pop()                         # the first paste is replaced by the centred one
        # re-paste centred (Model has no shift; paste again at an offset)
        m.aa(kvx, box=crop, downsample=downsample, at=(at[0], at[1] - int((y0 + y1) // 2), at[2]), orient=orient, flip=flip)
        idx = _side(m)
    x0, z0 = idx[:, 0].min(), idx[:, 2].min()
    X, Z = idx[:, 0].max() - x0 + 1, idx[:, 2].max() - z0 + 1
    marks = dict(marks or {})
    if after:                                    # recipe edits on the pasted voxel (a handle, a cut) before marks / parts
        marks.update(after(m) or {})             # (marks it returns, e.g. handle()'s grip / trigger, are added)
        idx = _side(m)
        x0, z0 = idx[:, 0].min(), idx[:, 2].min()
        X, Z = idx[:, 0].max() - x0 + 1, idx[:, 2].max() - z0 + 1
    for group, x, y, z in parts:
        m.assign(group, x, y, z)
    if 'grip' not in marks:
        low = np.full(X, -1)
        for x, z in zip(idx[:, 0] - x0, idx[:, 2] - z0):
            low[x] = max(low[x], z)
        body = np.median(low[low >= 0])
        hang = low > body + max(2, 0.15 * Z)
        cols = np.nonzero(hang)[0]
        if len(cols):
            runs, start = [], cols[0]
            for a, b in zip(cols[:-1], cols[1:]):
                if b != a + 1:
                    runs.append((start, a)); start = b
            runs.append((start, cols[-1]))
            g0, g1 = runs[-1]
            marks['grip'] = dict(x=(int(g0 + x0), int(g1 + x0)), z=(int(body + z0), int(low[g0:g1 + 1].max() + z0)))
            if len(runs) > 1 and 'support' not in marks:
                s0, s1 = runs[0]
                marks['support'] = dict(x=(int(s0 + x0), int(s1 + x0)), z=(int(body + z0), int(low[s0:s1 + 1].max() + z0)))
        else:
            marks['grip'] = dict(x=(int(x0 + X * 0.72), int(x0 + X - 1)), z=(int(z0 + Z * 0.3), int(z0 + Z - 1)))
    if 'muzzle' not in marks:
        marks['muzzle'] = dict(x=(int(x0), int(x0) + 2))
    for k, b in marks.items():
        if b is not None:
            m.mark(k, **b)
    opt = dict(grip_axis=grip_axis)
    if length_m:
        opt['length_m'] = length_m
    if hold is not None:
        opt['hold'] = hold
    if note:
        opt['hold_note'] = note
    if support_hold is not None:
        opt['support_hold'] = support_hold
    m.option(**opt)
    animate(m, hud, frames, poses)
    return True


def trace(m, tile, parts, flip=False, down=1):
    """A family with no AA voxel (the user's rule: the pickup sprite traced where AA has no voxel): AA's pickup sprite
    `tile` (read from the player's install, cropped to its opaque pixels) traced by Model.trace with the recipe's
    hand-set cross-sections `parts` (in the cropped sprite's pixels; flip=True for a sprite whose muzzle is on the
    right). The recipe says `AATRACE = tile` so build_recipes skips the generic auto trace. False without the AA
    install (the recipe's by_hand() is used then). down=N: the sprite subsampled N:1 (the pixel at each N x N block's
    centre) for a sprite drawn far finer than the pack's density (a 70-pixel ball the size of a fist)."""
    if getattr(m, 'aa_root', None) is None:
        return False
    import aaart
    art = aaart.Art(m.aa_root)
    img = art.tile(tile)
    if img is None:
        return False
    op = img != 255
    ys, xs = np.nonzero(op)
    m.palette = art.palette
    img = img[ys.min():ys.max() + 1, xs.min():xs.max() + 1]
    if down > 1:
        img = img[down // 2::down, down // 2::down]
    m.tiles = {tile: img}
    return m.trace(tile, parts, flip=flip)


def paste_scaled(m, name, up, down, at=(0, 0, 0), box=None, orient=None, flip=(), occ_frac=0.45, note=None):
    """AA's own voxel `name` resampled to up/down of its size and pasted at `at` (orient / flip as Model.aa, applied
    before the resampling): for a piece that must sit beside parts drawn at another density (a hilt under a drawn
    blade, a can on a drawn frame, a sleeve under a drawn hood). The voxel is filled solid, each cell repeated `up`
    times, then down^3 blocks become one voxel (solid when >= occ_frac full; colour = the block's commonest surface
    colour; AA's magenta marker colour takes its neighbour's). Returns the pasted size. False without the install."""
    if getattr(m, 'aa_root', None) is None:
        return False
    from pathlib import Path
    from scipy import ndimage
    from kitbash import Piece
    from kvx import fill_solid
    from voxmodel import Shape
    p = Piece(Path(m.aa_root) / 'voxels' / 'AA_voxels', name, box=[tuple(b) for b in box] if box else None)
    if orient or flip:
        p.orient(['xyz'.index(c) for c in orient] if orient else (0, 1, 2), flip)
    c = p.rgb.astype(int)
    bad = p.occ & (c[..., 0] > 180) & (c[..., 1] < 80) & (c[..., 2] > 180)
    good = p.occ & ~bad
    _, ind = ndimage.distance_transform_edt(~good, return_indices=True)
    rgb = p.rgb[tuple(ind)]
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
           ops=[f'orient {orient} flip {tuple(flip)}', f'resample x{up}/{down} (solid fill, occupancy >= {occ_frac}, majority colour)'],
           recolour=None, note=note, voxels=int(occ.sum()), credit="Alien Armageddon 5.66 (the player's install; never redistributed)")
    return X, Y, Z
