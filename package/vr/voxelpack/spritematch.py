#!/usr/bin/env python3
"""How closely a voxel model matches its pickup sprite, seen the way the sprite shows it. The acceptance check.

python3 -I spritematch.py OUT_DIR [grp=...] [addon=vacation] [vd=VOXEL_DUKE/voxels/weapons] [names=pistol,...]
                          [recipes=base]        (the pack environment as for build_recipes.py)

A pickup sprite shows the weapon from its left side with the muzzle to the left, one sprite pixel per voxel of a
Voxel-Duke-scale model. For each weapon the voxel grid itself is projected from that side (the first voxel
along y, its palette index, no lighting) and compared with the sprite after the best small shift:

  silhouette IoU   overlap of the two outlines / their union
  colour match     share of the overlapping pixels whose colour is within 40 of 255 per channel of the sprite's
  colour error     mean absolute difference per channel over the overlap

and the same for Voxel Duke's own model of the weapon when `vd=` names its folder (the baseline: a model is
done when it scores about as well as Voxel Duke's does). Colours: the recipe model is scored as the pack shows
it (its skin colours: the palette the pack was built with), the sprite and Voxel Duke through the game's
palette. Writes OUT_DIR/<name>.png (sprite | model | difference [| Voxel Duke | difference]) and
OUT_DIR/scores.json. Scratch output: it shows game art.
"""
import json
import sys
from pathlib import Path
import numpy as np

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))

# weapon -> (pickup tile, Voxel Duke file)
PICKUPS = {'pistol': (21, '21_PISTOL'), 'shotgun': (28, '28_SHOTGUN'), 'chaingun': (22, '22_RIPPER'), 'rpg': (23, '23_RPG'),
           'pipebomb': (26, '26_PIPE'), 'shrinker': (25, '25_SHRINK'), 'devastator': (29, '29_DEVASTATOR'),
           'tripbomb': (27, '27_TRIPBOMB'), 'freezer': (24, '24_FREEZE'), 'expander': (32, '32_EXPANDER'),
           'flamethrower': (5134, None)}
# Ion Fury (recipes=fury; its art from EDUKE32_GAME_FURY): pickup tile and the game's own pickup voxel (vd= a folder
# with the game's voxels/*.kvx, read for the comparison only: never copied into a model)
PICKUPS_FURY = {'electrifryer': (209, '209_BATON'), 'loverboy': (210, '210_LOVERBOY'), 'ionbow': (220, '220_CROSSBOW'),
                'chaingun': (221, '221_MINIGUN'), 'clusterpuck': (222, '222_LAM'), 'disperser': (224, '224_SHOTGUN'),
                'penetrator': (230, '230_SMG'), 'grenadelauncher': (231, '231_GRLAUNCHER'), 'bowlingbomb': (232, '232_BOMB')}


def side(grid):
    """Palette index image [z, x] of a KVX-convention grid (x muzzle -> rear, y left, z down) from its left."""
    occ = grid >= 0
    first = occ.shape[1] - 1 - occ[:, ::-1].argmax(1)          # the highest y that is solid
    seen = occ.any(1)
    idx = np.take_along_axis(grid, first[:, None, :], 1)[:, 0, :]
    return np.where(seen, idx, 255).T.astype(np.int16)


def crop(a):
    ys, xs = np.nonzero(a != 255)
    return a[ys.min():ys.max() + 1, xs.min():xs.max() + 1]


def score(sprite, spal, model, mpal, reach=3, flip=None):
    """Best over small shifts. -> dict and the aligned (sprite, model) index images on one canvas."""
    if flip is None and model.shape[0] > model.shape[1] and sprite.shape[0] < sprite.shape[1]:
        model = np.rot90(model, -1)[:, ::-1]           # an item stood on end (Model.stand_up): lay it back down
    if flip is None:                                   # the sprite may show the other side (muzzle to the right)
        a_, b_ = score(sprite, spal, model, mpal, reach, False), score(sprite, spal, model, mpal, reach, True)
        return a_ if a_[0]['iou'] >= b_[0]['iou'] else b_
    s, m = crop(sprite[:, ::-1] if flip else sprite), crop(model)
    H, W = max(s.shape[0], m.shape[0]) + 2 * reach, max(s.shape[1], m.shape[1]) + 2 * reach
    best = None
    for dy in range(0, H - m.shape[0] + 1):
        for dx in range(0, W - m.shape[1] + 1):
            for sy in (reach, H - s.shape[0] - reach):
                for sx in (reach, W - s.shape[1] - reach):
                    A = np.full((H, W), 255, np.int16)
                    B = np.full((H, W), 255, np.int16)
                    A[sy:sy + s.shape[0], sx:sx + s.shape[1]] = s
                    B[dy:dy + m.shape[0], dx:dx + m.shape[1]] = m
                    a, b = A != 255, B != 255
                    iou = (a & b).sum() / max(1, (a | b).sum())
                    if best is None or iou > best[0]:
                        best = (iou, A, B)
    iou, A, B = best
    both = (A != 255) & (B != 255)
    d = np.abs(spal[A[both]].astype(int) - mpal[B[both]].astype(int))
    return dict(iou=round(float(iou), 3), colour_match=round(float((d.max(1) < 40).mean()), 3) if both.any() else 0.0,
                colour_error=round(float(d.mean()), 1) if both.any() else 0.0,
                size_sprite=[int(s.shape[1]), int(s.shape[0])], size_model=[int(m.shape[1]), int(m.shape[0])]), A, B


def panel(A, pal, k=4):
    from PIL import Image
    rgb = np.where((A == 255)[..., None], np.array([58, 62, 78]), pal[np.clip(A, 0, 254)]).astype(np.uint8)
    return Image.fromarray(rgb).resize((A.shape[1] * k, A.shape[0] * k), Image.NEAREST)


def diff_panel(A, B, k=4):
    from PIL import Image
    a, b = A != 255, B != 255
    rgb = np.zeros(A.shape + (3,), np.uint8)
    rgb[:] = (58, 62, 78)
    rgb[a & b] = (70, 160, 70)            # both
    rgb[a & ~b] = (220, 60, 60)           # sprite only: missing from the model
    rgb[~a & b] = (70, 110, 230)          # model only: extra
    return Image.fromarray(rgb).resize((A.shape[1] * k, A.shape[0] * k), Image.NEAREST)


def sheet(name, sprite, spal, cols, out):
    """cols = [(label, grid image, palette)]"""
    from PIL import Image, ImageDraw
    ims, res = [], {}
    for label, model, mpal in cols:
        sc, A, B = score(sprite, spal, model, mpal)
        res[label] = sc
        if not ims:
            ims.append(('pickup sprite', panel(A, spal)))
        ims.append((f"{label}: IoU {sc['iou']:.2f}, colour match {sc['colour_match']:.2f}, error {sc['colour_error']:.0f}", panel(B, mpal)))
        ims.append((f'{label}: red = missing, blue = extra', diff_panel(A, B)))
    W = max(i.width for _, i in ims) + 8
    S = Image.new('RGB', (W, sum(i.height + 20 for _, i in ims) + 20), (24, 24, 28))
    d = ImageDraw.Draw(S)
    d.text((4, 3), name, fill=(255, 255, 255))
    y = 20
    for label, im in ims:
        d.text((4, y + 2), label, fill=(255, 255, 150))
        S.paste(im, (4, y + 16))
        y += im.height + 20
    S.save(out)
    return res


def faces(grid):
    """{'top' | 'under' | 'front': index image}: the first voxel seen from above, from below and from the muzzle."""
    occ = grid >= 0
    out = {}
    for name, axis, rev in (('top', 2, False), ('under', 2, True), ('front', 0, False)):
        g, o = (np.flip(grid, axis), np.flip(occ, axis)) if rev else (grid, occ)
        first = o.argmax(axis)
        seen = o.any(axis)
        idx = np.take_along_axis(g, np.expand_dims(first, axis), axis).squeeze(axis)
        img = np.where(seen, idx, 255).astype(np.int16)
        out[name] = img.T if axis == 2 else img[:, :].T      # top / under: [y, x]; front: [z, y]
    return out


def style_sheet(name, ours, opal, theirs, tpal, out, k=4):
    """Our top / underside / front directly above Voxel Duke's at the same scale, with each face's mean
    brightness and contrast (standard deviation of brightness): the style check."""
    from PIL import Image, ImageDraw
    fo, ft = faces(ours), faces(theirs)
    rows, res = [], {}
    for face in ('top', 'under', 'front'):
        stat = {}
        for who, f, pal in (('ours', fo[face], opal), ('Voxel Duke', ft[face], tpal)):
            lum = pal[np.clip(f[f != 255], 0, 254)].astype(float) @ np.array([0.299, 0.587, 0.114])
            stat[who] = (float(lum.mean()), float(lum.std()))
            rows.append((f'{face}, {who}: mean brightness {lum.mean():.0f}, contrast {lum.std():.0f}', panel(f, pal, k)))
        res[face] = {w: [round(v, 1) for v in s_] for w, s_ in stat.items()}
    W = max(i.width for _, i in rows) + 8
    S = Image.new('RGB', (W, sum(i.height + 20 for _, i in rows) + 20), (24, 24, 28))
    d = ImageDraw.Draw(S)
    d.text((4, 3), f'{name}: style check against Voxel Duke (top, underside, front)', fill=(255, 255, 255))
    y = 20
    for label, im in rows:
        d.text((4, y + 2), label, fill=(255, 255, 150))
        S.paste(im, (4, y + 16))
        y += im.height + 20
    S.save(out)
    return res


def main():
    out = Path(sys.argv[1])
    out.mkdir(parents=True, exist_ok=True)
    args = dict(a.split('=', 1) for a in sys.argv[2:])
    import spritecolour
    from kvx import read_kvx
    set_ = args.get('recipes', 'base')
    table = PICKUPS_FURY if set_ == 'fury' else PICKUPS
    if set_ == 'fury':
        import build_recipes
        ftiles, pal = build_recipes.game_art('fury')
        tiles = {t: (ftiles[t],) for t, _ in table.values() if ftiles[t] is not None}
    else:
        tiles, pal = spritecolour.tiles_and_palette(args)
    names = args.get('names', ','.join(table)).split(',')
    scores = {}
    for name in names:
        tile, vdfile = table[name]
        if tile not in tiles:
            continue
        sprite = tiles[tile][0].astype(np.int16)
        cols = []
        try:
            import build_recipes
            m, _ = build_recipes.model(set_, name)
            k, _, _ = m.export()
            if m.options.get('sprite_view') == 'top':          # a trace laid flat (Model.lay_flat): the sprite is its top
                if m.traced and int(m.traced[0]) in tiles:     # ... of the tile it traces (the red ring traces the green one's)
                    sprite = tiles[int(m.traced[0])][0].astype(np.int16)
                cols.append(('model', faces(k['grid'])['top'][::-1], k['palette']))
            else:
                cols.append(('model', side(k['grid']), k['palette']))
        except (FileNotFoundError, RuntimeError, ValueError) as error:
            print(name, 'no recipe model:', error)
        if args.get('vd') and vdfile and (Path(args['vd']) / f'{vdfile}.kvx').is_file():
            v = read_kvx(Path(args['vd']) / f'{vdfile}.kvx')
            cols.append(('Voxel Duke', side(v['grid']), v['palette']))
        if not cols:
            continue
        if len(cols) == 2 and cols[0][0] == 'model':
            st = style_sheet(f'{set_}/{name}', k['grid'], k['palette'], v['grid'], v['palette'], out / f'{name}_style.png')
            print(name, 'style', st, flush=True)
        scores[name] = sheet(f'{set_}/{name}: pickup tile {tile}', sprite, pal, cols, out / f'{name}.png')
        print(name, ' | '.join(f"{k_}: IoU {v_['iou']:.2f} colour {v_['colour_match']:.2f} err {v_['colour_error']:.0f} size {v_['size_model']}"
                               for k_, v_ in scores[name].items()), 'sprite', next(iter(scores[name].values()))['size_sprite'], flush=True)
    (out / 'scores.json').write_text(json.dumps(scores, indent=1))


if __name__ == '__main__':
    main()
