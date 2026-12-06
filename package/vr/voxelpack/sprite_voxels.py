#!/usr/bin/env python3
"""Voxels that match a rotating sprite from every direction it was drawn for (EXPERIMENTAL).

python3 -I sprite_voxels.py OUT [grp=DIR or DUKE3D.GRP] [names=newbeast,boss4,tank] [frames=all|idle] [tol=1]

An enemy in Duke Nukem 3D is drawn from 5 (or 7) directions per animation frame, mirrored for the other side:
8 (or 12) views around it. This builds one voxel per animation frame on the player's machine from the player's
own game data, so that the voxel seen from each of those directions shows what the sprite shows:

 1. shape: the visual hull. A voxel is solid when it lies inside the sprite's silhouette in every view (one
    voxel = one sprite pixel; `tol` pixels of slack, because the views of one frame were not drawn from an exact
    model). The views are first registered to each other (a few pixels of shift per view, the one that keeps
    the most volume).
 2. colour: every surface voxel takes the sprite pixel it projects to in the view that sees it most squarely
    (visible there, surface normal closest to that view direction); voxels no view sees take their neighbour's.
 3. check: the voxel is rendered again from each direction and compared with the sprite (silhouette overlap and
    colour agreement), written to OUT/report.json.

Writes OUT/voxels/<name>/<tile>.kvx, OUT/sprite_voxels.def (voxel "..." { tile0 A tile1 B } per frame, the
mapping Voxel Duke uses), OUT/report.json and OUT/compare/<name>/<tile>_<view>.png (sprite | voxel).
Nothing here is original art: the output is the game's sprites in another form. It is built from the player's
data, is for that player only, and is never committed or shipped. Game files are parsed as data only.
"""
import json
import struct
import sys
from pathlib import Path
import numpy as np

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))

# name -> title, actor tile, rotations per frame, [(label, first tile of the frame)]
E4 = {
    'newbeast': dict(title='Protector Drone', tile=4610, views=5, frames=[
        ('stand', 4610), ('think 2', 4615), ('walk 1', 4620), ('walk 2', 4625), ('walk 3', 4630), ('walk 4', 4635),
        ('scratch 1', 4640), ('scratch 2', 4645), ('scratch 3', 4650), ('scream 1', 4660), ('scream 2', 4665),
        ('jump 1', 4690), ('jump 2', 4695), ('fall', 4700), ('hang', 4670)]),
    'boss4': dict(title='Alien Queen', tile=4740, views=5, frames=[
        ('walk 1', 4740), ('walk 2', 4745), ('walk 3', 4750), ('walk 4', 4755), ('about to shoot', 4760),
        ('shoot 1', 4765), ('shoot 2', 4770), ('lay 1', 4790), ('lay 2', 4795), ('lay 3', 4800)]),
    'tank': dict(title='Pig Cop Tank', tile=1975, views=7, frames=[
        ('drive', 1975), ('shoot 1', 1982), ('shoot 2', 1989)]),
}


# ------------------------------------------------------------------ game data (read only)
def read_art(data):
    """{tile: (uint8 [h, w] indices, 255 = transparent, xoffset, yoffset)} of one ART file."""
    base = 8 if data[:8] == b'BUILDART' else 0
    ver, _, start, end = struct.unpack_from('<4i', data, base)
    n = end - start + 1
    if ver != 1 or not 0 < n <= 65536:
        return {}
    sx = np.frombuffer(data, '<i2', n, base + 16)
    sy = np.frombuffer(data, '<i2', n, base + 16 + 2 * n)
    an = np.frombuffer(data, '<u4', n, base + 16 + 4 * n)
    off, out = base + 16 + 8 * n, {}
    for i in range(n):
        size = int(sx[i]) * int(sy[i])
        if size > 0 and off + size <= len(data):
            xo = ((int(an[i]) >> 8) & 255)
            yo = ((int(an[i]) >> 16) & 255)
            out[start + i] = (np.frombuffer(data, np.uint8, size, off).reshape(int(sx[i]), int(sy[i])).T.copy(),
                              xo - 256 if xo > 127 else xo, yo - 256 if yo > 127 else yo)
        off += max(size, 0)
    return out


def load_game(hint=None):
    import refsheet
    grps = refsheet.find_grps(hint)
    grp = grps.get('duke3d.grp')
    if not grp:
        raise SystemExit('sprite_voxels: DUKE3D.GRP not found (grp=PATH)')
    idx = refsheet.grp_index(grp)
    tiles = {}
    for name in sorted(idx):
        if name.endswith('.ART'):
            tiles.update(read_art(refsheet.grp_read(grp, name, idx)))
    pal = np.frombuffer(refsheet.grp_read(grp, 'PALETTE.DAT', idx)[:768], np.uint8).reshape(256, 3).astype(int)
    return tiles, np.clip(pal * 255 // 63, 0, 255).astype(np.uint8), np.clip(pal, 0, 63).astype(np.uint8)


# ------------------------------------------------------------------ views
def views_of(tiles, first, n):
    """[(yaw degrees of the viewer around the actor, 0 = in front, in Build's clockwise sense; index image
    [h, w]; anchor column; anchor row (the floor))]: n drawn views and their mirrors, 2n - 2 in all."""
    total = 2 * n - 2
    out = []
    for j in range(total):
        k = j if j < n else total - j
        if first + k not in tiles:                   # attack frames are drawn from the front half only
            continue
        img, xo, yo = tiles[first + k]
        h, w = img.shape
        cx = w / 2.0 + xo
        if j >= n:
            img, cx = img[:, ::-1], w - cx
        out.append((-360.0 * j / total, img, cx, h + yo))
    return out if len({v[0] for v in out}) >= 3 else None


def project(P, yaw):
    """Model points [n, 3] (x forward, y = Build y, z up) -> (u across the screen, depth toward the viewer)."""
    t = np.radians(yaw)
    return P[:, 0] * np.sin(t) - P[:, 1] * np.cos(t), P[:, 0] * np.cos(t) + P[:, 1] * np.sin(t)


XY = 0.8                                             # sprite pixels per voxel across (see Frame)


class Frame:
    def __init__(self, views, tol=1, miss=0, wide=4):
        from scipy import ndimage
        self.views = views
        w = max(v[1].shape[1] for v in views)
        h = max(v[1].shape[0] for v in views)
        # The game draws a voxel 0.8 sprite pixels wide and deep and 1 high (polymost_voxdraw: xrepeat * 256/320),
        # so the grid is that fine across: 1.25 voxels per sprite pixel.
        self.s = XY
        self.R = int(np.ceil(w / 2 / XY)) + 6
        self.H = h + 8
        n = 2 * self.R
        g = np.stack(np.meshgrid((np.arange(n) - self.R + 0.5) * XY, (np.arange(n) - self.R + 0.5) * XY,
                                 np.arange(self.H) + 0.5, indexing='ij'), -1).reshape(-1, 3)
        self.P, self.shape = g, (n, n, self.H)
        self.masks = [ndimage.binary_dilation(v[1] != 255, iterations=tol) if tol else v[1] != 255 for v in views]
        # miss > 0: a voxel may fall outside up to `miss` views' silhouettes as long as it is within `wide`
        # pixels of every one (the views of a frame disagree: limbs drawn wider in one view than the others allow)
        self.miss = miss
        self.wide = [ndimage.binary_dilation(v[1] != 255, iterations=wide) for v in views] if miss else None
        self.shift = [(0, 0) for _ in views]

    def inside(self, i, shift=None, P=None, wide=False):
        yaw, img, cx, floor = self.views[i]
        du, dz = self.shift[i] if shift is None else shift
        u, _ = project(self.P if P is None else P, yaw)
        col = np.floor(u + cx + du).astype(int)
        row = np.floor(floor - (self.P if P is None else P)[:, 2] + dz).astype(int)
        m = self.wide[i] if wide else self.masks[i]
        ok = (col >= 0) & (col < m.shape[1]) & (row >= 0) & (row < m.shape[0])
        out = np.zeros(len(col), bool)
        out[ok] = m[row[ok], col[ok]]
        return out, col, row, ok

    def hull(self, skip=None, strict=False):
        if strict or not self.miss:
            occ = np.ones(len(self.P), bool)
            for i in range(len(self.views)):
                if i != skip:
                    occ &= self.inside(i)[0]
            return occ
        n = np.zeros(len(self.P), np.int8)
        occ = np.ones(len(self.P), bool)
        for i in range(len(self.views)):
            n += ~self.inside(i)[0]
            occ &= self.inside(i, wide=True)[0]
        return occ & (n <= self.miss)

    def register(self, rounds=2, reach=4):
        """Shift each view by a few pixels to where it agrees best with the others (largest hull)."""
        for _ in range(rounds):
            for i in range(len(self.views)):
                rest = self.hull(skip=i, strict=True)
                P = self.P[rest]
                best, arg = -1, (0, 0)
                for du in range(-reach, reach + 1):
                    for dz in range(-2, 3):
                        s = int(self.inside(i, (du, dz), P)[0].sum()) - 0.5 * (abs(du) + abs(dz))
                        if s > best:
                            best, arg = s, (du, dz)
                self.shift[i] = arg

    def carve(self):
        from scipy import ndimage
        occ = self.hull().reshape(self.shape)
        occ = ndimage.gaussian_filter(occ.astype(np.float32), 0.8) > 0.45       # take the stair-step noise off
        lab, n = ndimage.label(occ)
        if n > 1:                                    # specks cut off by the slack
            size = ndimage.sum(occ, lab, range(1, n + 1))
            occ = np.isin(lab, 1 + np.nonzero(size >= max(4, 0.002 * size.max()))[0])
        return occ

    def march(self, occ, i, pad=0):
        """First voxel each pixel of view i sees: (index image [h, w] of flat voxel ids, -1 = none)."""
        yaw, img, cx, floor = self.views[i]
        du, dz = self.shift[i]
        h, w = img.shape
        t = np.radians(yaw)
        n = occ.shape[0]
        cols, rows = np.meshgrid(np.arange(w), np.arange(h))
        u = cols + 0.5 - cx - du
        z = floor + dz - rows - 0.5
        hit = np.full((h, w), -1, np.int64)
        for d in np.arange(self.R * 1.5 * XY, -self.R * 1.5 * XY, -0.4):     # from the viewer inward
            x = u * np.sin(t) + d * np.cos(t)
            y = -u * np.cos(t) + d * np.sin(t)
            ix, iy, iz = np.floor(x / XY + self.R).astype(int), np.floor(y / XY + self.R).astype(int), np.floor(z).astype(int)
            ok = (ix >= 0) & (ix < n) & (iy >= 0) & (iy < n) & (iz >= 0) & (iz < occ.shape[2]) & (hit < 0)
            flat = (ix * n + iy) * occ.shape[2] + iz
            got = np.zeros((h, w), bool)
            got[ok] = occ.reshape(-1)[flat[ok]]
            hit[got] = flat[got]
        return hit

    def colour(self, occ, sigma=2.5, bonus=(0.0, 0.0), patch=2.0):
        """Palette index per voxel: each surface voxel takes its pixel in ONE view, chosen so that neighbouring
        voxels choose alike (coherent patches): the view that sees that part of the surface most squarely
        (smoothed over `patch` voxels), the straight-on views (front / back, then the sides) preferred by `bonus`."""
        from scipy import ndimage
        f = ndimage.gaussian_filter(occ.astype(float), sigma)
        gx, gy, gz = np.gradient(f)
        nrm = -np.stack([gx, gy, gz], -1)
        nrm /= np.maximum(np.linalg.norm(nrm, axis=-1, keepdims=True), 1e-6)
        surf = occ & ~ndimage.binary_erosion(occ, iterations=2)
        S = np.argwhere(surf)
        P = S + 0.5
        P[:, 0] = (P[:, 0] - self.R) * XY
        P[:, 1] = (P[:, 1] - self.R) * XY
        best = np.full(len(S), -9.0)
        col = np.full(len(S), -1, np.int16)
        order = []
        for i, (yaw, img, cx, floor) in enumerate(self.views):
            hit = self.march(occ, i)
            vis = np.zeros(occ.size, bool)
            vis[hit[hit >= 0]] = True
            vis = ndimage.binary_dilation(vis.reshape(occ.shape), iterations=2) & surf
            t = np.radians(yaw)
            a_ = abs(((yaw + 180) % 360) - 180)
            sc = nrm @ np.array([np.cos(t), np.sin(t), 0.0]) + (bonus[0] if a_ in (0, 180) else bonus[1] if a_ == 90 else 0.0)
            sc = ndimage.gaussian_filter(np.where(vis, sc, -1.5).astype(np.float32), patch)
            du, dz = self.shift[i]
            u, _ = project(P, yaw)
            c = np.floor(u + cx + du).astype(int)
            r = np.floor(floor - P[:, 2] + dz).astype(int)
            ok = (c >= 0) & (c < img.shape[1]) & (r >= 0) & (r < img.shape[0])
            pix = np.full(len(S), 255, np.uint8)
            pix[ok] = img[r[ok], c[ok]]
            # a transparent pixel (the slack): the nearest opaque one of that view
            if (pix == 255).any():
                _, ind = ndimage.distance_transform_edt(img == 255, return_indices=True)
                rr, cc = np.clip(r, 0, img.shape[0] - 1), np.clip(c, 0, img.shape[1] - 1)
                near = img[ind[0][rr, cc], ind[1][rr, cc]]
                pix = np.where(pix == 255, near, pix)
            s_ = sc[tuple(S.T)]
            better = (s_ > best) & (pix != 255)
            best[better] = s_[better]
            col[better] = pix[better]
        out = np.full(occ.shape, -1, np.int16)
        out[tuple(S.T)] = col
        need = occ & (out < 0)
        if need.any() and (out >= 0).any():
            _, ind = ndimage.distance_transform_edt(out < 0, return_indices=True)
            out = np.where(need, out[tuple(ind)], out)
        return np.where(occ, out, -1).astype(np.int16), surf

    def render(self, occ, col, i):
        hit = self.march(occ, i)
        out = np.full(hit.shape, 255, np.uint8)
        out[hit >= 0] = col.reshape(-1)[hit[hit >= 0]]
        return out


def compare(sprite, voxel, pal):
    a, b = sprite != 255, voxel != 255
    both = a & b
    iou = both.sum() / max(1, (a | b).sum())
    d = np.abs(pal[sprite[both]].astype(int) - pal[voxel[both]].astype(int)).mean() if both.any() else 0.0
    same = (np.abs(pal[sprite[both]].astype(int) - pal[voxel[both]].astype(int)).max(1) < 40).mean() if both.any() else 0.0
    return float(iou), float(d), float(same)


# ------------------------------------------------------------------ KVX
def write_kvx(path, col, pal6, pivot):
    """col: int16 [x, y, z] palette index or -1, z DOWN; only surface voxels are stored (with face flags)."""
    occ = col >= 0
    X, Y, Z = occ.shape
    P = np.pad(occ, 1)
    vis = np.zeros(occ.shape, np.uint8)
    for bit, sl in ((1, (slice(0, -2), slice(1, -1), slice(1, -1))), (2, (slice(2, None), slice(1, -1), slice(1, -1))),
                    (4, (slice(1, -1), slice(0, -2), slice(1, -1))), (8, (slice(1, -1), slice(2, None), slice(1, -1))),
                    (16, (slice(1, -1), slice(1, -1), slice(0, -2))), (32, (slice(1, -1), slice(1, -1), slice(2, None)))):
        vis |= (occ & ~P[sl]).astype(np.uint8) * bit
    body = bytearray()
    xoff = [0]
    xyoff = []
    for x in range(X):
        start = len(body)
        offs = [0]
        for y in range(Y):
            z = 0
            while z < Z:
                if vis[x, y, z]:
                    z1 = z
                    while z1 + 1 < Z and vis[x, y, z1 + 1] and z1 + 1 - z < 255:
                        z1 += 1
                    flags = 0
                    for zz in range(z, z1 + 1):
                        flags |= int(vis[x, y, zz])
                    body += bytes([z, z1 - z + 1, flags]) + bytes(int(c) for c in col[x, y, z:z1 + 1])
                    z = z1 + 1
                else:
                    z += 1
            offs.append(len(body) - start)
        xyoff.append(offs)
        xoff.append(len(body))
    head = (X + 1) * 4 + X * (Y + 1) * 2
    data = struct.pack('<6i', X, Y, Z, int(pivot[0] * 256), int(pivot[1] * 256), int(pivot[2] * 256))
    data += struct.pack(f'<{X + 1}i', *[o + head for o in xoff])
    for offs in xyoff:
        data += struct.pack(f'<{Y + 1}H', *offs)
    data += bytes(body)
    Path(path).write_bytes(struct.pack('<i', len(data)) + data + bytes(pal6.astype(np.uint8).reshape(-1)))


def to_kvx(col, order='xyz', flip=''):
    """Model grid (x forward, y Build-y, z up) -> KVX axes (z down), with the engine's facing convention."""
    g = col[:, :, ::-1]                              # z down
    g = np.transpose(g, ['xyz'.index(c) for c in order])
    for a in flip:
        g = np.flip(g, 'xyz'.index(a))
    return np.ascontiguousarray(g)


def main():
    from PIL import Image
    out = Path(sys.argv[1])
    args = dict(a.split('=', 1) for a in sys.argv[2:])
    tol = int(args.get('tol', 1))
    names = args.get('names', ','.join(E4)).split(',')
    tiles, pal, pal6 = load_game(args.get('grp'))
    report, deflines = {}, ['// Built by sprite_voxels.py from this machine\'s game data. Personal use only.']
    for name in names:
        spec = E4[name]
        frames = spec['frames'] if args.get('frames', 'all') == 'all' else spec['frames'][:1]
        (out / 'voxels' / name).mkdir(parents=True, exist_ok=True)
        (out / 'compare' / name).mkdir(parents=True, exist_ok=True)
        report[name] = dict(title=spec['title'], frames={})
        for label, first in frames:
            views = views_of(tiles, first, spec['views'])
            if not views:
                continue
            fr = Frame(views, tol, int(args.get('miss', 0)), int(args.get('wide', 4)))
            fr.register()
            occ = fr.carve()
            col, _ = fr.colour(occ, float(args.get('sigma', 2.5)), tuple(float(v) for v in args.get('bonus', '0.5,0.25').split(':')[0].split(',')))
            stats = []
            for i in range(len(views)):
                r = fr.render(occ, col, i)
                stats.append(compare(views[i][1], r, pal))
                if abs(views[i][0]) <= 180.0:
                    rgb = np.concatenate([pal[views[i][1]], pal[r]], 1).astype(np.uint8)
                    a = np.concatenate([views[i][1] != 255, r != 255], 1)
                    Image.fromarray(np.dstack([rgb, a.astype(np.uint8) * 255]), 'RGBA').save(
                        out / 'compare' / name / f'{first}_{int(round(-views[i][0])):03d}.png')
            h0 = views[0][1].shape[0]
            yo0 = views[0][3] - h0 + fr.shift[0][1]     # the front tile's own y offset (+ its registration)
            xo0 = views[0][2] - views[0][1].shape[1] / 2.0 + fr.shift[0][0]
            g = to_kvx(col, args.get('order', 'yxz'), args.get('flip', ''))
            # Pivot. The game puts the voxel where it would put the frame's first tile and applies that tile's
            # x / y offsets itself: the point at (pivot x, pivot y, size z / 2 + pivot z) lands on the sprite's
            # position (its feet), so the pivot is the middle of that tile's bottom edge, half the grid up.
            piv_model = np.array([0.0, xo0])            # model (x forward, y): the front tile's centre column
            ij = piv_model / XY + fr.R
            order = args.get('order', 'yxz')
            pm = dict(x=ij[0], y=ij[1])
            write_kvx(out / 'voxels' / name / f'{first}.kvx', g, pal6,
                      (pm[order[0]], pm[order[1]], fr.H / 2.0 - yo0))
            np.savez_compressed(out / 'voxels' / name / f'{first}.npz', col=col, R=fr.R, H=fr.H, s=XY,
                                views=np.array([(v[0], v[1].shape[1], v[1].shape[0], v[2] + fr.shift[i][0], v[3] + fr.shift[i][1])
                                                for i, v in enumerate(views)]))
            deflines.append(f'voxel "voxels/{name}/{first}.kvx" {{ tile0 {first} tile1 {first + spec["views"] - 1} }}')
            report[name]['frames'][label] = dict(tile=first, voxels=int(occ.sum()), grid=list(occ.shape),
                                                 shifts=fr.shift, silhouette_iou=[round(s[0], 3) for s in stats],
                                                 colour_error=[round(s[1], 1) for s in stats],
                                                 colour_match=[round(s[2], 3) for s in stats])
            print(name, label, first, 'voxels', int(occ.sum()), 'iou %.3f..%.3f' % (min(s[0] for s in stats), max(s[0] for s in stats)),
                  'colour match %.2f' % np.mean([s[2] for s in stats]), flush=True)
    (out / 'sprite_voxels.def').write_text('\n'.join(deflines) + '\n')
    (out / 'report.json').write_text(json.dumps(report, indent=1))


if __name__ == '__main__':
    main()
