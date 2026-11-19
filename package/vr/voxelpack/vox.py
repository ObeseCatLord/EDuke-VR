"""MagicaVoxel .vox files (https://ephtracy.github.io/) for the modelling kit: read, write, and the palette
convention that lets a .vox part carry the kit's materials through an edit in MagicaVoxel.

File format (version 150/200): 'VOX ' + int version, then chunks (id, content size, children size): MAIN holding
SIZE (x, y, z), XYZI (n, then n * (x, y, z, colour index 1..255)) per model and RGBA (256 * rgba; palette[i] is
the colour of index i + 1). Only the first model of a file is used; scene-graph chunks are ignored.

Axes: a .vox has z UP. A part file is the weapon seen like the kit's coordinates with z turned over:
  vox x = model x (muzzle at x = 0, rear at large x),  vox y = model y (the weapon's left),  vox z = up.

Palette convention ("kit palette", written by kit_palette() / Model.save_vox, shown by MagicaVoxel as rows of 8):
  slot 1 + 8 * k + s   material k of voxmodel.MATERIAL_ORDER, s = 0..6: that fixed ramp step (dark .. light),
                       s = 7: the material, shaded by the builder (top light, dark underside, edge highlights);
                       drawn in the material's placeholder mid tone. Paint with the 8th column unless a voxel must keep
                       an exact shade (a highlight, a panel line, a label).
  any other slot       a plain colour: the builder takes the nearest Duke Nukem 3D palette colour, unshaded.
So a part edited and saved by MagicaVoxel (which keeps the palette but no custom chunks) still knows its
materials. The colours in the file are NEUTRAL PLACEHOLDERS (voxmodel.DISPLAY, this kit's own choice per
material): the builder reads only the slot numbers and takes the real colours from the material ramps on the
Duke palette of the player's own files at build time. A committed part carries no game or Voxel Duke colour.
"""
import struct
import numpy as np


def read_vox(path):
    """-> (idx uint8 [X, Y, Z] colour indices (0 = empty, z up), palette uint8 [256, 4] with palette[i] = colour
    of index i)."""
    data = open(path, 'rb').read()
    if data[:4] != b'VOX ':
        raise ValueError(f'{path}: not a MagicaVoxel .vox file')
    pos, size, vox, pal = 8, None, None, None

    def chunks(lo, hi):
        while lo + 12 <= hi:
            cid = data[lo:lo + 4]
            n, m = struct.unpack_from('<II', data, lo + 4)
            yield cid, lo + 12, n, m
            lo += 12 + n + m
    for cid, at, n, m in chunks(pos, len(data)):
        if cid != b'MAIN':
            continue
        for c2, a2, n2, _ in chunks(at + n, at + n + m):
            if c2 == b'SIZE' and size is None:
                size = struct.unpack_from('<3i', data, a2)
            elif c2 == b'XYZI' and vox is None:
                k = struct.unpack_from('<i', data, a2)[0]
                vox = np.frombuffer(data, np.uint8, 4 * k, a2 + 4).reshape(k, 4)
            elif c2 == b'RGBA':
                p = np.frombuffer(data, np.uint8, 1024, a2).reshape(256, 4)
                pal = np.zeros((256, 4), np.uint8)
                pal[1:] = p[:255]
    if size is None or vox is None:
        raise ValueError(f'{path}: no model in the file')
    if not all(0 < s <= 256 for s in size):
        raise ValueError(f'{path}: bad size {size}')
    idx = np.zeros(size, np.uint8)
    idx[vox[:, 0], vox[:, 1], vox[:, 2]] = vox[:, 3]
    if pal is None:
        raise ValueError(f'{path}: no palette (save the file from MagicaVoxel or the kit)')
    return idx, pal


def write_vox(path, idx, palette):
    """idx uint8 [X, Y, Z] (0 = empty, z up, each side <= 256); palette [256, 3 or 4], palette[i] = index i."""
    idx = np.asarray(idx, np.uint8)
    if any(s > 256 or s < 1 for s in idx.shape):
        raise ValueError(f'a .vox model is at most 256 voxels a side, got {idx.shape}')
    pts = np.argwhere(idx > 0)
    xyzi = np.concatenate([pts.astype(np.uint8), idx[tuple(pts.T)][:, None]], 1).tobytes()
    pal = np.zeros((256, 4), np.uint8)
    p = np.asarray(palette, np.uint8)
    pal[:255, :p.shape[1]] = p[1:256]
    if p.shape[1] == 3:
        pal[:255, 3] = 255

    def chunk(cid, content, children=b''):
        return cid + struct.pack('<II', len(content), len(children)) + content + children
    body = chunk(b'SIZE', struct.pack('<3i', *idx.shape)) + chunk(b'XYZI', struct.pack('<i', len(pts)) + xyzi) + \
        chunk(b'RGBA', pal.tobytes())
    with open(path, 'wb') as f:
        f.write(b'VOX ' + struct.pack('<i', 150) + chunk(b'MAIN', b'', body))


def kit_palette(order, display):
    """The kit palette: [256, 3]; slot 1 + 8k + s as described above, the rest mid grey. display = {material:
    (r, g, b)} placeholder mid tones (voxmodel.DISPLAY): the seven fixed shades run from 45% to 135% of it and
    the eighth (builder-shaded) is the mid tone itself."""
    pal = np.full((256, 3), 128, np.uint8)
    pal[0] = 0
    for k, name in enumerate(order):
        base = np.array(display.get(name, (128, 128, 128)), float)
        for s in range(8):
            f = 1.0 if s == 7 else 0.45 + 0.15 * s
            pal[1 + 8 * k + s] = np.clip(base * f + (max(0.0, f - 1.0) * 60), 0, 255)
    return pal


def slot(order, material, step=None):
    """Kit palette slot of a material (step None = shaded by the builder)."""
    return 1 + 8 * order.index(material) + (7 if step is None or step < 0 else min(int(step), 6))


def unslot(order, i):
    """Kit palette slot -> (material name, fixed step or -1), or None for a plain-colour slot."""
    k, s = divmod(int(i) - 1, 8)
    if i < 1 or k >= len(order):
        return None
    return order[k], (-1 if s == 7 else s)
