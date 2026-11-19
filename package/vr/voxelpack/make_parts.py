#!/usr/bin/env python3
"""Draw original parts with code and save them as MagicaVoxel files: parts/<name>.vox + parts/<name>.txt.

python3 -I make_parts.py [names=super_soaker,toy_pistol] [only=part_name,...]

parts/src/<name>.py is a drawing script: `PARTS = {part name: (draw function(m), "what the part is")}`; each
draw function models ONE part on a fresh voxmodel.Model with the kit's primitives (box, cyl, lathe, line, coil,
paint, decal ...) in the weapon's own coordinates (x from the muzzle to the rear, y to the left, z down). The
part is saved with the kit palette (vox.py), so it opens in MagicaVoxel (https://ephtracy.github.io/) with one
palette row per material, and its .txt notes the origin, so `m.part(name)` in a recipe puts it back where it
was drawn. The .vox file is the part: edit it in MagicaVoxel (keep the palette; paint with a material's 8th
colour for builder-shaded voxels, the first seven for fixed shades) or re-run its drawing script, not both.

A script may declare materials of its own: `MATERIALS = {name: ([7 Duke palette indices dark..light], (r, g, b)
placeholder colour)}` (written to the part's .txt as `ramp NAME: ...`).

Drawing scripts use no Voxel Duke / AA pieces: parts are original work and
are committed. Needs the pack environment only for the Duke palette (display colours).
"""
import importlib.util
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
import build_recipes  # noqa: E402
from voxmodel import Model, PARTS, MATERIALS, DISPLAY  # noqa: E402

SRC = PARTS / 'src'


def main():
    args = dict(a.split('=', 1) for a in sys.argv[1:])
    names = args['names'].split(',') if args.get('names') else sorted(p.stem for p in SRC.glob('*.py'))
    only = set(args['only'].split(',')) if args.get('only') else None
    pal = build_recipes.palette()
    for n in names:
        spec = importlib.util.spec_from_file_location(f'parts_src_{n}', SRC / f'{n}.py')
        mod = importlib.util.module_from_spec(spec)
        spec.loader.exec_module(mod)
        for part, (draw, about) in mod.PARTS.items():
            if only and part not in only:
                continue
            m = Model(pal, None)
            own = getattr(mod, 'MATERIALS', {})          # {name: ([ramp indices], (r, g, b) placeholder)}
            disp = dict(DISPLAY)
            for k, (ramp, rgb) in own.items():
                m.material(k, ramp)
                disp[k] = tuple(rgb)
            draw(m)
            if any(k not in disp or (k not in own and m.ramps[k] != MATERIALS.get(k)) for k in m.names):
                raise SystemExit(f'{part}: parts use the kit materials or the script\'s own MATERIALS only')
            if (m.mat[m.occ] < 0).any():
                raise SystemExit(f'{part}: a part holds no Voxel Duke / AA voxels')
            lo, order = m.save_vox(PARTS / f'{part}.vox', display=disp)
            hi = m.bounds()[1]
            ramps = ''.join(f'ramp {k}: {" ".join(str(i) for i in own[k][0])}\n' for k in order if k in own)
            (PARTS / f'{part}.txt').write_text(f'origin: {lo[0]} {lo[1]} {lo[2]}\nmaterials: {" ".join(order)}\n{ramps}{about}\n')
            print(f'{part}.vox', tuple(int(v) for v in hi - lo + 1), int(m.occ.sum()), 'voxels')


if __name__ == '__main__':
    main()
