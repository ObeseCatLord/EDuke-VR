#!/usr/bin/env python3
"""One sheet per model: its game references | Blender turntable | the model from the HUD's and the pickup's
angles with a colour check | in-hand lab captures. Scratch output (it shows game art): never commit a sheet.

python3 -I modelsheet.py OUT.png md3=PACK/exports/eduke32/vr_pistol.md3 refs=REFS/base/pistol [shots=a.png,b.png]
                         [hud=-1,0.45,0.55] [frame=rest] [title=...]

refs = a refsheet.py weapon folder (HUD_<tile>.png, pickup_<tile>.png ...; its sheet REFS/<set>/<weapon>.png is
shown on top). hud = direction from the model to the camera for the "as the HUD shows it" render (MD3 axes:
+X muzzle, +Y the weapon's right, +Z up; the default looks from behind, above and a little to the right).
The colour check compares the pickup sprite with the model rendered from the pickup's side (muzzle to the
left): both are cut into six strips along the weapon and the mean colour of each strip is shown and compared
(the model's colours follow the sprite when the strips agree).
"""
import os
import subprocess
import sys
import tempfile
from pathlib import Path
import numpy as np
from PIL import Image, ImageDraw

HERE = Path(__file__).resolve().parent
BG = (30, 34, 44)
ENV = dict(os.environ, __EGL_VENDOR_LIBRARY_FILENAMES='/usr/share/glvnd/egl_vendor.d/50_mesa.json', LIBGL_ALWAYS_SOFTWARE='1')


def blender(md3, out, frame, views=None, tiles=None):
    cmd = ['blender', '-b', '--gpu-backend', 'opengl', '-P', str(HERE / 'blender_turntable.py'), '--', str(md3), str(out), frame]
    if views:
        cmd.append('views=' + ';'.join(f'{n}:{",".join(str(c) for c in v)}' for n, v in views))
    if tiles:
        cmd.append(f'tiles={tiles}')
    # Never let a sheet render touch the real GPU: Blender runs in a bwrap with a bare /dev (no /dev/nvidia*,
    # no /dev/dri), so it can only use Mesa's software rasteriser.
    cmd = ['bwrap', '--ro-bind', '/', '/', '--bind', str(Path(out).resolve().parent), str(Path(out).resolve().parent),
           '--bind', '/tmp', '/tmp', '--dev', '/dev', '--proc', '/proc', '--die-with-parent'] + cmd
    run = subprocess.run(cmd, env=ENV, capture_output=True, text=True, timeout=600)
    if not Path(out).is_file():
        raise SystemExit('modelsheet: Blender did not render:\n' + run.stdout[-1500:] + run.stderr[-1500:])


def crop(im):
    a = np.asarray(im.convert('RGBA'))
    ys, xs = np.nonzero(a[..., 3] > 8)
    return im.crop((xs.min(), ys.min(), xs.max() + 1, ys.max() + 1)) if len(xs) else im


def strips(im, n=6):
    a = np.asarray(crop(im).convert('RGBA')).astype(float)
    out = []
    for k in range(n):
        s = a[:, a.shape[1] * k // n:max(a.shape[1] * (k + 1) // n, a.shape[1] * k // n + 1)]
        m = s[..., 3] > 128
        out.append(s[m][:, :3].mean(0) if m.any() else np.zeros(3))
    return out


def label(im, text):
    c = Image.new('RGB', (im.width, im.height + 16), BG)
    c.paste(im.convert('RGB') if im.mode != 'RGBA' else Image.alpha_composite(Image.new('RGBA', im.size, BG + (255,)), im).convert('RGB'), (0, 16))
    ImageDraw.Draw(c).text((3, 2), text, fill=(255, 255, 150))
    return c


def fit(im, w=None, h=None, nearest=False):
    s = min((w / im.width) if w else 9, (h / im.height) if h else 9)
    return im.resize((max(1, int(im.width * s)), max(1, int(im.height * s))), Image.NEAREST if nearest else Image.LANCZOS)


def row(ims, gap=6):
    r = Image.new('RGB', (sum(i.width for i in ims) + gap * (len(ims) - 1), max(i.height for i in ims)), BG)
    x = 0
    for i in ims:
        r.paste(i, (x, 0))
        x += i.width + gap
    return r


def main():
    out = Path(sys.argv[1])
    args = dict(a.split('=', 1) for a in sys.argv[2:])
    md3 = Path(args['md3'])
    frame = args.get('frame', 'rest')
    refs = Path(args['refs']) if args.get('refs') else None
    hud = tuple(float(v) for v in args.get('hud', '-1,0.45,0.55').split(','))
    rows = []
    with tempfile.TemporaryDirectory() as tmp:
        tmp = Path(tmp)
        blender(md3, tmp / 'tt.png', frame)
        rows.append(label(fit(Image.open(tmp / 'tt.png'), w=1680), f'Blender turntable ({md3.name}, frame {frame}): 3/4, sides, top, front, rear, 3/4 rear'))
        blender(md3, tmp / 'v.png', frame, [('hud', hud), ('front', (1, 0, 0)), ('pickup', (0, 1, 0))], tmp / 'tiles')
        tiles = {p.stem.rsplit('_', 1)[-1]: Image.open(p).convert('RGBA').transpose(Image.FLIP_TOP_BOTTOM) if False else Image.open(p).convert('RGBA')
                 for p in (tmp / 'tiles').glob('*.png')}
        second = [label(fit(crop(tiles['hud']), h=300), 'as the HUD shows it'), label(fit(crop(tiles['front']), h=300), 'front: down the barrel')]
        hud_refs = sorted(refs.glob('HUD_*.png'))[:2] if refs else []
        for p in hud_refs:
            second.append(label(fit(Image.open(p).convert('RGBA'), h=300, w=420, nearest=True), f'game: {p.stem}'))
        rows.append(row(second))
        pick = sorted(refs.glob('pickup_*.png')) if refs else []
        if pick:
            game = Image.open(pick[0]).convert('RGBA')
            mine = crop(tiles['pickup'])
            gs, ms = strips(game), strips(mine)
            w = 520
            a, b = fit(crop(game), w=w, h=200, nearest=True), fit(mine, w=w, h=200)
            sw = Image.new('RGB', (w, 64), BG)
            d = ImageDraw.Draw(sw)
            diffs = []
            for k in range(6):
                x0 = k * w // 6
                d.rectangle((x0, 0, x0 + w // 6 - 2, 28), fill=tuple(int(v) for v in gs[k]))
                d.rectangle((x0, 32, x0 + w // 6 - 2, 60), fill=tuple(int(v) for v in ms[k]))
                diffs.append(float(np.abs(gs[k] - ms[k]).mean()))
            text = 'colour check, mean per strip: game (top) vs model (bottom); mean abs difference per channel: ' + \
                ' '.join(f'{v:.0f}' for v in diffs) + f' (overall {np.mean(diffs):.0f} of 255)'
            rows.append(label(row([label(a, f'game: {pick[0].stem}'), label(b, 'model from the same side'), label(sw, 'strip colours')]), text))
            print('colour check', md3.stem, [round(v) for v in diffs], 'overall', round(float(np.mean(diffs)), 1))
    if refs and refs.with_suffix('.png').is_file():
        rows.insert(0, label(fit(Image.open(refs.with_suffix('.png')), w=1680, h=520), 'game references (HUD frames, pickup)'))
    shots = [Path(p) for p in args.get('shots', '').split(',') if p and Path(p).is_file()]
    if shots:
        rows.append(row([label(fit(Image.open(p), h=330), f'in hand (lab): {p.stem}') for p in shots[:5]]))
    W = max(r.width for r in rows)
    S = Image.new('RGB', (W, sum(r.height for r in rows) + 8 * len(rows) + 20), BG)
    ImageDraw.Draw(S).text((4, 3), args.get('title', md3.stem), fill=(255, 255, 255))
    y = 20
    for r in rows:
        S.paste(r, (0, y))
        y += r.height + 8
    out.parent.mkdir(parents=True, exist_ok=True)
    S.save(out)
    print(out, S.size)


if __name__ == '__main__':
    main()
