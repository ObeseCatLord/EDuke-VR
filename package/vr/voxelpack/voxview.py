#!/usr/bin/env python3
"""Quick orthographic looks at a voxel grid (a recipe's model or a KVX file) while modelling: both sides,
top, underside, front, back and two 3/4 views, upscaled, optionally next to reference images.

python3 -I voxview.py OUT.png FILE.kvx|FILE.vox [...] [scale=4]      (a .vox: x = muzzle to rear, y = left, z = up)
python3 -I voxview.py OUT.png recipe=vacation/pistol [refs=REFSHEET_DIR] [scale=4]   (runs the recipe; needs the pack env)
or from Python: voxview.sheet(k, scale=4, refs=[PIL images]) with k = read_kvx-like dict / Model.export()[0].
"""
import sys
from pathlib import Path
import numpy as np
from PIL import Image, ImageDraw

BG = (58, 62, 78)


def _axis(g, pal, axis, flip):
    occ = g >= 0
    a, o = np.moveaxis(g, axis, 0), np.moveaxis(occ, axis, 0)
    if flip:
        a, o = a[::-1], o[::-1]
    first = o.argmax(0)
    seen = o.any(0)
    idx = np.take_along_axis(a, first[None], 0)[0]
    img = np.zeros(seen.shape + (3,), np.uint8)
    img[:] = BG
    col = pal[np.clip(idx, 0, 255)].astype(float) * (1 - 0.30 * (first / max(1, a.shape[0])))[..., None]
    img[seen] = col[seen].astype(np.uint8)
    return img.transpose(1, 0, 2)


def _oblique(g, pal, flipy=False, top=True):
    if flipy:
        g = g[:, ::-1]
    X, Y, Z = g.shape
    k = 0.5
    W, H = int(X + k * Y) + 2, int(Z + k * Y) + 2
    img = np.zeros((H, W, 3), np.uint8)
    img[:] = BG
    for y in range(Y - 1, -1, -1):
        sl = g[:, y, :]
        xs, zs = np.nonzero(sl >= 0)
        px = (xs + k * y).astype(int)
        py = (zs + (k * y if top else k * (Y - 1 - y))).astype(int)
        img[py, px] = (pal[sl[xs, zs]] * (1 - 0.25 * y / max(1, Y))).astype(np.uint8)
    return img


def sheet(k, scale=4, refs=(), title=None):
    g, pal = k['grid'], k['palette']
    tiles = [('left side', _axis(g, pal, 1, True)[:, :]), ('right side', _axis(g, pal, 1, False)[:, ::-1]),
             ('top', _axis(g, pal, 2, False)), ('under', _axis(g, pal, 2, True)[::-1]),
             ('front', _axis(g, pal, 0, False)), ('back', _axis(g, pal, 0, True)[:, ::-1]),
             ('3/4 left', _oblique(g, pal, True)), ('3/4 right', _oblique(g, pal, False))]
    ims = []
    for lab, t in tiles:
        im = Image.fromarray(t)
        im = im.resize((im.width * scale, im.height * scale), Image.NEAREST)
        c = Image.new('RGB', (im.width + 8, im.height + 16), (24, 24, 28))
        c.paste(im, (4, 14))
        ImageDraw.Draw(c).text((4, 1), lab, fill=(255, 255, 140))
        ims.append(c)
    for r in refs:
        ims.append(r.convert('RGB'))
    maxw = max(1400, max(i.width for i in ims))
    rows, row, w = [], [], 0
    for im in ims:
        if row and w + im.width > maxw:
            rows.append(row)
            row, w = [], 0
        row.append(im)
        w += im.width
    rows.append(row)
    W = max(sum(i.width for i in r) for r in rows)
    Hh = sum(max(i.height for i in r) for r in rows) + (14 if title else 0)
    S = Image.new('RGB', (W, Hh), (24, 24, 28))
    y = 0
    if title:
        ImageDraw.Draw(S).text((4, 1), title, fill=(255, 255, 255))
        y = 14
    for r in rows:
        x = 0
        for im in r:
            S.paste(im, (x, y))
            x += im.width
        y += max(i.height for i in r)
    return S


if __name__ == '__main__':
    sys.path.insert(0, str(Path(__file__).resolve().parent))
    from kvx import read_kvx
    opts = dict(a.split('=', 1) for a in sys.argv[2:] if '=' in a)
    args = [a for a in sys.argv[2:] if '=' not in a]
    scale = int(opts.get('scale', 4))
    def load(p):
        if str(p).lower().endswith('.vox'):           # a MagicaVoxel file: its own colours, z up
            import vox
            idx, pal = vox.read_vox(p)
            g = np.where(idx > 0, idx.astype(np.int16), -1)[:, :, ::-1]
            return dict(grid=g, solid=g >= 0, palette=pal[:, :3], size=g.shape)
        return read_kvx(p)
    ims = [sheet(load(p), scale, title=Path(p).name) for p in args]
    for item in [x for x in opts.get('recipe', '').split(',') if x]:      # recipe=vacation/pistol[,aa/glock]
        import build_recipes
        set_, name = item.split('/', 1)
        m, _ = build_recipes.model(set_, name)
        k, marks, glow = m.export()
        refs = []
        if opts.get('refs'):
            for cand in (Path(opts['refs']) / set_ / f'{name}.png', Path(opts['refs']) / 'worldtour' / f'{name}.png'):
                if cand.is_file():
                    refs = [Image.open(cand)]
                    break
        ims.append(sheet(k, scale, refs, title=f'{item}: grid {k["size"]} (x long, y wide, z high), {int(k["solid"].sum())} '
                                                 f'voxels; marks (grid indices) {marks}'))
    S = Image.new('RGB', (max(i.width for i in ims), sum(i.height for i in ims)), (24, 24, 28))
    y = 0
    for im in ims:
        S.paste(im, (0, y))
        y += im.height
    S.save(sys.argv[1])
    print(sys.argv[1], S.size)
