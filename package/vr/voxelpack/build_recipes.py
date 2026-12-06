#!/usr/bin/env python3
"""Build the hand-modelled voxel weapons from their recipes (recipes/<set>/<name>.py + parts/*.json).

python3 -I build_recipes.py [sets=base,vacation,aa] [names=vacation/pistol,aa/glock] [aa=PATH] [list=1] [vox=DIR]

vox=DIR also writes each model as DIR/<set>_<name>.vox to open in MagicaVoxel (a scratch folder: a model can
hold Voxel Duke voxels).

  base      weapons Voxel Duke Nukem 3D has no voxel for: the remote detonator and the World Tour Incinerator
            -> exports/eduke32/vr_<name>.md3
  vacation  Life's a Beach (Duke Caribbean) reskins of the stock weapons
            -> exports/eduke32/addons/vacation/vr_<weapon>.md3 (contract = the base weapon's v6 file)
  aa        Alien Armageddon families -> exports/eduke32/aa/<family>.md3 (contract = v6's AA file)

A recipe is a Python module with a docstring (what the weapon is, which reference tiles it follows) and
`build(m)`: it models the weapon on a voxmodel.Model `m` from original parts (parts/*.json), procedural
shapes and pieces of the player's own Voxel Duke voxels, sets the marks ('grip' required; 'trigger',
'muzzle', 'support' ...) and options. Everything else follows the build_weapons.py contract: MD3 v15, one
surface, 64 units/m, muzzle +X, the v6 frame names / tags / effect frames, palm tags on the grip voxels' side
faces, length matched to v6. Each model's parts are listed in metadata/assets/<name>.json (`parts`).

Recipes are this repository's own code. The add-on / AA art is only ever looked at by the modeller (reference
sheets); the builder reads none of it, so these models need only the player's voxel_duke3d.zip.
"""
import importlib.util
import json
import os
import sys
from pathlib import Path
import numpy as np

HERE = Path(__file__).resolve().parent
ROOT = Path(os.environ.get('EDUKE32_VOXEL_PACK', HERE.parent))
sys.path.insert(0, str(HERE))
import build_weapons as BW  # noqa: E402
from kvx import read_kvx  # noqa: E402
from md3parts import parts as md3_parts  # noqa: E402
from voxmodel import Model  # noqa: E402
from weapon_specs import FLASH, COLLAPSED  # noqa: E402
import effects  # noqa: E402

RECIPES = HERE / 'recipes'
VOX = ROOT / 'source' / 'voxels'
META = ROOT / 'metadata' / 'assets'
SETS = ('base', 'vacation', 'aa')


ORIGINAL = not (VOX / 'weapons' / '21_PISTOL.kvx').is_file()   # no Voxel Duke source: the redistributable pack


def palette():
    """The Duke Nukem 3D palette as carried by the player's Voxel Duke files; the redistributable pack (built
    without any third-party data) uses the kit's own palette instead (kitpalette.py)."""
    if ORIGINAL:
        import kitpalette
        return kitpalette.palette()
    return read_kvx(VOX / 'weapons' / '21_PISTOL.kvx')['palette']


_GAME = {}


def game(set_):
    """(tiles, palette) of the game data named by EDUKE32_GAME_DATA (a folder with DUKE3D.GRP and the add-on GRPs,
    or the GRP itself), for recipes that trace their pickup sprite and for the real palette; (None, None) without
    it. The data is read at build time only; nothing of it is in the repository."""
    src = os.environ.get('EDUKE32_GAME_DATA')
    if not src or set_ == 'aa':
        return None, None
    key = 'vacation' if set_ == 'vacation' else 'base'
    if key not in _GAME:
        import spritecolour
        _GAME[key] = spritecolour.tiles_and_palette(dict(grp=src, **({'addon': 'vacation'} if key == 'vacation' else {})))
    return _GAME[key]


def recipes(sets=SETS):
    out = []
    for s in sets:
        for p in sorted((RECIPES / s).glob('*.py')):
            if not p.name.startswith('_'):
                out.append((s, p.stem))
    return out


def load(set_, name):
    path = RECIPES / set_ / f'{name}.py'
    spec = importlib.util.spec_from_file_location(f'recipe_{set_}_{name}', path)
    mod = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(mod)
    return mod


def model(set_, name, pal=None):
    """Run a recipe -> (Model, module)."""
    mod = load(set_, name)
    aa_root = None
    if set_ == 'aa':
        import aaart
        aa_root = aaart.find_install(os.environ.get('EDUKE32_AA_INSTALL'))
    if ORIGINAL and not os.environ.get('EDUKE32_AA_PARTS'):
        aa_root = None                                # the shipped pack never reads AA's voxels
    tiles, game_pal = game(set_)
    if game_pal is not None:
        pal = game_pal                                # the game's own palette, so traced sprite colours are exact
    m = Model(pal if pal is not None else palette(), None if ORIGINAL else VOX, aa_root)
    m.tiles = tiles
    mod.build(m)
    if 'grip' not in m.marks:
        raise ValueError(f'{set_}/{name}: the recipe sets no grip mark')
    return m, mod


def save_shaded_vox(m, path):
    """The model as it will look, as a MagicaVoxel file: every voxel carries the palette index the builder's
    shading gave it (x = muzzle to rear, y = left, z up; palette = the build's palette, index for index)."""
    import vox
    k, _, _ = m.export()
    g = k['grid']
    idx = np.where(g >= 0, np.maximum(g, 1), 0).astype(np.uint8)[:, :, ::-1]
    vox.write_vox(path, idx, k['palette'])
    return idx.shape


def contract(set_, name):
    """Frames / tags / effect frames the model must follow: dict(v6_path, flashes, collapsed, motion)."""
    if set_ == 'aa':
        import build_aa
        con = build_aa.contract(name)
        flashes = {'flash': next(iter(con['flash'].values()))} if con['flash'] else {}
        return dict(v6_path=con['path'], flashes=flashes, collapsed=con['collapsed'],
                    motion={f: (A, t) for f, (A, t, err) in con['motion'].items()}, con=con)
    return dict(v6_path=BW.V6 / 'exports/eduke32' / f'vr_{name}.md3', flashes=dict(FLASH.get(name, {})),
                collapsed=list(COLLAPSED.get(name, [])), motion=None, con=None)


def build(set_, name, pal=None, vox_dir=None):
    m, mod = model(set_, name, pal)
    if vox_dir:
        Path(vox_dir).mkdir(parents=True, exist_ok=True)
        m.save_vox(Path(vox_dir) / f'{set_}_{name}.vox')
    k, marks, glow = m.export()
    opt = m.options
    con = contract(set_, name)
    spec = dict(kvx=None, fwd='-x', left='+y', up='-z', grip=marks['grip'], glow_mask=glow)
    for key in ('trigger', 'muzzle'):
        if key in marks:
            spec[key] = marks[key]
    spec['support'] = marks.get('support', 'v6')
    for key in ('handlebar', 'grip_axis', 'upright', 'scale_axis', 'pitch_deg'):
        if key in opt:
            spec[key] = opt[key]
    if opt.get('muzzle') == 'v6':
        spec['muzzle'] = 'v6'
    if opt.get('palm') is not None:                 # worn items: the palm point in model coordinates
        spec['palm_grid'] = tuple(np.asarray(opt['palm'], float) + np.array(k['shift']) + 0.5)
    flashes = con['flashes']
    if opt.get('flash') is False:
        flashes = {}
    if opt.get('flash_frames'):                     # {flash name: [frames]} when the recipe knows better
        flashes = opt['flash_frames']
    fb = {f: marks[f] for f in flashes if f in marks}       # a mark named like a flash = its own muzzle
    if fb:
        spec['flash_boxes'] = fb
    extra = effects.for_weapon(set_, name, m, k, marks, con) if hasattr(effects, 'for_weapon') else None
    stem, sub, meta_name = {'base': (f'vr_{name}', '', name), 'vacation': (f'vr_{name}', 'addons/vacation', f'vacation_{name}'),
                            'aa': (name, 'aa', f'aa_{name}')}[set_]
    source = dict(recipe=f'recipes/{set_}/{name}.py', modelled='by hand for EDuke32 VR (original parts + recipe)',
                  uses_voxel_duke=any(r['kind'] == 'voxel_duke' for r in m.record),
                  uses_aa_voxels=any(r['kind'] == 'aa_voxel' for r in m.record),
                  traces_sprites=sorted(m.traced))
    rec = BW.build(name if set_ != 'vacation' else f'vacation_{name}', spec=spec, k=k, flashes=flashes,
                   collapsed=con['collapsed'], flash_colours=opt.get('flash_colours'), extra=extra, source=source,
                   v6_path=con['v6_path'], stem=stem, sub=sub, meta_name=meta_name, body_motion=con['motion'],
                   scale_m=opt.get('length_m'),
                   sights={n[6:]: marks[n] for n in marks if n.startswith('sight_')} or None)
    rec.update(set=set_, weapon=name, recipe=f'recipes/{set_}/{name}.py', about=(mod.__doc__ or '').strip(),
               parts=m.record, materials={n: m.ramps[n] for n in m.names}, marks=marks,
               voxels=int(k['solid'].sum()), grid=list(k['size']), solve_hold=True,
               hold=dict(rec.get('hold') or {}, name={'base': name, 'vacation': f'vacation_{name}', 'aa': name}[set_],
                         **opt.get('hold', {})))
    if set_ == 'aa':
        import build_aa
        rec.update(kind='recipe', motion_frames=sorted(con['con']['motion']), effect_frames=con['con']['flash'],
                   hud_tiles=build_aa.hud_tiles(name, {}))
    if opt.get('hold_note'):                        # why this weapon is not held by its rearmost grip
        rec['hold_note'] = opt['hold_note']
    if set_ == 'vacation':
        rec['base_weapon'] = name
    if sub:
        rec['md3'] = f'exports/eduke32/{sub}/{stem}.md3'
    (META / f'{meta_name}.json').write_text(json.dumps(rec, indent=1))
    return rec


def main():
    args = dict(a.split('=', 1) for a in sys.argv[1:])
    sets = args.get('sets', ','.join(SETS)).split(',')
    todo = [tuple(n.split('/', 1)) for n in args['names'].split(',')] if args.get('names') else recipes(sets)
    if args.get('list'):
        print('\n'.join(f'{s}/{n}' for s, n in todo))
        return
    pal = palette()
    built = {}
    skipped = {}
    for s, n in todo:
        try:
            rec = build(s, n, pal, args.get('vox'))
        except RuntimeError as error:               # a recipe that needs Voxel Duke / AA voxels this build has not got
            if 'not available' not in str(error):
                raise
            skipped[f'{s}/{n}'] = str(error)
            print(f'{s}/{n}: skipped ({error})', flush=True)
            continue
        built[f'{s}/{n}'] = dict(md3=rec.get('md3', f"exports/eduke32/{rec['stem']}.md3"), voxels=rec['voxels'],
                                 metres_per_voxel=rec['metres_per_voxel'], parts=len(rec['parts']))
    out = ROOT / 'metadata' / 'recipe_models.json'
    import fcntl
    with open(ROOT / 'metadata' / '.recipes.lock', 'w') as lock:      # several builders may share a pack
        fcntl.flock(lock, fcntl.LOCK_EX)
        old = json.loads(out.read_text()) if out.is_file() else {}
        old.update(built)
        out.write_text(json.dumps(old, indent=1))
        if skipped:
            sk = ROOT / 'metadata' / 'recipes_skipped.json'
            was = json.loads(sk.read_text()) if sk.is_file() else {}
            was.update(skipped)
            sk.write_text(json.dumps(was, indent=1))


if __name__ == '__main__':
    main()
