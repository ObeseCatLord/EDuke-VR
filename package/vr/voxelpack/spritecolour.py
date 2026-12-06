#!/usr/bin/env python3
"""Material ramps taken from a weapon's own sprite, so a model has the sprite's colours.

python3 -I spritecolour.py tile=22 [grp=...] [game=DIR] boxes="barrel:0,10,48,22 body:50,4,96,30" [grid=OUT.png]

For each named box (pixels of the tile: x0,y0,x1,y1 inclusive) prints the Duke palette indices found there and a
seven-step ramp dark -> light for voxmodel (`m.material(name, [...])`): the indices at the 6th, 20th, 35th,
50th, 65th, 80th and 94th percentile of the region's pixels ordered by brightness, so the builder's shading
reproduces the region's own brightness distribution instead of an idealised clean ramp. grid=OUT.png writes
the tile enlarged with a 10-pixel grid for choosing boxes. Only index NUMBERS go into a recipe; the game's art
is read here as data and is never copied anywhere.
ramp(indices, palette) is the same for a list of pixels (used by modelsheet.py's colour check).
"""
import sys
from pathlib import Path
import numpy as np

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
PCT = (6, 20, 35, 50, 65, 80, 94)


def ramp(idx, pal):
    idx = np.asarray(idx).reshape(-1)
    idx = idx[idx != 255]
    if not len(idx):
        return []
    lum = pal[idx].astype(float) @ np.array([0.299, 0.587, 0.114])
    order = idx[np.argsort(lum, kind='stable')]
    return [int(order[min(len(order) - 1, int(len(order) * p / 100))]) for p in PCT]


def tiles_and_palette(args):
    import sprite_voxels as sv
    if args.get('game'):
        import aaart
        art = aaart.Art(args['game'])
        return {t: (art.tile(t), 0, 0) for t in [int(v) for v in args['tile'].split(',')] if art.tile(t) is not None}, art.palette
    tiles, pal, _ = sv.load_game(args.get('grp'))
    wt = Path(args.get('wt', Path.home() / 'Windows/Steam/steamapps/common/Duke Nukem 3D Twentieth Anniversary World Tour'))
    for f in sorted(wt.glob('TILES*.ART')) if wt.is_dir() else []:
        tiles.update(sv.read_art(f.read_bytes()))
    for extra in [a for a in args.get('addon', '').split(',') if a]:      # e.g. addon=vacation
        import refsheet
        grps = refsheet.find_grps(args.get('grp'))
        g = grps.get(f'{extra}.grp')
        if g:
            idx = refsheet.grp_index(g)
            for name in sorted(idx):
                if name.endswith('.ART'):
                    tiles.update(sv.read_art(refsheet.grp_read(g, name, idx)))
    return tiles, pal


def main():
    args = dict(a.split('=', 1) for a in sys.argv[1:])
    tiles, pal = tiles_and_palette(args)
    for t in [int(v) for v in args['tile'].split(',')]:
        img = tiles[t][0]
        print(f'tile {t}: {img.shape[1]} x {img.shape[0]}')
        if args.get('grid'):
            from PIL import Image, ImageDraw
            k = 6
            rgb = np.where((img == 255)[..., None], np.array([70, 74, 90]), pal[img]).astype(np.uint8)
            im = Image.fromarray(rgb).resize((img.shape[1] * k, img.shape[0] * k), Image.NEAREST)
            d = ImageDraw.Draw(im)
            for x in range(0, img.shape[1], 10):
                d.line((x * k, 0, x * k, im.height), fill=(255, 255, 0) if x % 50 == 0 else (120, 120, 60))
                d.text((x * k + 1, 0), str(x), fill=(255, 255, 255))
            for y in range(0, img.shape[0], 10):
                d.line((0, y * k, im.width, y * k), fill=(255, 255, 0) if y % 50 == 0 else (120, 120, 60))
                d.text((0, y * k + 1), str(y), fill=(255, 255, 255))
            out = Path(args['grid'])
            im.save(out.with_name(f'{out.stem}_{t}{out.suffix}'))
        for box in args.get('boxes', '').split():
            name, c = box.split(':')
            if '@' in name:                              # name@tile: only for that tile
                name, only = name.split('@')
                if int(only) != t:
                    continue
            x0, y0, x1, y1 = (int(v) for v in c.split(','))
            reg = img[y0:y1 + 1, x0:x1 + 1]
            px = reg[reg != 255]
            if not len(px):
                print(f'  {name}: empty')
                continue
            vals, n = np.unique(px, return_counts=True)
            top = sorted(zip(n, vals), reverse=True)[:8]
            r = ramp(px, pal)
            mean = pal[px].mean(0).round().astype(int).tolist()
            print(f"  m.material('{name}', {r})   # mean rgb {mean}; most used " + ' '.join(f'{v}x{c}' for c, v in top))


if __name__ == '__main__':
    main()
