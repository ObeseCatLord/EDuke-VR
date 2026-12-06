#!/usr/bin/env python3
"""Comparison video for sprite_voxels.py: each enemy's sprite next to its voxel, turning through every direction
the sprite was drawn for, then (optionally) in-game captures: voxels | sprites.

python3 -I sprite_voxels_video.py BUILD OUT.mp4 [grp=...] [ingame=DIR with NAME-vox.png / NAME-spr.png pairs or
                                                  seqvox_NNN.png / seqspr_NNN.png sequences]
Scratch output only (it shows the game's art)."""
import subprocess
import sys
from pathlib import Path
import numpy as np
from PIL import Image, ImageDraw, ImageFont

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
import sprite_voxels as sv  # noqa: E402

W, H, FPS = 1280, 720, 20
BG = (26, 28, 36)


def font(size):
    for f in ('/usr/share/fonts/liberation/LiberationSans-Bold.ttf', '/usr/share/fonts/TTF/DejaVuSans-Bold.ttf', '/usr/share/fonts/dejavu/DejaVuSans-Bold.ttf',
              '/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf'):
        if Path(f).is_file():
            return ImageFont.truetype(f, size)
    return ImageFont.load_default()


def render(col, R, yaw, w, h, cx, floor, XY=0.8):
    """Orthographic look at the voxel grid from `yaw` (same projection as the sprite views)."""
    occ = col >= 0
    n, Z = occ.shape[0], occ.shape[2]
    t = np.radians(yaw)
    cols, rows = np.meshgrid(np.arange(w), np.arange(h))
    u, z = cols + 0.5 - cx, floor - rows - 0.5
    out = np.full((h, w), 255, np.uint8)
    done = np.zeros((h, w), bool)
    flat_occ, flat_col = occ.reshape(-1), col.reshape(-1)
    for d in np.arange(R * 1.5 * XY, -R * 1.5 * XY, -0.4):
        x = u * np.sin(t) + d * np.cos(t)
        y = -u * np.cos(t) + d * np.sin(t)
        ix, iy, iz = np.floor(x / XY + R).astype(int), np.floor(y / XY + R).astype(int), np.floor(z).astype(int)
        ok = (ix >= 0) & (ix < n) & (iy >= 0) & (iy < n) & (iz >= 0) & (iz < Z) & ~done
        f = (ix * n + iy) * Z + iz
        got = np.zeros((h, w), bool)
        got[ok] = flat_occ[f[ok]]
        out[got] = flat_col[f[got]]
        done |= got
    return out


def rgba(idx, pal):
    return Image.fromarray(np.dstack([pal[idx], (idx != 255).astype(np.uint8) * 255]).astype(np.uint8), 'RGBA')


def card(title, sub, left, right, scale, labels=('SPRITE', 'VOXEL')):
    im = Image.new('RGB', (W, H), BG)
    d = ImageDraw.Draw(im)
    d.text((W // 2, 20), title, font=font(48), fill=(255, 220, 90), anchor='ma')
    d.text((W // 2, 84), sub, font=font(30), fill=(210, 210, 220), anchor='ma')
    for k, (img, lab) in enumerate(zip((left, right), labels)):
        cxp = W // 4 + k * W // 2
        d.rectangle((cxp - 300, 130, cxp + 300, 660), fill=(58, 62, 78))
        big = img.resize((img.width * scale, img.height * scale), Image.NEAREST)
        im.paste(big, (cxp - big.width // 2, 640 - big.height), big)
        d.text((cxp, 668), lab, font=font(34), fill=(255, 255, 255), anchor='ma')
    return im


def main():
    build, out = Path(sys.argv[1]), Path(sys.argv[2])
    args = dict(a.split('=', 1) for a in sys.argv[3:])
    tiles, pal, _ = sv.load_game(args.get('grp'))
    tmp = out.parent / 'video_frames'
    tmp.mkdir(parents=True, exist_ok=True)
    for f in tmp.glob('*.png'):
        f.unlink()
    n = 0

    def emit(im, frames):
        nonlocal n
        for _ in range(frames):
            im.save(tmp / f'{n:05d}.png')
            n += 1

    for name, spec in sv.E4.items():
        frames = [(lab, t) for lab, t in spec['frames'] if (build / 'voxels' / name / f'{t}.npz').is_file()]
        lab0, t0 = frames[0]
        z = np.load(build / 'voxels' / name / f'{t0}.npz')
        col, R, views = z['col'], int(z['R']), z['views']
        sviews = sv.views_of(tiles, t0, spec['views'])
        wmax, hmax = int(views[:, 1].max()), int(views[:, 2].max())
        scale = max(1, min(560 // wmax, 500 // hmax))
        total = len(sviews)
        title = im = Image.new('RGB', (W, H), BG)
        d = ImageDraw.Draw(im)
        d.text((W // 2, H // 2 - 60), spec['title'], font=font(84), fill=(255, 220, 90), anchor='ma')
        d.text((W // 2, H // 2 + 50), f'{total} sprite directions: sprite | voxel from the same angle', font=font(32),
               fill=(210, 210, 220), anchor='ma')
        emit(title, int(FPS * 1.2))
        hold, turn = (int(FPS * 0.55), 5) if total <= 8 else (int(FPS * 0.4), 3)
        for i, (yaw, img, cx, floor) in enumerate(sviews):
            v = views[i]
            w, h = int(v[1]), int(v[2])
            vox = render(col, R, yaw, w, h, v[3], v[4])
            sub = f'{lab0}: direction {i + 1} of {total} ({int(round(-yaw)) % 360} degrees)'
            emit(card(spec['title'], sub, rgba(img, pal), rgba(vox, pal), scale), hold)
            nxt = sviews[(i + 1) % total][0] - (360 if i + 1 == total else 0)
            for s in range(1, turn + 1):                 # the voxel turns on to the next direction
                y2 = yaw + (nxt - yaw) * s / (turn + 1)
                vox = render(col, R, y2, wmax, hmax, wmax / 2, v[4])
                canvas = np.full((hmax, wmax), 255, np.uint8)
                x0 = int(round(wmax / 2 - cx))
                canvas[:h, max(0, x0):max(0, x0) + w] = img[:, :wmax - max(0, x0)]
                emit(card(spec['title'], 'the voxel turning to the next direction', rgba(canvas, pal), rgba(vox, pal), scale), 1)
        # the animation frames, seen from the 3/4 front
        if len(frames) > 2:
            for loop in range(2):
                for lab, t in frames[:10]:
                    z = np.load(build / 'voxels' / name / f'{t}.npz')
                    sv_ = sv.views_of(tiles, t, spec['views'])
                    i = min(1, len(sv_) - 1)
                    v = z['views'][i]
                    vox = render(z['col'], int(z['R']), sv_[i][0], int(v[1]), int(v[2]), v[3], v[4])
                    emit(card(spec['title'], f'animation frames: {lab}', rgba(sv_[i][1], pal), rgba(vox, pal), scale), 5)
    ingame = Path(args['ingame']) if args.get('ingame') else None
    if ingame and ingame.is_dir():
        def pair(a, b, text):
            im = Image.new('RGB', (W, H), BG)
            d = ImageDraw.Draw(im)
            d.text((W // 2, 16), text, font=font(40), fill=(255, 220, 90), anchor='ma')
            for k, (p, lab) in enumerate(((a, 'VOXELS'), (b, 'SPRITES'))):
                g = Image.open(p).convert('RGB')
                g = Image.fromarray((255 * (np.asarray(g, float) / 255) ** 0.6).astype(np.uint8))   # the level is dark: both lifted alike
                s = min(620 / g.width, 560 / g.height)
                g = g.resize((int(g.width * s), int(g.height * s)), Image.LANCZOS)
                x = W // 4 + k * W // 2 - g.width // 2
                im.paste(g, (x, 90))
                d.text((W // 4 + k * W // 2, 90 + g.height + 8), lab, font=font(34), fill=(255, 255, 255), anchor='ma')
            return im
        for a in sorted(ingame.glob('*-vox.png')):
            b = a.with_name(a.name.replace('-vox', '-spr'))
            if b.is_file():
                emit(pair(a, b, 'In game, E4L1 (brightened): ' + a.name[:-8].replace('_', ' ')), int(FPS * 2.5))
        seq = sorted(ingame.glob('seqvox_*.png'))
        for a in seq:
            b = a.with_name(a.name.replace('seqvox', 'seqspr'))
            if b.is_file():
                emit(pair(a, b, 'In game, E4L1 (brightened): attacking'), 4)
    subprocess.run(['ffmpeg', '-y', '-loglevel', 'error', '-framerate', str(FPS), '-i', str(tmp / '%05d.png'),
                    '-c:v', 'libx264', '-pix_fmt', 'yuv420p', '-crf', '20', '-movflags', '+faststart', str(out)], check=True)
    print(out, n, 'frames', round(n / FPS, 1), 's')


if __name__ == '__main__':
    main()
