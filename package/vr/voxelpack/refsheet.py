#!/usr/bin/env python3
"""Reference sheets for the modeller: each weapon's own HUD frames and pickup sprite, cut from the player's
game data and written to a scratch folder (never into the repository or a pack).

python3 -I refsheet.py OUT [sets=vacation,worldtour,base,aa] [grp=DIR with DUKE3D.GRP, vacation.grp ...]
                           [wt=WORLD_TOUR_DIR] [aa=AA_DIR] [scale=3]

Writes OUT/<set>/<weapon>.png (labelled tiles, nearest-neighbour upscaled) and OUT/<set>/<weapon>/<tile>.png
(each tile cropped to its opaque pixels). The game files are read as data only (GRP directory, ART tiles,
palette); nothing in them is executed. Tile tables: REFS below (stock tile numbers; an add-on replaces the
art of the same tiles, so the game shows a reskin simply by loading the add-on's ART over the base game's).
"""
import json
import os
import struct
import sys
from pathlib import Path
import numpy as np
from PIL import Image, ImageDraw

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))

# weapon -> (weapon number, HUD tiles, pickup tile, other tiles: ammo / projectile / placed)
STOCK = {
    'foot': (0, [2521, 2522, 2523], None, []),
    'pistol': (1, [2524, 2525, 2526, 2528, 2529, 2530, 2531, 2532], 21, [40]),
    'shotgun': (2, [2613, 2614, 2615, 2616, 2617, 2618, 2619], 28, [49]),
    'chaingun': (3, [2536, 2537, 2538, 2539, 2540, 2541, 2542, 2543], 22, [41]),
    'rpg': (4, [2544, 2545, 2546], 23, [44, 2605]),
    'pipebomb': (5, [2573, 2574, 2575], 26, [47]),
    'shrinker': (6, [2556, 2557, 2558, 2559, 2560, 2561, 2562], 25, [46]),
    'devastator': (7, [2510, 2511, 2512, 2513], 29, [42]),
    'tripbomb': (8, [2563, 2564, 2565], 27, [2566]),
    'freezer': (9, [2548, 2549, 2550], 24, [37]),
    'detonator': (10, [2570, 2571, 2572], None, []),
    'expander': (11, [2554, 2555], 32, [45]),
    'flamethrower': (12, [5138, 5139, 5140], 5134, [5135]),
}
REFS = {
    # Life's a Beach: vacation.grp's TILES*.ART replace these same tiles
    'vacation': {k: v for k, v in STOCK.items() if k not in ('detonator', 'flamethrower')},
    # World Tour: the Incinerator's tiles are in the loose TILES020.ART
    'worldtour': {'flamethrower': STOCK['flamethrower']},
    'base': {'detonator': STOCK['detonator'], 'flamethrower': STOCK['flamethrower']},
}
# the player's own sprites (APLAYER 1405..: stand / walk / jump / crouch / die, five view angles each), for the
# add-on looks of the voxel Duke (duke_styles.py)
REFS['vacation']['duke'] = (None, list(range(1405, 1520)), None, [])
ADDON_GRP = {'vacation': 'vacation.grp', 'nwinter': 'nwinter.grp', 'dukedc': 'dukedc.grp'}


def grp_index(path):
    with open(path, 'rb') as f:
        hdr = f.read(16)
        if hdr[:12] != b'KenSilverman':
            raise ValueError(f'{path}: not a GRP file')
        n = struct.unpack('<I', hdr[12:])[0]
        if n > 65536:
            raise ValueError(f'{path}: bad GRP directory')
        ents = [f.read(16) for _ in range(n)]
    off, out = 16 + 16 * n, {}
    for e in ents:
        size = struct.unpack('<I', e[12:])[0]
        out[e[:12].split(b'\0')[0].decode('latin1').upper()] = (off, size)
        off += size
    return out


def grp_read(path, name, idx=None):
    off, size = (idx or grp_index(path))[name.upper()]
    with open(path, 'rb') as f:
        f.seek(off)
        return f.read(size)


def art_tiles(data):
    """{tile: uint8 [h, w] palette indices (255 = transparent)} of one ART file."""
    base = 8 if data[:8] == b'BUILDART' else 0
    ver, _, start, end = struct.unpack_from('<4i', data, base)
    n = end - start + 1
    if ver != 1 or not 0 < n <= 65536:
        return {}
    sx = np.frombuffer(data, '<i2', n, base + 16)
    sy = np.frombuffer(data, '<i2', n, base + 16 + 2 * n)
    off, out = base + 16 + 8 * n, {}
    for i in range(n):
        size = int(sx[i]) * int(sy[i])
        if size > 0 and off + size <= len(data):
            out[start + i] = np.frombuffer(data, np.uint8, size, off).reshape(int(sx[i]), int(sy[i])).T.copy()
        off += max(size, 0)
    return out


def grp_art(path):
    """-> (tiles, palette or None) of a GRP."""
    idx = grp_index(path)
    tiles = {}
    for name in sorted(idx):
        if name.startswith('TILES') and name.endswith('.ART'):
            tiles.update(art_tiles(grp_read(path, name, idx)))
    pal = None
    if 'PALETTE.DAT' in idx:
        p = grp_read(path, 'PALETTE.DAT', idx)[:768]
        pal = np.clip(np.frombuffer(p, np.uint8).reshape(256, 3).astype(int) * 255 // 63, 0, 255).astype(np.uint8)
    return tiles, pal


def find_grps(hint=None):
    dirs = [Path(hint)] if hint else []
    dirs += [Path.home() / '.config/eduke32', Path.cwd()]
    out = {}
    for d in dirs:
        if not d.is_dir():
            continue
        for p in d.iterdir():
            if p.suffix.lower() == '.grp' and p.name.lower() not in out:
                out[p.name.lower()] = p
    return out


def rgba(t, pal):
    out = np.zeros(t.shape + (4,), np.uint8)
    out[..., :3] = pal[t]
    out[..., 3] = np.where(t == 255, 0, 255)
    return out


def crop(a):
    ys, xs = np.nonzero(a[..., 3])
    return a[ys.min():ys.max() + 1, xs.min():xs.max() + 1] if len(ys) else a


def tile_card(a, text, scale, bg=(58, 62, 78)):
    im = Image.fromarray(crop(a), 'RGBA')
    im = im.resize((im.width * scale, im.height * scale), Image.NEAREST)
    c = Image.new('RGB', (max(im.width + 8, 8 * len(text)), im.height + 18), bg)
    c.paste(im, (4, 15), im)
    ImageDraw.Draw(c).text((4, 2), text, fill=(255, 255, 140))
    return c


def flow(cards, maxw=1500, bg=(24, 24, 28)):
    rows, row, w = [], [], 0
    for c in cards:
        if row and w + c.width > maxw:
            rows.append(row)
            row, w = [], 0
        row.append(c)
        w += c.width + 4
    if row:
        rows.append(row)
    W = max(sum(c.width + 4 for c in r) for r in rows)
    H = sum(max(c.height for c in r) + 4 for r in rows)
    S = Image.new('RGB', (W, H), bg)
    y = 0
    for r in rows:
        x = 0
        for c in r:
            S.paste(c, (x, y))
            x += c.width + 4
        y += max(c.height for c in r) + 4
    return S


def weapon_tiles(set_, weapon, sources):
    """[(label, rgba)] for a weapon: HUD frames, pickup, others. sources = {set: (tiles, palette)}."""
    _, hud, pickup, other = REFS[set_][weapon]
    tiles, pal = sources[set_]
    out = []
    for kind, ts in (('HUD', hud), ('pickup', [pickup] if pickup else []), ('other', other)):
        for t in ts:
            if t in tiles:
                out.append((f'{kind} {t}', rgba(tiles[t], pal)))
    return out


def aa_weapon_tiles(fid, art, inventory, span=6):
    """An AA family's HUD frames (each reference tile and the frames after it) and its pickup tile."""
    import build_aa
    fam = inventory[fid]
    out, seen = [], set()
    for ref in fam['reference_tiles']:
        for t in range(ref, ref + span):
            a = art.rgba(t)
            if a is not None and t not in seen and a[..., 3].any():
                seen.add(t)
                out.append((f'HUD {t}', a))
    pk = build_aa.pickup_tile(art, build_aa.FAMILIES.get(fid, {}))
    if pk and art.rgba(pk) is not None:
        out.append((f'pickup {pk}', art.rgba(pk)))
    return out


def load_sources(args):
    grps = find_grps(args.get('grp'))
    src = {}
    base = grps.get('duke3d.grp')
    if base:
        bt, pal = grp_art(base)
        src['base'] = (bt, pal)
        for name, grp in ADDON_GRP.items():
            if grp in grps:
                t = dict(bt)
                t.update(grp_art(grps[grp])[0])
                src[name] = (t, pal)
        wt = Path(args.get('wt', Path.home() / 'Windows/Steam/steamapps/common/Duke Nukem 3D Twentieth Anniversary World Tour'))
        if wt.is_dir():
            t = dict(bt)
            for f in sorted(wt.glob('TILES*.ART')):
                t.update(art_tiles(f.read_bytes()))
            src['worldtour'] = (t, pal)
            src['base'] = (t, pal)
    return src


def main():
    out = Path(sys.argv[1])
    args = dict(a.split('=', 1) for a in sys.argv[2:])
    scale = int(args.get('scale', 3))
    sets = args.get('sets', 'vacation,worldtour,base,aa').split(',')
    src = load_sources(args)
    for s in sets:
        if s == 'aa':
            import aaart
            install = aaart.find_install(args.get('aa') or os.environ.get('EDUKE32_AA_INSTALL'))
            if not install:
                print('refsheet: no Alien Armageddon install')
                continue
            art = aaart.Art(install)
            assets = Path(os.environ.get('EDUKE32_VR_ASSETS', HERE.parents[3] / 'duke-vr-assets'))
            inv = {f['id']: f for f in json.loads((assets / 'v6-original/metadata/aa_inventory.json').read_text())['families']}
            items = {fid: aa_weapon_tiles(fid, art, inv) for fid in inv}
        elif s in src and s in REFS:
            items = {w: weapon_tiles(s, w, src) for w in REFS[s]}
        else:
            print(f'refsheet: no game data for {s}')
            continue
        for w, tiles in items.items():
            if not tiles:
                continue
            d = out / s / w
            d.mkdir(parents=True, exist_ok=True)
            for lab, a in tiles:
                Image.fromarray(crop(a), 'RGBA').save(d / f"{lab.replace(' ', '_')}.png")
            flow([tile_card(a, lab, scale) for lab, a in tiles]).save(out / s / f'{w}.png')
        print('refsheet:', s, len(items), 'weapons ->', out / s)


if __name__ == '__main__':
    main()
