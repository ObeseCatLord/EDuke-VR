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

Local game overlays may read installed pickup and held art, and Serious Sam Classic geometry and textures.
Do not distribute packs derived from private game data.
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
import arsenal

RECIPES = HERE / 'recipes'
VOX = ROOT / 'source' / 'voxels'
META = ROOT / 'metadata' / 'assets'
SETS = ('base', 'vacation', 'aa')
# Other games (their own art and tile numbers): recipes/<game>/, built into exports/eduke32/games/<game>/ and
# loaded through a game overlay of the pack. Their data: EDUKE32_GAME_<GAME> = the install folder.
GAMES = ('awol', 'dt', 'amc', 'fury', 'serioustc')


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
    if set_ in GAMES:
        if set_ not in _GAME:
            _GAME[set_] = game_art(set_)
        return _GAME[set_]
    src = os.environ.get('EDUKE32_GAME_DATA')
    if not src or set_ == 'aa':
        return None, None
    key = 'vacation' if set_ == 'vacation' else 'base'
    if key not in _GAME:
        import spritecolour
        _GAME[key] = spritecolour.tiles_and_palette(dict(grp=src, **({'addon': 'vacation'} if key == 'vacation' else {})))
    return _GAME[key]


class _Tiles:
    """tile -> index image, read on demand from an aaart.Art."""
    def __init__(self, art):
        self.art, self.cache = art, {}

    def __contains__(self, tile):
        return self[tile] is not None

    def __getitem__(self, tile):
        if tile not in self.cache:
            self.cache[tile] = self.art.tile(tile)
        return self.cache[tile]


def game_art(name):
    """(tiles, palette) of another game's install (EDUKE32_GAME_<NAME>): its loose tiles*.art and PALETTE.DAT, or
    those inside its main .grp when that is a zip (A.W.O.L.), extracted once into the pack's .gamecache."""
    src = os.environ.get(f'EDUKE32_GAME_{name.upper()}')
    if not src:
        return None, None
    import aaart
    import zipfile
    root = Path(src)
    if not list(root.glob('tiles[0-9][0-9][0-9].art')) and not list(root.glob('TILES[0-9][0-9][0-9].ART')):
        # outside the pack: the cache is another game's data and must never travel with a built set
        cache = Path(os.environ.get('EDUKE32_GAME_CACHE', Path(os.environ.get('XDG_CACHE_HOME', Path.home() / '.cache')) / 'eduke32-vr/gamecache')) / name
        if not (cache / 'PALETTE.DAT').is_file():
            cache.mkdir(parents=True, exist_ok=True)
            for grp in sorted(root.glob('*.grp')) + sorted(root.glob('*.GRP')):
                if zipfile.is_zipfile(grp):
                    with zipfile.ZipFile(grp) as z:
                        for info in z.infolist():
                            base = Path(info.filename).name
                            if base.lower().endswith('.art') and base.lower().startswith('tiles') or base.upper() == 'PALETTE.DAT':
                                (cache / (base.lower() if base.lower().endswith('.art') else 'PALETTE.DAT')).write_bytes(z.read(info))
                            elif info.filename.lower() == 'palette/basepalette_000.raw':   # Ion Fury: 8-bit RGB, no PALETTE.DAT
                                (cache / 'PALETTE.DAT').write_bytes(z.read(info))
                elif grp.open('rb').read(12) == b'KenSilverman':      # a Build GRP (AMC Squad's AMCART.GRP / AMCSQUAD.GRP)
                    import refsheet
                    idx = refsheet.grp_index(grp)
                    for entry in idx:
                        if entry.endswith('.ART') and entry.startswith('TILES') or entry == 'PALETTE.DAT':
                            (cache / (entry.lower() if entry.endswith('.ART') else 'PALETTE.DAT')).write_bytes(
                                refsheet.grp_read(grp, entry, idx))
            if not (cache / 'PALETTE.DAT').is_file() and (root / 'PALETTE.DAT').is_file():
                (cache / 'PALETTE.DAT').write_bytes((root / 'PALETTE.DAT').read_bytes())
        root = cache
    if not (root / 'PALETTE.DAT').is_file():
        return None, None
    art = aaart.Art(root)
    if name == 'amc' and any(50100 <= t < 50400 for t in art.index):
        raise ValueError('AMC extended model tiles overlap game art (50100–50399)')
    return _Tiles(art), art.palette


def game_voxels(name):
    """(folder, game) with another game's own KVX voxels (fury.grp's voxels/*.kvx), extracted once into the game
    cache outside the pack, or None."""
    src = os.environ.get(f'EDUKE32_GAME_{name.upper()}')
    if not src:
        return None
    import zipfile
    cache = Path(os.environ.get('EDUKE32_GAME_CACHE', Path(os.environ.get('XDG_CACHE_HOME', Path.home() / '.cache')) / 'eduke32-vr/gamecache')) / name / 'voxels'
    if not any(cache.glob('*.kvx')):
        cache.mkdir(parents=True, exist_ok=True)
        for grp in sorted(Path(src).glob('*.grp')) + sorted(Path(src).glob('*.GRP')):
            if zipfile.is_zipfile(grp):
                with zipfile.ZipFile(grp) as z:
                    for info in z.infolist():
                        if info.filename.lower().startswith(('voxels/', 'voxels_dlc/')) and info.filename.lower().endswith('.kvx'):
                            (cache / Path(info.filename).name).write_bytes(z.read(info))
    return (cache, name) if any(cache.glob('*.kvx')) else None


def recipes(sets=SETS):
    """(set, name) of every recipe of the sets. A release build (EDUKE32_VOXEL_RELEASE=1, set by
    build_original_voxel_pack.py --release) takes only the finished models of the other games' sets: a recipe in
    recipes/<game>/ ships when it says `RELEASE = True` (spritematch, validate and the offline hold checks passed;
    see docs/vr/VOXEL_WEAPONS_INVENTORY.md, "Done per game")."""
    import re
    release = os.environ.get('EDUKE32_VOXEL_RELEASE') == '1'
    out = []
    for s in sets:
        if not release and s in GAMES:
            out.extend((s, name) for name in arsenal.catalog(s))
        for p in sorted((RECIPES / s).glob('*.py')):
            if p.name.startswith('_'):
                continue
            if release and s in GAMES + ('aa',) and not re.search(r'^RELEASE\s*=\s*True\b', p.read_text(), re.M):
                continue
            out.append((s, p.stem))
    return out


def load(set_, name):
    if name in arsenal.catalog(set_):
        return arsenal.catalog(set_)[name]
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
    if set_ in GAMES:
        m.game_voxels = game_voxels(set_)
    if set_ == 'fury' and name == 'wrecker' and (not m.game_voxels or not (m.game_voxels[0]/'17201_WRECKER.kvx').exists()):
        raise RuntimeError('Aftershock is not available')
    # an AA recipe built from AA's own voxels (`AAVOX`, recipes/aa/_aavox.py) skips the sprite trace when the AA
    # install is there (the user's rule: AA's own voxels where AA has them, the pickup sprite traced only where not)
    # (`AATRACE = <tile>`: a recipe that traces AA's pickup sprite itself with hand-set parts, _aavox.trace)
    own_voxel = set_ == 'aa' and aa_root is not None and (getattr(mod, 'AAVOX', None) or getattr(mod, 'AATRACE', None))
    if not (set_ == 'aa' and not own_voxel and auto_trace_aa(m, name, aa_root)):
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


def auto_trace_aa(m, name, aa_root):
    """An Alien Armageddon family traced from its own pickup sprite with a generic depth (until its recipe gets
    hand-set parts): the side view is the sprite; the body a chamfered box about an eighth as wide as the
    sprite is high, thinner where a column has a second run (a grip, a magazine). The sprite is turned so that
    the part hanging lowest (the grip) is toward the rear; the trigger hand takes it. False when the family has
    no pickup sprite or the build has no AA art (the hand-modelled recipe is used then)."""
    if aa_root is None or not os.environ.get('EDUKE32_AA_TRACE', '1') == '1':
        return False
    import aaart
    import build_aa
    if 'aa' not in _GAME:
        art = aaart.Art(aa_root)
        _GAME['aa'] = (art, _Tiles(art))
    art, tiles = _GAME['aa']
    tile = build_aa.pickup_tile(art, build_aa.FAMILIES.get(name, {}))
    img = tiles[tile] if tile else None
    if img is None or (img != 255).sum() < 40 or max(img.shape) > 250:
        return False
    op = img != 255
    ys, xs = np.nonzero(op)
    img = img[ys.min():ys.max() + 1, xs.min():xs.max() + 1]
    op = img != 255
    H, W = op.shape
    if W < H:                                         # an upright item (a bomb, a doll): no gun logic
        return False
    low = np.where(op.any(0), H - 1 - op[::-1].argmax(0), -1)        # lowest opaque row per column
    body = np.median(low[low >= 0])
    hang = low > body + max(2, 0.15 * H)
    cols = np.nonzero(hang)[0]
    flip = bool(len(cols) and cols.mean() < W / 2)
    if flip:
        img, low, hang = img[:, ::-1], low[::-1], hang[::-1]
        cols = np.nonzero(hang)[0]
    m.palette = art.palette
    m.tiles = {tile: img}
    half = float(np.clip(H * 0.13, 1.5, 9.0))
    m.trace(tile, [dict(section='box', half=half, chamfer=max(1, int(half * 0.4)), small=max(1.5, half * 0.6))])
    if len(cols):                                     # the rearmost hanging part is the grip
        runs_, start = [], cols[0]
        for a_, b_ in zip(cols[:-1], cols[1:]):
            if b_ != a_ + 1:
                runs_.append((start, a_))
                start = b_
        runs_.append((start, cols[-1]))
        g0, g1 = runs_[-1]
        m.mark('grip', x=(int(g0), int(g1)), z=(int(body), int(low[g0:g1 + 1].max())))
        if len(runs_) > 1:
            s0, s1 = runs_[0]
            m.mark('support', x=(int(s0), int(s1)), z=(int(body), int(low[s0:s1 + 1].max())))
    else:
        m.mark('grip', x=(int(W * 0.72), W - 1), z=(int(H * 0.3), H - 1))
    m.mark('muzzle', x=(0, 2))
    m.option(grip_axis=(0.2, 1.0), hold_note='traced with a generic depth and an automatic grip: to be set by hand')
    # the recipe's AUTO_MARKS overrides the automatic marks, in the traced sprite's pixels (after the turn above):
    # {'grip': dict(x=, z=), 'support': dict(x=, z=) or None (no support), 'trigger': dict(x=, z=)}; the automatic
    # grip is the rearmost hanging run, which on a stocked gun is the butt (the user's rule wants the pistol grip)
    over = getattr(load('aa', name), 'AUTO_MARKS', None) if (RECIPES / 'aa' / f'{name}.py').is_file() else None
    for key, box in (over or {}).items():
        if key == 'grip_axis':
            continue
        if box is None:
            m.marks.pop(key, None)
        else:
            m.mark(key, **box)
    if over and 'grip' in over:
        m.option(hold_note='traced with a generic depth; grip set by hand on the sprite (AUTO_MARKS)',
                 **({'grip_axis': tuple(over['grip_axis'])} if 'grip_axis' in over else {}))
    return True


def contract(set_, name):
    """Frames / tags / effect frames the model must follow: dict(v6_path, flashes, collapsed, motion)."""
    if set_ == 'aa':
        import build_aa
        con = build_aa.contract(name)
        flashes = {'flash': next(iter(con['flash'].values()))} if con['flash'] else {}
        return dict(v6_path=con['path'], flashes=flashes, collapsed=con['collapsed'],
                    # the contract's whole-weapon motion (recoil, a blade's swing), but never its reload frames: a
                    # reload must not move the weapon out of the tracked hand, only its magazine / shells
                    motion={f: (A, t) for f, (A, t, err) in con['motion'].items() if not f.startswith('reload')}, con=con)
    if set_ in GAMES:                               # another game's weapon: the stock weapon it is held like
        like = getattr(load(set_, name), 'CONTRACT', 'shotgun')
        return dict(v6_path=BW.V6 / 'exports/eduke32' / f'vr_{like}.md3', flashes=dict(FLASH.get(like, {})),
                    collapsed=[], motion=None, con=None)
    return dict(v6_path=BW.V6 / 'exports/eduke32' / f'vr_{name}.md3', flashes=dict(FLASH.get(name, {})),
                collapsed=list(COLLAPSED.get(name, [])), motion=None, con=None)


def build(set_, name, pal=None, vox_dir=None):
    m, mod = model(set_, name, pal)
    if vox_dir:
        Path(vox_dir).mkdir(parents=True, exist_ok=True)
        m.save_vox(Path(vox_dir) / f'{set_}_{name}.vox')
    k, marks, glow = m.export()
    if set_ == 'fury' and name == 'wrecker' and (m.game_voxels[0]/'16083_ROADRIPPER.kvx').exists():
        from road import build_ride
        build_ride(m.game_voxels[0]/'16083_ROADRIPPER.kvx', Path('exports/eduke32/games/fury/ride'))
    opt = m.options
    con = contract(set_, name)
    spec = dict(kvx=None, fwd='-x', left='+y', up='-z', grip=marks['grip'], glow_mask=glow)
    for key in ('trigger', 'muzzle'):
        if key in marks:
            spec[key] = marks[key]
    spec['support'] = marks.get('support', 'v6')
    for key in ('handlebar', 'grip_axis', 'upright', 'scale_axis', 'pitch_deg', 'sight_zero_m', 'palm_offset'):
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
                            'aa': (name, 'aa', f'aa_{name}')}.get(set_, (name, f'games/{set_}', f'{set_}_{name}'))
    source = dict(recipe=f'recipes/{set_}/{name}.py', modelled='by hand for EDuke32 VR (original parts + recipe)',
                  uses_voxel_duke=any(r['kind'] == 'voxel_duke' for r in m.record),
                  uses_aa_voxels=any(r['kind'] == 'aa_voxel' for r in m.record),
                  uses_game_voxels=sorted({r['file'] for r in m.record if r['kind'] == 'game_voxel'}),
                  traces_sprites=sorted(m.traced))
    rec = BW.build(name if set_ in ('base', 'aa') else f'{set_}_{name}', spec=spec, k=k, flashes=flashes,
                   collapsed=con['collapsed'], flash_colours=opt.get('flash_colours'), extra=extra, source=source,
                   v6_path=con['v6_path'], stem=stem, sub=sub, meta_name=meta_name, body_motion=con['motion'],
                   scale_m=opt.get('length_m'),
                   sights={n[6:]: marks[n] for n in marks if n.startswith('sight_')} or None,
                   points={n: marks[n] for n in marks if n in BW.POINT_MARKS} or None)
    if name in arsenal.catalog(set_):
        if opt.get('reference_height'):
            source['reference_height'] = opt['reference_height']
            source['reference_top'] = k['shift'][2]
        source.update(recipe=f'recipes/{set_}/_arsenal.txt#{name}', held_tile=opt.get('held_tile'),
                      modelled=('textured Serious Sam Classic surfaces and TC animation table'
                                if any(r['kind']=='textured_surface' for r in m.record)
                                else 'pickup sections, sculpted details and HUD pose table'))
    rec.update(set=set_, weapon=name, recipe=source['recipe'], about=(mod.__doc__ or '').strip(),
               parts=m.record, materials={n: m.ramps[n] for n in m.names}, marks=marks,
               voxels=int(k['solid'].sum()), grid=list(k['size']), solve_hold=True,
               hold=dict(rec.get('hold') or {}, name={'base': name, 'aa': name}.get(set_, f'{set_}_{name}'),
                         **opt.get('hold', {})))
    if set_ == 'aa':
        # Alien Armageddon holds are closed fists on the grip (the user's rule: a straight wrist, the thumb round
        # the grip opposite the fingers), as every base / Life's a Beach / Ion Fury gun; a recipe's own hold mode
        # (worn, handlebar, palm) is kept
        h = rec['hold']
        if not any(k in h for k in ('fist', 'worn')) and not opt.get('handlebar') and opt.get('palm') is None:
            h['fist'] = {}
        import build_aa
        rec.update(kind='recipe', motion_frames=sorted(con['con']['motion']), effect_frames=con['con']['flash'],
                   hud_tiles=build_aa.hud_tiles(name, {}))
        if opt.get('hud_frames'):                   # per-HUD-tile model frames (recipes/aa/_aavox.py) -> the AA HUD-tile map
            rec['hud_frames'] = opt['hud_frames']
    if 'support' in marks and opt.get('support_hold') is not False:    # the off hand's pose on the support (solve_supports.py)
        rec['support_hold'] = dict(opt.get('support_hold') or {})
    if opt.get('hold_note'):                        # why this weapon is not held by its rearmost grip
        rec['hold_note'] = opt['hold_note']
    if set_ in GAMES:                               # which of the game's HUD tiles show this weapon (-> model frame)
        rec['game'] = set_
        if set_ == "amc" and name == "zaxtor_charge":
            rec["pickup_tile"] = 5450  # the held briefcase contents use art 5449
        elif set_ == "amc" and hasattr(mod, "PICKUP"):
            rec['pickup_tile'] = mod.PICKUP
        rec['hud_tiles'] = opt.get('hud_tiles', [])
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
    from portlock import exclusive   # fcntl is not on Windows
    with open(ROOT / 'metadata' / '.recipes.lock', 'w') as lock:      # several builders may share a pack
        exclusive(lock)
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
