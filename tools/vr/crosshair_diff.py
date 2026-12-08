#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0-only
"""What the VR crosshair segment drew: the difference of an `xr_crosshair PREFIX` capture pair.

The console request `xr_crosshair PREFIX` (vr.cpp) writes the eye images just before the frame's crosshair segment
(PREFIX-before-left.ppm, -right) and after it (PREFIX-left.ppm, -right). The pixels that changed are the reticle as
VR placed it. This writes PREFIX-diff-left.png (the after-image with the changed region boxed, plus an enlarged crop)
and prints the changed region per eye as JSON.

  crosshair_diff.py DIR PREFIX [PREFIX...] [--sheet OUT.png]

--sheet: one image with a row per prefix: the left eye around the reticle before and after the segment (3x), and the
whole after-image with the reticle boxed.
"""
import json, sys
from pathlib import Path
from PIL import Image, ImageChops, ImageDraw


def one(directory, prefix, eye):
    before, after = directory / f'{prefix}-before-{eye}.ppm', directory / f'{prefix}-{eye}.ppm'
    if not before.exists() or not after.exists():
        return {'eye': eye, 'missing': True}
    a, b = Image.open(before).convert('RGB'), Image.open(after).convert('RGB')
    diff = ImageChops.difference(a, b).convert('L').point(lambda v: 255 if v > 12 else 0)
    box = diff.getbbox()
    out = {'eye': eye, 'changed_pixels': diff.histogram()[255], 'box': box}
    shown = b.copy()
    if box:
        x0, y0, x1, y1 = box
        ImageDraw.Draw(shown).rectangle((x0 - 3, y0 - 3, x1 + 3, y1 + 3), outline=(0, 255, 0))
        pad = 12
        crop = b.crop((max(0, x0 - pad), max(0, y0 - pad), min(b.width, x1 + pad), min(b.height, y1 + pad)))
        scale = max(1, min(8, 160 // max(1, crop.width, crop.height)))
        crop = crop.resize((crop.width * scale, crop.height * scale), Image.NEAREST)
        shown.paste(crop, (b.width - crop.width, 0))
    target = directory / f'{prefix}-diff-{eye}.png'
    shown.save(target)
    out['image'] = str(target)
    return out


def sheet(directory, prefixes, target):
    rows = []
    for prefix in prefixes:
        before, after = directory / f'{prefix}-before-left.ppm', directory / f'{prefix}-left.ppm'
        if not before.exists() or not after.exists():
            continue
        a, b = Image.open(before).convert('RGB'), Image.open(after).convert('RGB')
        box = ImageChops.difference(a, b).convert('L').point(lambda v: 255 if v > 12 else 0).getbbox() or (310, 190, 330, 210)
        cx, cy = (box[0] + box[2]) // 2, (box[1] + box[3]) // 2
        w, h = max(80, box[2] - box[0] + 40), max(50, box[3] - box[1] + 30)
        region = (cx - w // 2, cy - h // 2, cx + w // 2, cy + h // 2)
        k = max(1, min(4, 320 // w))
        crops = [x.crop(region).resize((w * k, h * k), Image.NEAREST) for x in (a, b)]
        whole = b.copy(); ImageDraw.Draw(whole).rectangle((box[0] - 3, box[1] - 3, box[2] + 3, box[3] + 3), outline=(0, 255, 0))
        whole = whole.resize((whole.width // 2, whole.height // 2))
        rows.append((prefix, crops, whole))
    if not rows:
        return
    height = sum(max(r[1][0].height, r[2].height) + 14 for r in rows)
    width = max(r[1][0].width * 2 + r[2].width + 20 for r in rows)
    out = Image.new('RGB', (width, height), (0, 0, 0))
    draw, y = ImageDraw.Draw(out), 0
    for prefix, (a, b), whole in rows:
        draw.text((2, y), f'{prefix}: before | after the crosshair segment | after (whole)', fill=(255, 255, 0))
        y += 12
        out.paste(a, (0, y)); out.paste(b, (a.width + 6, y)); out.paste(whole, (2 * a.width + 14, y))
        y += max(a.height, whole.height) + 2
    out.save(target)


def main():
    args = sys.argv[1:]
    target = None
    if '--sheet' in args:
        i = args.index('--sheet'); target = args[i + 1]; del args[i:i + 2]
    directory = Path(args[0])
    print(json.dumps({p: [one(directory, p, e) for e in ('left', 'right')] for p in args[1:]}, indent=1))
    if target:
        sheet(directory, args[1:], target)


if __name__ == '__main__':
    main()
