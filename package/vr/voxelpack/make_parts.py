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

Drawing scripts use only the kit's standard materials and no Voxel Duke pieces: parts are original work and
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
            draw(m)
            if any(k not in DISPLAY or m.ramps[k] != MATERIALS.get(k) for k in m.names):
                raise SystemExit(f'{part}: parts use the kit materials only (voxmodel.MATERIALS + DISPLAY)')
            if (m.mat[m.occ] < 0).any():
                raise SystemExit(f'{part}: a part holds no Voxel Duke voxels')
            lo, order = m.save_vox(PARTS / f'{part}.vox')
            hi = m.bounds()[1]
            (PARTS / f'{part}.txt').write_text(f'origin: {lo[0]} {lo[1]} {lo[2]}\nmaterials: {" ".join(order)}\n{about}\n')
            print(f'{part}.vox', tuple(int(v) for v in hi - lo + 1), int(m.occ.sum()), 'voxels')


if __name__ == '__main__':
    main()
