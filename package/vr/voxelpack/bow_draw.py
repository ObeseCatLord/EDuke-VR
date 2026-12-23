#!/usr/bin/env python3
"""Archery frames for a bow in a built model pack (profile `melee SLOT bow hand off`, docs/vr/MELEE.md).

    bow_draw.py PACK.zip OUT.zip [--set dt --hold hold_dt_bow]

Adds to the bow's MD3 the frames draw_00 (an arrow nocked on the undrawn string) and draw_full (the string DRAW metres
back, the limbs bent), which the game blends by how far the hand has pulled, and the tags tag_nock / tag_nock_full (where
the string is held in both). The old frames keep their look: the new string and arrow are folded to a point in them. The
arrow and string are built here from boxes one voxel wide, in colours of the bow's own texture."""
import argparse
import io
import sys
import tempfile
import zipfile
from pathlib import Path
import numpy as np
from PIL import Image

sys.path.insert(0, str(Path(__file__).resolve().parent))
import fit_grips
import md3io
import md3np

U = 64.0                    # MD3 units per metre
DRAW = .50                  # the string's way back to a full draw (m)
ARROW = .74                 # nock to tip (m)
LIMB = .16                  # the riser is stiff this far from its middle (m)


def bent(p, amount, middle):
    """Points (m) of a bow with its middle at height MIDDLE, its limbs bent by AMOUNT (0..1): the tips go back and
    towards each other."""
    p = np.array(p, float)
    away = p[:, 2] - middle
    s = np.clip((np.abs(away) - LIMB) / .46, 0, None) ** 2 * amount
    p[:, 0] -= .13 * s
    p[:, 2] -= np.sign(away) * .07 * s
    return p


def beam(a, b, wide, high):
    """A box from A to B (24 corners, flat faces) with half sizes WIDE (y) and HIGH (across the beam, in x-z)."""
    a, b = np.array(a, float), np.array(b, float)
    along = (b - a) / np.linalg.norm(b - a)
    side = np.array([0, 1.0, 0])
    up = np.cross(along, side)
    corner = lambda e, y, z: (b if e else a) + side * wide * y + up * high * z
    faces = [((0, -1, -1), (0, -1, 1), (0, 1, 1), (0, 1, -1), -along), ((1, -1, -1), (1, 1, -1), (1, 1, 1), (1, -1, 1), along),
             ((0, -1, -1), (1, -1, -1), (1, -1, 1), (0, -1, 1), -side), ((0, 1, -1), (0, 1, 1), (1, 1, 1), (1, 1, -1), side),
             ((0, -1, -1), (0, 1, -1), (1, 1, -1), (1, -1, -1), -up), ((0, -1, 1), (1, -1, 1), (1, 1, 1), (0, 1, 1), up)]
    pos, nrm = [], []
    for *quad, n in faces:
        pos += [corner(*c) for c in quad]
        nrm += [n] * 4
    return np.array(pos), np.array(nrm)


def pieces(nock, tips):
    """The string's two halves and the arrow, for the nock at NOCK: [(positions, normals, colour)]."""
    x, y, z = nock
    out = [(*beam(tips[0], nock, .003, .003), 'string'), (*beam(nock, tips[1], .003, .003), 'string')]
    out.append((*beam((x, y, z), (x + ARROW - .05, y, z), .0045, .0045), 'shaft'))
    out.append((*beam((x + ARROW - .05, y, z), (x + ARROW - .02, y, z), .011, .011), 'head'))
    out.append((*beam((x + ARROW - .02, y, z), (x + ARROW, y, z), .0055, .0055), 'head'))
    out.append((*beam((x + .03, y, z), (x + .13, y, z), .018, .002), 'feather'))
    out.append((*beam((x + .03, y, z), (x + .13, y, z), .002, .018), 'feather'))
    return out


def texel(image, wanted):
    """The texture coordinate of the opaque texel nearest to a colour."""
    a = np.asarray(image.convert('RGBA')).astype(float)
    d = np.abs(a[..., :3] - wanted).sum(2) + (a[..., 3] < 255) * 1e4
    j, i = np.unravel_index(np.argmin(d), d.shape)
    return (i + .5) / image.width, (j + .5) / image.height


def add_frames(model, image):
    with tempfile.TemporaryDirectory() as d:
        path = Path(d) / 'bow.md3'
        path.write_bytes(model)
        m = md3np.read(path)
        names = [f['name'] for f in m['frames']]
        if 'draw_full' in names:
            raise SystemExit('this bow already has its draw frames')
        s = m['surfaces'][0]
        rest = names.index('rest')
        xyz = s['xyz'] / U                                                      # frames, vertices, 3 (m)
        old = np.abs(xyz - xyz[rest]).max((0, 2)) > .001                        # the string: whatever moved in the old draw
        bow = xyz[rest]
        limbs = bow[~old]
        middle = float((limbs[:, 2].min() + limbs[:, 2].max()) / 2)
        line = float(np.median(bow[old][:, 0]))                                 # the string's line
        height = m['tags'][rest]['tag_muzzle']['origin'][2] / U
        tips = np.array([(line, 0, bow[old][:, 2].min()), (line, 0, bow[old][:, 2].max())])
        nocks = np.array([(line, 0, height), (line - DRAW, 0, height)])
        colours = {'string': texel(image, (4, 4, 4)), 'shaft': texel(image, (150, 105, 65)),
                   'head': texel(image, (110, 110, 110)), 'feather': texel(image, (170, 50, 40))}
        count, tris, st = len(bow), [np.asarray(s['tris'])], [np.asarray(s['st'])]
        built = [pieces(nocks[0], tips), pieces(nocks[1], bent(tips, 1, middle))]
        for p, _, colour in built[0]:
            quads = np.arange(0, len(p), 4)[:, None] + count
            tris.append(np.concatenate([quads + [0, 1, 2], quads + [0, 2, 3]]))
            st.append(np.tile(colours[colour], (len(p), 1)))
            count += len(p)
        lat, lng = (s['nrm16'] >> 8) * 2 * np.pi / 255, (s['nrm16'] & 255) * 2 * np.pi / 255
        nrm = np.stack([np.cos(lat) * np.sin(lng), np.sin(lat) * np.sin(lng), np.cos(lng)], -1)
        pos, nor = [], []
        for f in range(len(names)):                                             # the old frames: the new parts folded away
            pos.append(np.concatenate([xyz[f]] + [np.tile(nocks[0], (len(p), 1)) for p, _, _ in built[0]]))
            nor.append(np.concatenate([nrm[f]] + [n for _, n, _ in built[0]]))
        for k, parts in enumerate(built):                                       # the new ones: the old string folded away
            body = bent(bow, k, middle)
            body[old] = nocks[k]
            pos.append(np.concatenate([body] + [p for p, _, _ in parts]))
            nor.append(np.concatenate([nrm[rest]] + [n for _, n, _ in parts]))
        tags = []
        for t in m['tags'] + [m['tags'][rest]] * 2:
            t = {n: (v['origin'], v['axis']) for n, v in t.items()}
            axis = (1, 0, 0, 0, 1, 0, 0, 0, 1)
            t['tag_nock'], t['tag_nock_full'] = (nocks[0] * U, axis), (nocks[1] * U, axis)
            tags.append(t)
        surface = dict(name=s['name'], shader=s['shaders'][0], st=np.concatenate(st), tris=np.concatenate(tris),
                       pos=[p * U for p in pos], nrm=nor)
        md3io.write_md3(path, 'bow', names + ['draw_00', 'draw_full'], [surface], tags)
        return path.read_bytes()


def main():
    p = argparse.ArgumentParser(description=__doc__.split('\n')[0])
    p.add_argument('pack', type=Path)
    p.add_argument('out', type=Path)
    p.add_argument('--set', default='dt')
    p.add_argument('--hold', default='hold_dt_bow')
    a = p.parse_args()
    z = zipfile.ZipFile(a.pack)
    for name, rig, definition, src in fit_grips.pack_sets(z):
        if name != a.set:
            continue
        _, holds = fit_grips.read_rig(src.read(rig).decode())
        file = fit_grips.model_files(src.read(definition).decode())[holds[a.hold]]
        image = Image.open(io.BytesIO(src.read(file[:-4] + '.png')))
        model = add_frames(src.read(file), image)
        a.out.write_bytes(fit_grips.rewrite(z, {}, {(name, file): model}))
        print(f'{file}: draw_00 and draw_full added -> {a.out}')
        return
    raise SystemExit(f'{a.pack} has no set {a.set}')


if __name__ == '__main__':
    main()
